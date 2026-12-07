import fs from 'node:fs/promises';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import {output, root, docs, walk, slash} from './lib.mjs';
import {verifyArtifact} from './artifact.mjs';

export async function check(destination = output, {repository = true} = {}) {
  await verifyArtifact(destination);
  const manifest = JSON.parse(
    await fs.readFile(path.join(destination, 'site-manifest.json'), 'utf8'),
  );
  const generatedFiles = new Set(await walk(destination));
  const files = [...generatedFiles].filter((file) => file.endsWith('.html'));
  const documents = new Map(
    await Promise.all(
      files.map(async (file) => [file, await fs.readFile(file, 'utf8')]),
    ),
  );
  const issues = [];
  const graph = new Map();
  let links = 0;
  const idsFor = (html) =>
    [...html.matchAll(/\b(?:id|name)="([^"]+)"/g)].map((match) => match[1]);
  const documentIds = new Map(
    [...documents].map(([file, html]) => [file, new Set(idsFor(html))]),
  );
  for (const [file, html] of documents) {
    const relative = slash(path.relative(destination, file));
    const ids = idsFor(html);
    if (new Set(ids).size !== ids.length)
      issues.push(
        `${relative}` +
          ': duplicate IDs: ' +
          `${ids.filter((id, index) => ids.indexOf(id) !== index).join(', ')}`,
      );
    if (!html.includes('<html lang="en">'))
      issues.push(`${relative}: missing document language`);
    if (!html.includes('name="viewport"'))
      issues.push(`${relative}: missing viewport`);
    const h1s = [...html.matchAll(/<h1(?:\s|>)/g)].length;
    if (h1s !== 1) issues.push(`${relative}: expected one h1, got ${h1s}`);
    const targets = [];
    for (const match of html.matchAll(/\b(?:href|src)="([^"]*)"/g)) {
      const value = match[1].replace(/&amp;/g, '&');
      if (!value || /^(?:[a-z][a-z\d+.-]*:|\/\/)/i.test(value)) continue;
      links++;
      const parsed = new URL(
        value,
        'https://docs.test' + manifest.base + relative,
      );
      if (!parsed.pathname.startsWith(manifest.base)) {
        issues.push(`${relative}: link escapes base: ${value}`);
        continue;
      }
      const local = decodeURIComponent(
        parsed.pathname.slice(manifest.base.length),
      );
      let target = path.resolve(destination, local);
      if (
        target !== destination &&
        !target.startsWith(destination + path.sep)
      ) {
        issues.push(`${relative}: unsafe target: ${value}`);
        continue;
      }
      if (generatedFiles.has(path.join(target, 'index.html')))
        target = path.join(target, 'index.html');
      if (!generatedFiles.has(target)) {
        issues.push(`${relative}: missing target: ${value}`);
        continue;
      }
      if (documents.has(target)) {
        targets.push(target);
        if (parsed.hash) {
          const fragment = decodeURIComponent(parsed.hash.slice(1));
          if (!documentIds.get(target).has(fragment))
            issues.push(`${relative}: missing anchor: ${value}`);
        }
      }
    }
    graph.set(file, targets);
  }
  const reachable = new Set();
  const pending = [path.join(destination, 'index.html')];
  while (pending.length) {
    const file = pending.pop();
    if (reachable.has(file)) continue;
    reachable.add(file);
    pending.push(...(graph.get(file) || []));
  }
  for (const file of documents.keys())
    if (!['404.html'].includes(path.basename(file)) && !reachable.has(file))
      issues.push(
        `Unreachable page: ${slash(path.relative(destination, file))}`,
      );
  const index = JSON.parse(
    await fs.readFile(path.join(destination, 'search-index.json'), 'utf8'),
  );
  if (index.length !== manifest.pages.length)
    issues.push('Search does not cover every page');
  for (const page of manifest.pages)
    if (
      !index.some(
        (record) => record.url === page.url && record.title === page.title,
      )
    )
      issues.push(`Page missing from search: ${page.source}`);
  if (repository) {
    const oldPaths = ['guide', 'reference', 'benchmarks', 'coverage'].map(
      (part) => path.join(docs, part),
    );
    oldPaths.push(path.join(root, 'resources', 'docs'));
    for (const oldPath of oldPaths)
      try {
        await fs.access(oldPath);
        issues.push(
          'Superseded path still exists: ' +
            `${slash(path.relative(root, oldPath))}`,
        );
      } catch {}
    const markdown = (await walk(root)).filter((file) => file.endsWith('.md'));
    for (const file of markdown) {
      const text = await fs.readFile(file, 'utf8');
      if (
        /resources\/docs\//.test(text) ||
        /docs\/(?:guide|reference|benchmarks|coverage)\//.test(text)
      )
        issues.push(
          `Superseded documentation link: ${slash(path.relative(root, file))}`,
        );
    }
  }
  if (issues.length)
    throw new Error(
      'Documentation check failed (' +
        `${issues.length}` +
        '):\n' +
        `${issues.slice(0, 30).join('\n')}` +
        `${issues.length > 30 ? '\nAdditional issues omitted.' : ''}`,
    );
  console.log(
    'Checked ' +
      `${documents.size}` +
      ' pages, ' +
      `${links}` +
      ' local links, all anchors, assets, search coverage ' +
      'and navigation reachability.',
  );
  return {pages: documents.size, links, reachable: reachable.size};
}
if (
  process.argv[1] &&
  fileURLToPath(import.meta.url) === path.resolve(process.argv[1])
)
  await check();
