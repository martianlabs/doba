import fs from 'node:fs/promises';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import {slash, output} from './lib.mjs';
import {sha256} from './source.mjs';

const ledger = 'artifact-integrity.json';
async function hashes(directory) {
  const entries = [];
  async function walkAll(folder) {
    const files = [];
    for (const entry of await fs.readdir(folder, {withFileTypes: true})) {
      const file = path.join(folder, entry.name);
      if (entry.isDirectory()) files.push(...(await walkAll(file)));
      else if (entry.isFile()) files.push(file);
      else throw new Error(`Non-regular artifact entry: ${file}`);
    }
    return files;
  }
  for (const file of await walkAll(directory)) {
    const relative = slash(path.relative(directory, file));
    if (relative === ledger) continue;
    entries.push([relative, sha256(await fs.readFile(file))]);
  }
  entries.sort(([a], [b]) => (a < b ? -1 : a > b ? 1 : 0));
  return Object.fromEntries(entries);
}
export async function sealArtifact(directory) {
  const files = await hashes(directory);
  const result = {
    schemaVersion: 1,
    algorithm: 'sha256',
    files,
    contentSha256: sha256(JSON.stringify(files)),
  };
  await fs.writeFile(
    path.join(directory, ledger),
    JSON.stringify(result, null, 2) + '\n',
  );
  return result;
}
export async function verifyArtifact(directory) {
  const recorded = JSON.parse(
    await fs.readFile(path.join(directory, ledger), 'utf8'),
  );
  const actual = await hashes(directory);
  if (
    recorded.schemaVersion !== 1 ||
    recorded.algorithm !== 'sha256' ||
    JSON.stringify(actual) !== JSON.stringify(recorded.files) ||
    sha256(JSON.stringify(actual)) !== recorded.contentSha256
  )
    throw new Error(
      'Documentation artifact differs from its integrity ' +
        'manifest. Rebuild before publishing.',
    );
  return recorded;
}
if (
  process.argv[1] &&
  fileURLToPath(import.meta.url) === path.resolve(process.argv[1])
) {
  const result = await verifyArtifact(
    path.resolve(
      process.env.INIT_CWD || process.cwd(),
      process.argv[2] || output,
    ),
  );
  console.log(
    'Verified ' +
      `${Object.keys(result.files).length}` +
      ' files; content SHA-256 ' +
      `${result.contentSha256}` +
      '.',
  );
}
