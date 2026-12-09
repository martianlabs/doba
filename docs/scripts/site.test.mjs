import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs/promises';
import path from 'node:path';
import {build} from './build.mjs';
import {check} from './check.mjs';
import {root, normalizeBase, bounded, route} from './lib.mjs';
import {site} from '../site.config.mjs';
import {tutorialSetup} from './tutorials.mjs';

test(
  'Orbit builds a complete, reachable site and ' + 'preserves source examples',
  async () => {
    const destination = path.join(root, 'out', 'docs-default-test');
    const {pages, source: revision} = await build({destination});
    assert.ok(
      pages.length > 240,
      'The full reference and examples must migrate',
    );
    for (const page of pages)
      for (const block of page.markdown.matchAll(
        /^```(?:cpp|c\+\+)[^\n]*\n([\s\S]*?)^```/gm,
      )) {
        assert.doesNotMatch(
          block[1],
          /\[[^\]\n]*\]\(\.\.?\//,
          'A Markdown link rewrite must not alter C++ lambda ' +
            'parameters in ' +
            `${page.source}`,
        );
      }
    await check(destination);
    const home = await fs.readFile(
      path.join(destination, 'index.html'),
      'utf8',
    );
    assert.match(home, /Your protocol/);
    assert.match(home, /Your transport/);
    assert.match(home, /Bring your own/);
    const expectedSources = new Set(pages.map((page) => page.source));
    for (const source of [
      'learn/getting-started.md',
      'extend/protocols.md',
      'reference/protocol/http/v11/engine.md',
      'performance/coverage.md',
    ]) {
      const html = await fs.readFile(
        path.join(destination, route(source), 'index.html'),
        'utf8',
      );
      const tree = html.match(
        /<nav class="documentation-tree"[^>]*>([\s\S]*?)<\/nav>/,
      )?.[1];
      assert.ok(
        tree,
        'Every article must offer the complete documentation tree',
      );
      const links = [...tree.matchAll(/data-doc-page="([^"]+)"/g)].map(
        (match) => match[1],
      );
      assert.equal(
        links.length,
        new Set(links).size,
        'A page belongs in one sidebar group',
      );
      assert.deepEqual(
        new Set(links),
        expectedSources,
        'Every guide, example and reference must be ' +
          'reachable directly from the sidebar',
      );
      assert.ok(tree.includes(`data-doc-page="${source}" aria-current="page"`));
      assert.match(
        tree,
        /<details open data-active="true">/,
        'The current branch opens automatically',
      );
      assert.doesNotMatch(
        html,
        new RegExp(
          'Project roadmap|Release target|Next release ' +
            'work|release-history',
          '',
        ),
      );
    }
    assert.ok(!pages.some((page) => page.source.startsWith('project/')));
    await assert.rejects(
      fs.access(path.join(destination, 'project', 'roadmap', 'index.html')),
    );
    for (const track of site.learningPaths) {
      const hub = await fs.readFile(
        path.join(root, 'docs/content/learn/index.md'),
        'utf8',
      );
      let last = -1;
      for (let index = 0; index < track.steps.length; index++) {
        const [source, label] = track.steps[index];
        const current = pages.find((page) => page.source === source);
        const html = await fs.readFile(
          path.join(destination, route(source), 'index.html'),
          'utf8',
        );
        assert.ok(html.includes(`Step ${index + 1} of ${track.steps.length}`));
        assert.match(html, /aria-current="step"/);
        assert.match(html, /aria-label="Tutorial navigation"/);
        const next = track.steps[index + 1];
        assert.ok(
          html.includes(
            'href="/' +
              `${next ? route(next[0]) : 'examples/'}` +
              '"><small>' +
              `${next ? 'Next step' : 'Path complete'}`,
          ),
          'Next must follow the learning path across sections',
        );
        assert.ok(
          html.includes('cmake --build out/build/tutorials'),
          'Every path step can be built',
        );
        assert.match(
          current.markdown,
          new RegExp(
            '## Make it yours|## Try a missing value|## Try the ' +
              'async version',
            '',
          ),
        );
        // Hub labels may include a little more context; its links still follow
        // exactly the same order as the generator's learning paths.
        const linkPosition = hub.indexOf(source.replace(/^learn\//, ''));
        assert.ok(
          linkPosition > last,
          `The start page must follow ${track.id} step order: ${label}`,
        );
        last = linkPosition;
      }
    }
    for (const page of pages.filter((page) =>
      page.source.startsWith('examples/'),
    )) {
      const setup = await tutorialSetup(page.source);
      if (!setup) continue;
      if (
        [
          'examples/protocol/custom_protocol/index.md',
          'examples/transport/custom_transport/index.md',
        ].includes(page.source)
      ) {
        assert.match(page.markdown, /Start the step-by-step tutorial/);
        continue;
      }
      assert.ok(
        page.markdown.includes(`--target ${setup.target}`),
        page.source + ' needs its own build command',
      );
      assert.match(page.markdown, /### Linux/);
      assert.match(page.markdown, /### Windows with Visual Studio/);
      assert.match(page.markdown, /complete source/);
      assert.match(
        page.markdown,
        new RegExp(
          '## Make it yours|## Try a missing value|## Try the ' +
            'async version',
          '',
        ),
      );
    }
    const protocol = await fs.readFile(
      path.join(destination, 'extend/protocols/index.html'),
      'utf8',
    );
    assert.match(protocol, /kMaximumLineSize/);
    assert.match(protocol, /on_processing_turn/);
    assert.ok(
      protocol.includes(
        `/blob/${revision.revision}/examples/protocol/custom_protocol/main.cpp`,
      ),
    );
    assert.ok(!protocol.includes('github.com/martianlabs/doba/blob/main/'));
    const provenance = JSON.parse(
      await fs.readFile(path.join(destination, 'build-info.json'), 'utf8'),
    );
    assert.equal(provenance.source.revision, revision.revision);
    assert.equal(provenance.mode, 'preview');
    assert.ok(
      provenance.snippets.some(
        (item) =>
          item.page === 'overview/index.md' && item.region === 'compose-server',
      ),
    );
    const transport = await fs.readFile(
      path.join(destination, 'extend/transports/index.html'),
      'utf8',
    );
    assert.match(transport, /close_requested_/);
    assert.match(transport, /turn_after_output_drained/);
    for (const sample of ['common/filesystem', 'http/v11/file_download']) {
      const source = await fs.readFile(
        path.join(root, 'docs/content/examples', sample, 'index.md'),
        'utf8',
      );
      assert.ok(
        source.includes(`docs/content/examples/${sample} index.md`),
        'File-backed examples must use a file that survived migration',
      );
      await fs.access(
        path.join(root, 'docs/content/examples', sample, 'index.md'),
      );
    }
    await fs.rm(bounded(destination, path.join(root, 'out')), {
      recursive: true,
      force: true,
    });
  },
);
test(
  'A subpath deployment has working page, anchor, ' + 'search and asset URLs',
  async () => {
    const destination = path.join(root, 'out', 'docs-prefix-test');
    try {
      await build({base: '/doba/', destination});
      await check(destination, {repository: false});
      const index = JSON.parse(
        await fs.readFile(path.join(destination, 'search-index.json'), 'utf8'),
      );
      assert.ok(index.every((page) => page.url.startsWith('/doba/')));
    } finally {
      await fs.rm(bounded(destination, path.join(root, 'out')), {
        recursive: true,
        force: true,
      });
    }
  },
);
test('Build destinations and deployment paths stay bounded', () => {
  assert.throws(() => bounded(root, path.join(root, 'out')));
  assert.throws(() => normalizeBase('//example.com/'));
  assert.throws(() => normalizeBase('/../'));
  assert.equal(route('overview/index.md'), '');
  assert.equal(route('reference/server.md'), 'reference/server/');
  assert.equal(route('examples/index.md'), 'examples/');
});
