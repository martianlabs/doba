import fs from 'node:fs/promises';
import path from 'node:path';
import {execFileSync} from 'node:child_process';
import {createHash} from 'node:crypto';
import {root, docs, walk, slash, bounded} from './lib.mjs';

export const sha256 = (value) =>
  createHash('sha256').update(value).digest('hex');
const textFile = new RegExp(
  '\\.(?:md|mjs|js|json|css|html|svg|txt|cmake|in|h|hp' +
    'p|cpp|yml|yaml)$|(?:CMakeLists\\.txt|\\.node-version' +
    ')$',
  'i',
);
export const normalizedInput = (file, bytes) =>
  textFile.test(file)
    ? Buffer.from(bytes.toString('utf8').replace(/\r\n/g, '\n'))
    : bytes;
export const inputHash = (file, bytes) => sha256(normalizedInput(file, bytes));
export function sourceRevision(directory = root) {
  const git = (args) =>
    execFileSync('git', ['-C', directory, ...args], {
      encoding: 'utf8',
      stdio: ['ignore', 'pipe', 'pipe'],
    }).trim();
  const revision = git(['rev-parse', '--verify', 'HEAD^{commit}']);
  if (!/^[a-f0-9]{40,64}$/.test(revision))
    throw new Error('Cannot identify the source commit.');
  return {
    revision,
    dirty: git(['status', '--porcelain', '--untracked-files=all']).length > 0,
  };
}
export async function assertReleaseSource({
  directory = root,
  nodeVersion = process.versions.node,
} = {}) {
  const source = sourceRevision(directory);
  if (source.dirty)
    throw new Error(
      'A release requires a clean checkout. Use reproduce ' +
        'with a committed revision; local changes are ' +
        'preview-only.',
    );
  const expected = (
    await fs.readFile(path.join(directory, 'docs', '.node-version'), 'utf8')
  ).trim();
  if (nodeVersion !== expected)
    throw new Error(
      `Release builds require Node.js ${expected}; found ${nodeVersion}.`,
    );
  return source;
}
export async function inputInventory(extra = []) {
  const files = new Set(extra);
  for (const directory of [
    docs,
    path.join(root, 'include'),
    path.join(root, 'examples'),
    path.join(root, 'cmake'),
  ])
    for (const file of await walk(directory)) files.add(file);
  files.add(path.join(root, 'CMakeLists.txt'));
  const entries = [];
  for (const file of [...files].sort()) {
    const stat = await fs.stat(file);
    if (!stat.isFile()) continue;
    const bytes = await fs.readFile(file);
    const hash = inputHash(file, bytes);
    entries.push([slash(path.relative(root, file)), hash]);
  }
  entries.sort(([a], [b]) => (a < b ? -1 : a > b ? 1 : 0));
  return Object.fromEntries(entries);
}

export function extractRegion(input, region, file = 'source') {
  const source = input.replace(/\r\n/g, '\n');
  const lines = source.split('\n');
  const stack = [];
  const regions = new Map();
  const markers = new Set();
  for (let index = 0; index < lines.length; index++) {
    const match = lines[index].match(
      /^\s*\/\/\s*docs:(begin|end)\s+([a-zA-Z0-9_-]+)\s*$/,
    );
    if (!match) continue;
    markers.add(index);
    const [, kind, name] = match;
    if (kind === 'begin') {
      if (regions.has(name) || stack.some((item) => item.name === name))
        throw new Error(`Duplicate snippet region ${name} in ${file}.`);
      stack.push({name, start: index + 1});
    } else {
      const current = stack.pop();
      if (!current || current.name !== name)
        throw new Error(`Mismatched snippet region ${name} in ${file}.`);
      regions.set(name, {start: current.start, end: index});
    }
  }
  if (stack.length)
    throw new Error(`Unclosed snippet region ${stack.at(-1).name} in ${file}.`);
  let selected;
  if (region) {
    const range = regions.get(region);
    if (!range) throw new Error(`Missing snippet region ${region} in ${file}.`);
    selected = lines
      .slice(range.start, range.end)
      .filter((_, index) => !markers.has(range.start + index));
  } else {
    const firstInclude = lines.findIndex((line) => /^#include\b/.test(line));
    const start =
      /\.(cpp|h|hpp)$/.test(file) && firstInclude >= 0 ? firstInclude : 0;
    selected = lines
      .slice(start)
      .filter((_, index) => !markers.has(start + index));
  }
  while (selected.length && !selected[0].trim()) selected.shift();
  while (selected.length && !selected.at(-1).trim()) selected.pop();
  if (!selected.length)
    throw new Error(`Empty snippet ${region || 'file'} in ${file}.`);
  // Preserve indentation: dedenting can change the contents of C++ raw strings.
  return selected.join('\n') + '\n';
}
export async function readSnippet(specification, {directory = root} = {}) {
  const match = specification.match(
    /^([a-zA-Z0-9_./-]+)(?:#([a-zA-Z0-9_-]+))?$/,
  );
  if (!match) throw new Error(`Invalid source inclusion: ${specification}`);
  const [, file, region] = match;
  if (file.split('/').includes('..'))
    throw new Error(`Source inclusion leaves repository: ${specification}`);
  const absolute = bounded(path.resolve(directory, file), directory);
  bounded(await fs.realpath(absolute), await fs.realpath(directory));
  const source = await fs.readFile(absolute, 'utf8');
  return {
    file,
    region: region || null,
    language: /\.cmake$|CMakeLists\.txt$/.test(file)
      ? 'cmake'
      : /\.(?:cpp|h|hpp)$/.test(file)
        ? 'cpp'
        : 'text',
    code: extractRegion(source, region, file),
    sourceSha256: sha256(source.replace(/\r\n/g, '\n')),
  };
}
