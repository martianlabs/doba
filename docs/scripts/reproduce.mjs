import fs from 'node:fs/promises';
import path from 'node:path';
import {execFileSync, spawn} from 'node:child_process';
import {fileURLToPath} from 'node:url';
import {root, bounded, normalizeBase} from './lib.mjs';
import {verifyArtifact} from './artifact.mjs';

export function validateRef(ref) {
  if (
    typeof ref !== 'string' ||
    !ref ||
    !/^[a-zA-Z0-9][a-zA-Z0-9_./-]*$/.test(ref) ||
    ref.includes('..') ||
    ref.includes('//') ||
    ref.endsWith('/') ||
    ref.endsWith('.lock')
  )
    throw new Error('Choose a branch, tag or full commit SHA.');
  return ref;
}
export async function checkoutSnapshot({
  repository = 'https://github.com/martianlabs/doba.git',
  ref,
  workspace = path.join(root, 'out', 'docs-reproductions'),
} = {}) {
  validateRef(ref);
  workspace = bounded(workspace, path.join(root, 'out'));
  await fs.mkdir(workspace, {recursive: true});
  const checkout = await fs.mkdtemp(path.join(workspace, 'source-'));
  const git = (args) =>
    execFileSync('git', ['-C', checkout, ...args], {
      encoding: 'utf8',
      env: {...process.env, GIT_TERMINAL_PROMPT: '0'},
      stdio: ['ignore', 'pipe', 'pipe'],
    }).trim();
  git(['init', '--quiet']);
  git([
    'remote',
    'add',
    'origin',
    path.isAbsolute(repository)
      ? repository.split(path.sep).join('/')
      : repository,
  ]);
  git([
    '-c',
    'core.autocrlf=false',
    'fetch',
    '--depth=1',
    '--no-tags',
    'origin',
    ref,
  ]);
  const revision = git(['rev-parse', '--verify', 'FETCH_HEAD^{commit}']);
  git([
    '-c',
    'core.autocrlf=false',
    'checkout',
    '--quiet',
    '--detach',
    revision,
  ]);
  return {checkout, revision};
}
async function run(command, args, cwd) {
  await new Promise((resolve, reject) => {
    const child = spawn(command, args, {cwd, stdio: 'inherit', shell: false});
    child.on('error', reject);
    child.on('close', (code) =>
      code === 0
        ? resolve()
        : reject(new Error(`${path.basename(command)} exited with ${code}.`)),
    );
  });
}
export async function reproduce({ref, base = '/doba/docs/'} = {}) {
  validateRef(ref);
  normalizeBase(base);
  const npm = process.env.npm_execpath;
  if (!npm)
    throw new Error(
      'Run this command through npm: npm --prefix docs ' +
        'run reproduce -- --ref <SHA-or-tag>.',
    );
  const {checkout, revision} = await checkoutSnapshot({ref});
  const project = path.join(checkout, 'docs');
  let required;
  try {
    required = (
      await fs.readFile(path.join(project, '.node-version'), 'utf8')
    ).trim();
  } catch {
    throw new Error(
      'Revision ' +
        `${revision}` +
        ' does not contain the Orbit reproducibility ' +
        'tooling. Commit and publish the documentation ' +
        'changes first. Checkout retained at ' +
        `${checkout}` +
        '.',
    );
  }
  if (required !== process.versions.node)
    throw new Error(
      'This revision requires Node.js ' +
        `${required}` +
        '; found ' +
        `${process.versions.node}` +
        '.',
    );
  console.log(
    `Resolved ${ref} to ${revision}. Building from a detached checkout.`,
  );
  await run(
    process.execPath,
    [npm, 'ci', '--ignore-scripts', '--no-fund', '--no-audit'],
    project,
  );
  await run(
    process.execPath,
    ['scripts/build.mjs', '--release', '--base', base],
    project,
  );
  await run(process.execPath, ['scripts/check.mjs'], project);
  await run(process.execPath, ['scripts/verify-examples.mjs'], project);
  await run(process.execPath, [npm, 'test'], project);
  const artifact = path.join(checkout, 'out', 'docs');
  const integrity = await verifyArtifact(artifact);
  console.log(
    'Verified artifact: ' +
      `${artifact}` +
      '\nCommit: ' +
      `${revision}` +
      '\nContent SHA-256: ' +
      `${integrity.contentSha256}`,
  );
  return {artifact, revision, contentSha256: integrity.contentSha256};
}
if (
  process.argv[1] &&
  fileURLToPath(import.meta.url) === path.resolve(process.argv[1])
) {
  const args = process.argv.slice(2);
  const options = {};
  while (args.length) {
    const key = args.shift();
    if (!['--ref', '--base'].includes(key) || !args.length)
      throw new Error(
        'Usage: npm --prefix docs run reproduce -- --ref ' +
          '<SHA-or-tag> [--base /doba/docs/]',
      );
    options[key.slice(2)] = args.shift();
  }
  await reproduce(options);
}
