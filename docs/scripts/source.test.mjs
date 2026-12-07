import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs/promises';
import path from 'node:path';
import {execFileSync} from 'node:child_process';
import {root, bounded} from './lib.mjs';
import {
  extractRegion,
  readSnippet,
  assertReleaseSource,
  inputInventory,
  sourceRevision,
  inputHash,
  normalizedInput,
} from './source.mjs';
import {sealArtifact, verifyArtifact} from './artifact.mjs';
import {checkoutSnapshot, validateRef} from './reproduce.mjs';
import {reviewChanges} from './review-changes.mjs';

async function fixture(fn) {
  const parent = path.join(root, 'out', 'docs-source-tests');
  await fs.mkdir(parent, {recursive: true});
  const directory = await fs.mkdtemp(path.join(parent, 'case-'));
  try {
    return await fn(directory);
  } finally {
    await fs.rm(bounded(directory, path.join(root, 'out')), {
      recursive: true,
      force: true,
    });
  }
}
test('Named snippets survive line insertions, CRLF and nested regions', () => {
  const source =
    '// docs:begin outer\r\n  before();\r\n  // docs:begin ' +
    'inner\r\n  inside();\r\n  // docs:end inner\r\n  ' +
    'after();\r\n// docs:end outer\r\n';
  assert.equal(extractRegion(source, 'inner'), '  inside();\n');
  assert.equal(
    extractRegion('// unrelated new lines\n' + source, 'inner'),
    '  inside();\n',
  );
  assert.equal(
    extractRegion(source, 'outer'),
    '  before();\n  inside();\n  after();\n',
  );
  const raw =
    '// docs:begin raw\n  auto value = R"(\n  significant ' +
    'whitespace\n  )";\n// docs:end raw\n';
  assert.equal(
    extractRegion(raw, 'raw'),
    '  auto value = R"(\n  significant whitespace\n  )";\n',
  );
  assert.throws(() => extractRegion(source, 'missing'), /Missing/);
  assert.throws(
    () => extractRegion('// docs:begin a\ncode();', 'a'),
    /Unclosed/,
  );
  assert.throws(
    () => extractRegion('// docs:begin a\ncode();\n// docs:end b', 'a'),
    /Mismatched/,
  );
  assert.throws(
    () => extractRegion('// docs:begin a\n// docs:end a', 'a'),
    /Empty/,
  );
  assert.throws(
    () =>
      extractRegion(
        '// docs:begin a\na();\n// docs:end a\n// docs:begin ' +
          'a\nb();\n// docs:end a',
        'a',
      ),
    /Duplicate/,
  );
});
test(
  'Text inputs and shipped assets normalize line ' +
    'endings while binary bytes stay intact',
  () => {
    for (const file of [
      'orbit.css',
      'orbit.js',
      'chart.svg',
      'dobaConfig.cmake.in',
    ]) {
      assert.equal(
        inputHash(file, Buffer.from('first\r\nsecond\r\n')),
        inputHash(file, Buffer.from('first\nsecond\n')),
      );
      assert.equal(
        normalizedInput(file, Buffer.from('first\r\n')).toString(),
        'first\n',
      );
    }
    const bytes = Buffer.from([0, 13, 10, 255]);
    assert.deepEqual(normalizedInput('image.png', bytes), bytes);
  },
);
test('Inclusions preserve source syntax and reject traversal', async () => {
  const snippet = await readSnippet(
    'examples/protocol/custom_protocol/main.cpp#compose-server',
  );
  assert.match(snippet.code, /auto create_engine = \[\]\(\)/);
  assert.doesNotMatch(snippet.code, /docs:(?:begin|end)/);
  await assert.rejects(readSnippet('../outside.cpp'), /leaves repository/);
});
test(
  'The integrity manifest rejects changed, extra and ' + 'missing files',
  async () =>
    fixture(async (directory) => {
      await fs.writeFile(path.join(directory, 'index.html'), 'original');
      const initial = await sealArtifact(directory);
      assert.deepEqual(await verifyArtifact(directory), initial);
      assert.deepEqual(
        await sealArtifact(directory),
        initial,
        'Sealing unchanged bytes must be deterministic',
      );
      await fs.writeFile(path.join(directory, 'index.html'), 'changed');
      await assert.rejects(verifyArtifact(directory), /differs/);
      await fs.writeFile(path.join(directory, 'index.html'), 'original');
      await fs.writeFile(path.join(directory, 'extra.html'), 'extra');
      await assert.rejects(verifyArtifact(directory), /differs/);
      await fs.unlink(path.join(directory, 'extra.html'));
      await fs.mkdir(path.join(directory, 'out'));
      await fs.writeFile(path.join(directory, 'out', 'extra.txt'), 'extra');
      await assert.rejects(verifyArtifact(directory), /differs/);
      await fs.rm(path.join(directory, 'out'), {recursive: true});
      await fs.unlink(path.join(directory, 'index.html'));
      await assert.rejects(verifyArtifact(directory), /differs/);
    }),
);
test(
  'A requested Git revision is isolated from later ' +
    'commits and working changes',
  async () =>
    fixture(async (directory) => {
      const repository = path.join(directory, 'repository');
      await fs.mkdir(repository);
      const git = (args) =>
        execFileSync('git', ['-C', repository, ...args], {
          encoding: 'utf8',
          stdio: ['ignore', 'pipe', 'pipe'],
        }).trim();
      git(['init', '--quiet', '-b', 'main']);
      await fs.mkdir(path.join(repository, 'docs'));
      await fs.writeFile(
        path.join(repository, 'docs', '.node-version'),
        process.versions.node + '\n',
      );
      await fs.writeFile(path.join(repository, 'example.cpp'), 'first\n');
      const commit = () => {
        git(['add', '.']);
        git([
          '-c',
          'user.name=Documentation test',
          '-c',
          'user.email=docs-test@example.invalid',
          '-c',
          'commit.gpgsign=false',
          'commit',
          '--quiet',
          '-m',
          'Fixture revision',
        ]);
        return git(['rev-parse', 'HEAD']);
      };
      const original = commit();
      git(['tag', 'fixture-release']);
      assert.equal(
        (await assertReleaseSource({directory: repository})).revision,
        original,
      );
      await assert.rejects(
        assertReleaseSource({directory: repository, nodeVersion: '0.0.0'}),
        /require Node/,
      );
      await fs.writeFile(path.join(repository, 'example.cpp'), 'second\n');
      const next = commit();
      await fs.writeFile(path.join(repository, 'example.cpp'), 'uncommitted\n');
      await assert.rejects(
        assertReleaseSource({directory: repository}),
        /clean checkout/,
      );
      const workspace = path.join(directory, 'checkouts');
      for (const ref of ['fixture-release', original]) {
        const snapshot = await checkoutSnapshot({repository, ref, workspace});
        assert.equal(snapshot.revision, original);
        assert.equal(
          await fs.readFile(
            path.join(snapshot.checkout, 'example.cpp'),
            'utf8',
          ),
          'first\n',
        );
      }
      const current = await checkoutSnapshot({
        repository,
        ref: 'main',
        workspace,
      });
      assert.equal(current.revision, next);
      assert.equal(
        await fs.readFile(path.join(current.checkout, 'example.cpp'), 'utf8'),
        'second\n',
      );
    }),
);
test('Revision arguments cannot become Git command options', () => {
  for (const ref of [
    '--upload-pack=bad',
    '../main',
    'main..other',
    'main;bad',
    'main with spaces',
    'main.lock',
  ])
    assert.throws(() => validateRef(ref));
  assert.equal(validateRef('release/docs'), 'release/docs');
  assert.equal(validateRef('v0.1.0-beta1'), 'v0.1.0-beta1');
});
test(
  'Source changes identify directly linked pages and ' +
    'generated homepage snippets',
  async () => {
    const inputs = await inputInventory();
    const file = 'examples/protocol/custom_protocol/main.cpp';
    inputs[file] = 'previous-source-hash';
    const report = await reviewChanges({
      schemaVersion: 1,
      source: sourceRevision(),
      inputs,
      snippets: [{page: 'overview/index.md', file}],
    });
    assert.ok(report.changedInputs.includes(file));
    for (const page of ['overview/index.md', 'extend/protocols.md'])
      assert.ok(
        report.pagesToReview.some(
          (item) =>
            item.page === page && item.changedDependencies.includes(file),
        ),
        page + ' must be reviewed',
      );
  },
);
