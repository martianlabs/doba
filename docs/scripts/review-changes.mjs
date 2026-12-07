import fs from 'node:fs/promises';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import MarkdownIt from 'markdown-it';
import {root, content, output, walk, slash} from './lib.mjs';
import {inputInventory, sourceRevision} from './source.mjs';

export async function reviewChanges(previous) {
  if (
    previous.schemaVersion !== 1 ||
    !previous.inputs ||
    typeof previous.inputs !== 'object'
  )
    throw new Error('The previous build metadata is not compatible.');
  // Previous inputs include linked charts and evidence outside the core
  // source trees.
  const extra = [];
  for (const name of Object.keys(previous.inputs)) {
    const file = path.resolve(root, name);
    if (!file.startsWith(root + path.sep))
      throw new Error('Previous input path leaves the repository.');
    try {
      await fs.access(file);
      extra.push(file);
    } catch {}
  }
  const current = await inputInventory(extra);
  const changed = [
    ...new Set([...Object.keys(previous.inputs), ...Object.keys(current)]),
  ]
    .filter((file) => previous.inputs[file] !== current[file])
    .sort();
  const changedSet = new Set(changed);
  const parser = new MarkdownIt({html: true});
  const affected = [];
  for (const file of (await walk(content)).filter((file) =>
    file.endsWith('.md'),
  )) {
    const text = await fs.readFile(file, 'utf8');
    const dependencies = new Set();
    const page = slash(path.relative(content, file));
    for (const snippet of previous.snippets || [])
      if (snippet.page === page) dependencies.add(snippet.file);
    for (const match of text.matchAll(
      new RegExp(
        '<!-- include-source: ' + '([a-zA-Z0-9_./-]+)(?:#[a-zA-Z0-9_-]+)? -->',
        'g',
      ),
    ))
      dependencies.add(match[1]);
    const add = (target) => {
      if (!target || /^(?:[a-z][a-z\d+.-]*:|#|\/\/)/i.test(target)) return;
      const [pathname] = target.split(/[?#]/);
      dependencies.add(
        slash(
          path.relative(
            root,
            path.resolve(path.dirname(file), decodeURIComponent(pathname)),
          ),
        ),
      );
    };
    function visit(tokens) {
      for (const token of tokens) {
        if (token.type === 'link_open') add(token.attrGet('href'));
        if (token.type === 'image') add(token.attrGet('src'));
        if (token.type === 'html_block' || token.type === 'html_inline')
          for (const match of token.content.matchAll(/(?:href|src)="([^"]+)"/g))
            add(match[1]);
        if (token.children) visit(token.children);
      }
    }
    visit(parser.parse(text, {}));
    const sources = [...dependencies].filter((source) =>
      changedSet.has(source),
    );
    const own = slash(path.relative(root, file));
    if (sources.length || changedSet.has(own))
      affected.push({
        page: slash(path.relative(content, file)),
        pageChanged: changedSet.has(own),
        changedDependencies: sources.sort(),
      });
  }
  const report = {
    schemaVersion: 1,
    previousSource: previous.source,
    currentSource: sourceRevision(),
    changedInputs: changed,
    pagesToReview: affected,
    note:
      'Dependency impact report only. Indirect semantic ' +
      'effects and prose correctness require review; no ' +
      'prose was rewritten.',
  };
  return report;
}
if (
  process.argv[1] &&
  fileURLToPath(import.meta.url) === path.resolve(process.argv[1])
) {
  const args = process.argv.slice(2);
  if (args.length !== 2 || args[0] !== '--against')
    throw new Error(
      'Usage: npm --prefix docs run review -- --against ' +
        '<previous-build-info.json>',
    );
  const previous = JSON.parse(
    await fs.readFile(
      path.resolve(process.env.INIT_CWD || process.cwd(), args[1]),
      'utf8',
    ),
  );
  const report = await reviewChanges(previous);
  await fs.mkdir(path.dirname(output), {recursive: true});
  const target = path.join(path.dirname(output), 'docs-review.json');
  await fs.writeFile(target, JSON.stringify(report, null, 2) + '\n');
  console.log(
    `${report.changedInputs.length}` +
      ' changed inputs; ' +
      `${report.pagesToReview.length}` +
      ' directly affected pages. Review report: ' +
      `${target}`,
  );
}
