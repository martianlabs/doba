import path from 'node:path';
import fs from 'node:fs/promises';
export const docs = path.resolve(import.meta.dirname, '..');
export const root = path.resolve(docs, '..');
export const content = path.join(docs, 'content');
export const output = path.join(root, 'out', 'docs');
export const slash = (value) => value.split(path.sep).join('/');
export const escape = (value) =>
  String(value).replace(
    /[&<>"']/g,
    (char) =>
      ({'&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;'})[
        char
      ],
  );
export const slug = (value) =>
  value
    .toLowerCase()
    .replace(/<[^>]*>/g, '')
    .replace(/&[a-z]+;/g, '')
    .replace(/[^\p{L}\p{N}\s_-]/gu, '')
    .trim()
    .replace(/\s+/g, '-');
export function route(source) {
  if (source === 'overview/index.md') return '';
  return source.replace(/(?:\/index)?\.md$/, '') + '/';
}
export function normalizeBase(value = '/') {
  if (!/^\/(?:[a-zA-Z0-9_-]+\/)*$/.test(value))
    throw new Error('Base must be / or a path such as /doba/.');
  return value;
}
export async function walk(directory) {
  const files = [];
  for (const entry of (await fs.readdir(directory, {withFileTypes: true})).sort(
    (a, b) => (a.name < b.name ? -1 : a.name > b.name ? 1 : 0),
  )) {
    if (['.git', 'node_modules', 'out', 'work'].includes(entry.name)) continue;
    const file = path.join(directory, entry.name);
    if (entry.isDirectory()) files.push(...(await walk(file)));
    else files.push(file);
  }
  return files;
}
export function bounded(target, parent) {
  const resolved = path.resolve(target);
  if (!resolved.startsWith(path.resolve(parent) + path.sep))
    throw new Error(`Path leaves its output directory: ${resolved}`);
  return resolved;
}
