import fs from 'node:fs/promises';
import path from 'node:path';
import {execFileSync} from 'node:child_process';
import {root, output} from './lib.mjs';
import {snippetExamples} from '../snippets.config.mjs';
import {verifyArtifact} from './artifact.mjs';
import {inputHash} from './source.mjs';

await verifyArtifact(output);
const info = JSON.parse(
  await fs.readFile(path.join(output, 'build-info.json'), 'utf8'),
);
for (const [file, expected] of Object.entries(info.inputs)) {
  if (
    !new RegExp(
      '^(?:include\\/|examples\\/|cmake\\/|CMakeLists\\.txt$|' +
        'docs\\/snippets\\.config\\.mjs$)',
      '',
    ).test(file)
  )
    continue;
  const actual = inputHash(file, await fs.readFile(path.join(root, file)));
  if (actual !== expected)
    throw new Error(
      'Source changed after generation: ' +
        `${file}` +
        '. Rebuild before checking examples.',
    );
}
const files = [
  ...new Set(
    info.snippets
      .filter((item) => item.language === 'cpp')
      .map((item) => item.file),
  ),
];
const targets = [
  ...new Set(
    files.map((file) => {
      if (!snippetExamples[file])
        throw new Error(
          `Register a compilation target for ${file} in snippets.config.mjs.`,
        );
      return snippetExamples[file].target;
    }),
  ),
];
if (!targets.length) throw new Error('No included C++ examples were found.');
const build = path.join(root, 'out', 'docs-examples');
const run = (command, args) =>
  execFileSync(command, args, {cwd: root, stdio: 'inherit'});
run('cmake', [
  '-S',
  root,
  '-B',
  build,
  '-DCMAKE_BUILD_TYPE=Release',
  '-DDOBA_BUILD_EXAMPLES=ON',
  '-DDOBA_BUILD_TESTS=OFF',
  '-DDOBA_ENABLE_TLS=OFF',
]);
run('cmake', [
  '--build',
  build,
  '--config',
  'Release',
  '--parallel',
  '2',
  '--target',
  ...targets,
]);
for (const file of files) {
  const example = snippetExamples[file];
  if (!example.output) continue;
  const directory = path.join(build, path.dirname(file));
  const candidates =
    process.platform === 'win32'
      ? [
          path.join(directory, 'Release', example.target + '.exe'),
          path.join(directory, example.target + '.exe'),
        ]
      : [path.join(directory, example.target)];
  let executable;
  for (const candidate of candidates)
    try {
      await fs.access(candidate);
      executable = candidate;
      break;
    } catch {}
  if (!executable)
    throw new Error(`Cannot find the built example ${example.target}.`);
  const result = execFileSync(executable, [], {
    encoding: 'utf8',
    timeout: 15000,
  });
  if (!result.includes(example.output))
    throw new Error(`Unexpected output from ${example.target}.`);
}
console.log(
  'Compiled ' +
    `${targets.join(', ')}` +
    ' from the included sources. Checked deterministic ' +
    'output where configured. Server listeners were not ' +
    'started.',
);
