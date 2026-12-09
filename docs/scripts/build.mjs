import fs from 'node:fs/promises';
import {statSync} from 'node:fs';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import MarkdownIt from 'markdown-it';
import hljs from 'highlight.js';
import {site} from '../site.config.mjs';
import {
  docs,
  root,
  content,
  output,
  slash,
  escape,
  slug,
  route,
  normalizeBase,
  walk,
  bounded,
} from './lib.mjs';
import {
  sourceRevision,
  assertReleaseSource,
  inputInventory,
  readSnippet,
  sha256,
  normalizedInput,
} from './source.mjs';
import {sealArtifact} from './artifact.mjs';
import {tutorialSetup} from './tutorials.mjs';
import {navigationTree, renderSidebar} from './navigation.mjs';

export async function build({
  base = '/',
  destination = output,
  release = false,
} = {}) {
  base = normalizeBase(base);
  const source = release ? await assertReleaseSource() : sourceRevision();
  const snippets = [];
  const heroSnippet = await readSnippet(
    'examples/protocol/custom_protocol/main.cpp#compose-server',
  );
  snippets.push({page: 'overview/index.md', ...heroSnippet, code: undefined});
  // Only generated directories inside out/ may be replaced.
  destination = bounded(destination, path.join(root, 'out'));
  const sources = (await walk(content)).filter((file) => file.endsWith('.md'));
  const pages = sources.map((file) => ({
    file,
    source: slash(path.relative(content, file)),
  }));
  for (const page of pages) {
    page.markdown = await fs.readFile(page.file, 'utf8');
    page.tutorial = await tutorialSetup(page.source);
    if (page.markdown.includes('<!-- tutorial-run -->')) {
      if (!page.tutorial)
        throw new Error('No runnable example for ' + page.source);
      page.markdown = page.markdown.replace(
        '<!-- tutorial-run -->',
        page.tutorial.markdown,
      );
    }
    page.learningPath = site.learningPaths.find((track) =>
      track.steps.some(([source]) => source === page.source),
    );
    for (const match of [
      ...page.markdown.matchAll(
        /<!-- include-source: ([a-zA-Z0-9_./#-]+) -->/g,
      ),
    ]) {
      const snippet = await readSnippet(match[1]);
      snippets.push({page: page.source, ...snippet, code: undefined});
      page.markdown = page.markdown.replace(
        match[0],
        '```' + snippet.language + '\n' + snippet.code + '```',
      );
    }
    if (/<!--\s*include-source:/.test(page.markdown))
      throw new Error(`Invalid source inclusion in ${page.source}.`);
    page.title =
      page.markdown.match(/^#\s+(.+)$/m)?.[1]?.replace(/`/g, '') ||
      path.basename(page.file, '.md');
    if (page.source === 'reference/protocol/contracts.md')
      page.title = 'Protocol contracts';
    if (page.source === 'reference/transport/contracts.md')
      page.title = 'Transport contracts';
    page.url = base + route(page.source);
    page.section =
      site.navigation.find(
        ([, source]) => source.split('/')[0] === page.source.split('/')[0],
      )?.[0] || 'Project';
  }
  const byFile = new Map(pages.map((page) => [page.file, page]));
  const bySource = new Map(pages.map((page) => [page.source, page]));
  const tree = navigationTree(pages);
  const pathPages = new Set();
  for (const track of site.learningPaths)
    for (const [source] of track.steps) {
      if (!bySource.has(source) || pathPages.has(source))
        throw new Error('Invalid learning path step: ' + source);
      pathPages.add(source);
    }
  const assets = new Map();
  const issues = [];
  const url = (source) => {
    const page = bySource.get(source);
    if (!page) throw new Error(`Unknown navigation page: ${source}`);
    return page.url;
  };
  function resolveLink(value, page) {
    if (/^(?:[a-z][a-z\d+.-]*:|\/\/|#)/i.test(value)) return value;
    const [, pathname, suffix = ''] = value.match(/^([^?#]*)([?#].*)?$/) || [];
    if (!pathname) return value;
    const absolute = path.resolve(
      path.dirname(page.file),
      decodeURIComponent(pathname),
    );
    if (!absolute.startsWith(root + path.sep))
      throw new Error(`Link leaves repository: ${page.source}: ${value}`);
    const target = byFile.get(absolute);
    if (target) return target.url + suffix;
    // Repository resources are checked locally even when served by GitHub.
    assets.set(absolute, null);
    const relative = slash(path.relative(root, absolute));
    if (/\.(svg|png|jpe?g|webp|gif|json|pdf|woff2?)$/i.test(absolute)) {
      const asset = 'assets/content/' + relative;
      assets.set(absolute, asset);
      return base + asset + suffix;
    }
    let kind = 'blob';
    try {
      if (statSync(absolute).isDirectory()) kind = 'tree';
    } catch {
      /* Reported with the source-link inventory below. */
    }
    return `${site.repository}/${kind}/${source.revision}/${relative}${suffix}`;
  }
  const md = new MarkdownIt({
    html: true,
    linkify: true,
    highlight(code, language) {
      return language && hljs.getLanguage(language)
        ? hljs.highlight(code, {language, ignoreIllegals: true}).value
        : escape(code);
    },
  });
  const originalLink =
    md.renderer.rules.link_open ||
    ((tokens, index, options, env, self) =>
      self.renderToken(tokens, index, options));
  md.renderer.rules.link_open = (tokens, index, options, env, self) => {
    const token = tokens[index];
    token.attrSet('href', resolveLink(token.attrGet('href'), env.page));
    return originalLink(tokens, index, options, env, self);
  };
  const originalImage = md.renderer.rules.image;
  md.renderer.rules.image = (tokens, index, options, env, self) => {
    const token = tokens[index];
    token.attrSet('src', resolveLink(token.attrGet('src'), env.page));
    token.attrSet('loading', 'lazy');
    token.attrSet('decoding', 'async');
    return originalImage(tokens, index, options, env, self);
  };
  const rawBlock = md.renderer.rules.html_block;
  const rawInline = md.renderer.rules.html_inline;
  function raw(tokens, index, options, env, self, original) {
    const rendered = original
      ? original(tokens, index, options, env, self)
      : tokens[index].content;
    return rendered.replace(
      /\b(href|src)="([^"]+)"/g,
      (_, attribute, value) =>
        `${attribute}="${escape(resolveLink(value, env.page))}"`,
    );
  }
  md.renderer.rules.html_block = (...args) => raw(...args, rawBlock);
  md.renderer.rules.html_inline = (...args) => raw(...args, rawInline);
  const fence = md.renderer.rules.fence;
  md.renderer.rules.fence = (tokens, index, options, env, self) =>
    '<div class="code-block"><div ' +
    'class="code-toolbar"><span>' +
    `${escape(tokens[index].info.trim() || 'code')}` +
    '</span><button type="button" class="copy-code" ' +
    'aria-label="Copy code">Copy</button></div>' +
    `${fence(tokens, index, options, env, self)}` +
    '</div>';
  md.renderer.rules.heading_open = (tokens, index, options, env, self) => {
    const token = tokens[index];
    const label =
      tokens[index + 1].children
        ?.map((child) => (child.type === 'html_inline' ? '' : child.content))
        .join('') || tokens[index + 1].content;
    let id = slug(label) || 'section';
    let counter = 2;
    while (env.ids.has(id)) id = `${slug(label)}-${counter++}`;
    env.ids.add(id);
    token.attrSet('id', id);
    if (['h2', 'h3'].includes(token.tag))
      env.toc.push({id, label, level: token.tag});
    return self.renderToken(tokens, index, options);
  };
  md.renderer.rules.table_open = () => '<div class="table-scroll"><table>\n';
  md.renderer.rules.table_close = () => '</table></div>\n';

  function sidebar(page) {
    return renderSidebar(tree, page, {url, repository: site.repository});
  }
  function header(page) {
    return (
      '<a class="skip-link" href="#main">Skip to ' +
      'content</a><header class="site-header"><a ' +
      'class="brand" href="' +
      `${base}` +
      '" aria-label="doba documentation ' +
      'home">doba<span>.</span><small>MARTIAN LABS / ' +
      'DOCS</small></a><nav class="header-links" ' +
      'aria-label="Main navigation"><a href="' +
      `${url('learn/index.md')}` +
      '"' +
      `${page.section === 'Start here' ? ' aria-current="page"' : ''}` +
      '>Start here</a><a href="' +
      `${url('examples/index.md')}` +
      '"' +
      `${page.section === 'Tutorials' ? ' aria-current="page"' : ''}` +
      '>Tutorials</a><a href="' +
      `${url('reference/index.md')}` +
      '"' +
      `${page.section === 'API reference' ? ' aria-current="page"' : ''}` +
      '>API reference</a></nav><button ' +
      'class="search-trigger" type="button" ' +
      'aria-haspopup="dialog" ' +
      'aria-controls="search-dialog"><span>Search ' +
      'docs</span><kbd>Ctrl K</kbd></button><button ' +
      'class="menu-toggle" type="button" ' +
      'aria-expanded="false" ' +
      'aria-controls="docs-navigation">Menu</button></hea' +
      'der>'
    );
  }
  function searchDialog() {
    return (
      '<dialog id="search-dialog" ' +
      'aria-labelledby="search-title"><div ' +
      'class="search-dialog-header"><h2 ' +
      'id="search-title">Find your next step.</h2><button ' +
      'class="close-search" type="button" ' +
      'aria-label="Close search">Close</button></div><lab' +
      'el class="visually-hidden" ' +
      'for="search-input">Search ' +
      'documentation</label><input id="search-input" ' +
      'type="search" placeholder="Try engine, TLS, custom ' +
      'transport…" autocomplete="off"><p ' +
      'id="search-status" role="status">Search tutorials, ' +
      'guides and API reference.</p><div ' +
      'id="search-results"></div></dialog><div ' +
      'class="visually-hidden" id="copy-status" ' +
      'role="status"></div>'
    );
  }
  function previousNext(page) {
    if (page.learningPath) {
      const track = page.learningPath,
        index = track.steps.findIndex(([source]) => source === page.source);
      const prev = track.steps[index - 1],
        next = track.steps[index + 1];
      return (
        '<nav class="page-turns" aria-label="Tutorial ' +
        'navigation"><a href="' +
        `${url(prev ? prev[0] : 'learn/index.md')}` +
        '"><small>' +
        `${prev ? 'Previous step' : 'Choose a path'}` +
        '</small>' +
        `${escape(prev ? prev[1] : 'Start here')}` +
        '</a><a href="' +
        `${url(next ? next[0] : 'examples/index.md')}` +
        '"><small>' +
        `${next ? 'Next step' : 'Path complete — keep exploring'}` +
        '</small>' +
        `${escape(next ? next[1] : 'Find your next tutorial')}` +
        '</a></nav>'
      );
    }
    if (page.tutorial)
      return (
        '<nav class="page-turns" aria-label="Tutorial ' +
        'navigation"><a href="' +
        `${url('examples/index.md')}` +
        '"><small>Keep exploring</small>All tutorials</a><a ' +
        'href="' +
        `${url('learn/index.md')}` +
        '"><small>Want a guided route?</small>Choose a ' +
        'learning path</a></nav>'
      );
    const journey = site.journeys[page.section];
    if (!journey) return '';
    const index = journey.indexOf(page.source);
    if (index < 0) return '';
    const prev = bySource.get(journey[index - 1]);
    const next = bySource.get(journey[index + 1]);
    return (
      '<nav class="page-turns" aria-label="Article ' +
      'navigation">' +
      `${
        prev
          ? '<a href="' +
            `${prev.url}` +
            '"><small>Previous</small>' +
            `${escape(prev.title)}` +
            '</a>'
          : '<span></span>'
      }` +
      `${
        next
          ? '<a href="' +
            `${next.url}` +
            '"><small>Next</small>' +
            `${escape(next.title)}` +
            '</a>'
          : ''
      }` +
      '</nav>'
    );
  }
  function pathContext(page) {
    if (!page.learningPath) return '';
    const track = page.learningPath,
      index = track.steps.findIndex(([source]) => source === page.source);
    return (
      '<div class="path-progress"><a href="' +
      `${url('learn/index.md')}` +
      '#' +
      `${slug(track.label)}` +
      '">' +
      `${escape(track.label)}` +
      '</a><span>Step ' +
      `${index + 1}` +
      ' of ' +
      `${track.steps.length}` +
      '</span><progress aria-label="Learning path ' +
      'position" value="' +
      `${index + 1}` +
      '" max="' +
      `${track.steps.length}` +
      '"></progress></div>'
    );
  }
  function home() {
    return (
      '<main id="main" class="home"><section ' +
      'class="home-hero"><div class="hero-copy"><p ' +
      'class="eyebrow">Header-only C++20 / Server ' +
      'technology</p><h1>Your protocol.<br>Your ' +
      'transport.<br><span>Your server.</span></h1><p ' +
      'class="hero-intro">Build on first-class engines ' +
      'and transports.<br>Or bring your own. doba ' +
      'connects the pieces.</p><div ' +
      'class="hero-actions"><a class="button primary" ' +
      'href="' +
      `${url('learn/index.md')}` +
      '">Start building</a><a class="button secondary" ' +
      'href="' +
      `${url('extend/index.md')}` +
      '">Bring your own</a></div><p ' +
      'class="hero-footnote">LINUX + WINDOWS ' +
      '<span>COMPILE-TIME CONTRACTS</span></p></div><div ' +
      'class="hero-visual"><div class="orbital-system" ' +
      'role="img" aria-label="A Martian planet surrounded ' +
      'by protocol and transport orbits"><div ' +
      'class="orbit orbit-a"></div><div class="orbit ' +
      'orbit-b"></div><div class="planet"><div ' +
      'class="planet-band"></div><div class="crater ' +
      'crater-a"></div><div class="crater ' +
      'crater-b"></div><div class="crater ' +
      'crater-c"></div></div><span class="orbit-label ' +
      'label-engine">PROTOCOL ENGINE</span><span ' +
      'class="orbit-label label-transport">TRANSPORT</spa' +
      'n></div><p class="visual-caption">INDEPENDENT ' +
      'PIECES. SHARED CONTRACTS.</p></div></section><sect' +
      'ion class="entry-paths" aria-label="Choose your ' +
      'learning path">' +
      `${site.learningPaths
        .map(
          (track, index) =>
            '<a href="' +
            `${url(track.steps[0][0])}` +
            '"><span class="eyebrow">' +
            `${
              index === 0
                ? 'New here? Start with a reply'
                : 'Bring your own / Guided path'
            }` +
            '</span><h2>' +
            `${escape(track.label)}` +
            '</h2><p>' +
            `${escape(track.description)}` +
            '</p><span class="path-card-action">' +
            `${track.steps.length}` +
            ' steps · Start building →</span></a>',
        )
        .join('')}` +
      '</section><section class="composition-section"><di' +
      'v><p class="eyebrow">Understand the ' +
      'boundary</p><h2>One framework.<br>Many ways to ' +
      'connect.</h2><p>A protocol engine interprets ' +
      'messages. A transport owns delivery. The generic ' +
      'server composes them without requiring HTTP ' +
      'types.</p><a class="text-link" href="' +
      `${url('learn/core-model.md')}` +
      '">Explore the core model</a></div><div ' +
      'class="composition-diagram" aria-label="An ' +
      'application combines a protocol engine with a ' +
      'transport"><div class="diagram-label">YOUR ' +
      'APPLICATION</div><div ' +
      'class="diagram-options"><span>HTTP/1.1 ' +
      'engine</span><span>Your engine</span></div><div ' +
      'class="diagram-contract">ENGINE / TRANSPORT ' +
      'CONTRACT</div><div class="diagram-options"><span>T' +
      'CP</span><span>TLS</span><span>Your ' +
      'transport</span></div><div ' +
      'class="diagram-label">LINUX / WINDOWS / YOUR ' +
      'INTEGRATION</div></div></section><section ' +
      'class="extension-preview"><div ' +
      'class="extension-code"><div ' +
      'class="code-toolbar"><span>Compose your server / ' +
      'C++20</span></div><pre><code>' +
      `${hljs.highlight(heroSnippet.code, {language: 'cpp'}).value}` +
      '</code></pre></div><div><p class="eyebrow">A ' +
      'different conversation</p><h2>Keep TCP.<br>Bring a ' +
      'protocol.</h2><p>The bundled line-based echo ' +
      'example uses a custom engine over TCP. No HTTP ' +
      'routing required.</p><a class="text-link" href="' +
      `${url('extend/protocols.md')}` +
      '">Build a protocol engine</a></div></section><sect' +
      'ion class="evidence-section"><div><p ' +
      'class="eyebrow">Performance &amp; ' +
      'quality</p><h2>Understand the ' +
      'evidence.</h2><p>Explore measured workloads, ' +
      'methodology and qualification limits. Every result ' +
      'belongs to a specific implementation and tested ' +
      'snapshot.</p></div><div class="evidence-links"><a ' +
      'href="' +
      `${url('performance/benchmarks.md')}` +
      '"><span>HTTP/1.1 / Local HttpArena ' +
      'campaign</span>Benchmarks &amp; methodology</a><a ' +
      'href="' +
      `${url('performance/coverage.md')}` +
      '"><span>Linux + Windows / Historical ' +
      'snapshots</span>Coverage &amp; ' +
      'qualification</a></div></section></main>'
    );
  }
  const search = [];
  const rendered = [];
  for (const page of pages) {
    const ids = new Set(
      [...page.markdown.matchAll(/<a\b[^>]*(?:id|name)="([^"]+)"/g)].map(
        (match) => match[1],
      ),
    );
    const env = {page, ids, toc: []};
    const html = md.render(page.markdown, env);
    const summary = html
      .replace(/<pre[\s\S]*?<\/pre>/g, ' ')
      .replace(/<[^>]+>/g, ' ')
      .replace(/&[a-z#\d]+;/g, ' ')
      .replace(/\s+/g, ' ')
      .trim();
    const description =
      page.source === 'overview/index.md'
        ? site.description
        : summary.replace(page.title, '').trim().slice(0, 170);
    search.push({
      title: page.title,
      section: page.section,
      url: page.url,
      text: summary.slice(0, 30000),
    });
    const isHome = page.source === 'overview/index.md';
    const toc = env.toc.filter((item) => item.level === 'h2').slice(0, 24);
    const body = isHome
      ? home()
      : '<div class="docs-shell">' +
        `${sidebar(page)}` +
        '<main id="main" class="article-main"><div ' +
        'class="article-meta"><a href="' +
        `${base}` +
        '">Docs</a><span>/</span><span>' +
        `${escape(page.section)}` +
        '</span></div>' +
        `${
          page.section === 'API reference'
            ? '<p class="eyebrow">Reference / ' +
              (/\bimplementation[- ](?:only|details?)|\binternal\b/i.test(
                page.markdown.slice(0, 1200),
              )
                ? 'Implementation details'
                : 'API &amp; contracts') +
              '</p>'
            : ''
        }` +
        `${pathContext(page)}` +
        '<article class="prose">' +
        `${html}` +
        '</article>' +
        `${previousNext(page)}` +
        '<div class="article-source"><span>Found something ' +
        'to improve? The page source is right ' +
        'here.</span><a href="' +
        `${site.repository}` +
        '/blob/' +
        `${source.revision}` +
        '/docs/content/' +
        `${page.source}` +
        '">View page source</a></div></main><aside ' +
        'class="on-this-page" aria-label="On this page">' +
        `${
          toc.length
            ? '<p class="sidebar-label">On this page</p>' +
              toc
                .map(
                  (item) => `<a href="#${item.id}">${escape(item.label)}</a>`,
                )
                .join('')
            : ''
        }` +
        '</aside></div>';
    const document =
      '<!doctype html>\n<html lang="en"><head><meta ' +
      'charset="utf-8"><meta name="viewport" ' +
      'content="width=device-width, ' +
      'initial-scale=1"><meta name="color-scheme" ' +
      'content="dark"><meta name="description" content="' +
      `${escape(description)}` +
      '"><meta name="theme-color" ' +
      'content="#0b0c0f"><title>' +
      `${
        isHome
          ? 'doba — Your protocol. Your transport. Your server.'
          : escape(page.title) + ' · doba docs'
      }` +
      '</title><link rel="icon" href="' +
      `${base}` +
      'assets/favicon.svg" type="image/svg+xml"><link ' +
      'rel="stylesheet" href="' +
      `${base}` +
      'assets/orbit.css"><script src="' +
      `${base}` +
      'assets/orbit.js" defer data-base="' +
      `${base}` +
      '"></script></head><body>' +
      `${header(page)}` +
      `${body}` +
      '<footer class="site-footer"><a ' +
      'href="https://www.martianlabs.dev">MARTIAN ' +
      'LABS</a><span>BRING A COMPILER. BRING A ' +
      'PROTOCOL.</span><a href="' +
      `${site.repository}` +
      '">GitHub</a></footer>' +
      `${searchDialog()}` +
      '</body></html>\n';
    rendered.push({page, document});
  }
  for (const [asset] of assets)
    try {
      await fs.stat(asset);
    } catch {
      issues.push(slash(path.relative(root, asset)));
    }
  if (issues.length)
    throw new Error(
      'Missing repository link targets:\n' + [...new Set(issues)].join('\n'),
    );
  const inputs = await inputInventory([...assets.keys()]);
  if (release) {
    const current = await assertReleaseSource();
    if (current.revision !== source.revision)
      throw new Error('Source revision changed during generation.');
  }
  await fs.rm(destination, {recursive: true, force: true});
  await fs.mkdir(path.join(destination, 'assets'), {recursive: true});
  for (const file of await walk(path.join(docs, 'theme'))) {
    const target = bounded(
      path.join(
        destination,
        'assets',
        path.relative(path.join(docs, 'theme'), file),
      ),
      destination,
    );
    await fs.mkdir(path.dirname(target), {recursive: true});
    await fs.writeFile(target, normalizedInput(file, await fs.readFile(file)));
  }
  for (const [asset, target] of assets)
    if (target) {
      const targetPath = bounded(path.join(destination, target), destination);
      await fs.mkdir(path.dirname(targetPath), {recursive: true});
      await fs.writeFile(
        targetPath,
        normalizedInput(asset, await fs.readFile(asset)),
      );
    }
  for (const {page, document} of rendered) {
    const target = bounded(
      path.join(destination, route(page.source), 'index.html'),
      destination,
    );
    await fs.mkdir(path.dirname(target), {recursive: true});
    await fs.writeFile(target, document);
  }
  await fs.writeFile(
    path.join(destination, 'search-index.json'),
    JSON.stringify(search),
  );
  await fs.writeFile(
    path.join(destination, 'site-manifest.json'),
    JSON.stringify(
      {
        base,
        pages: pages.map(({source, url, title, section}) => ({
          source,
          url,
          title,
          section,
        })),
      },
      null,
      2,
    ),
  );
  await fs.writeFile(
    path.join(destination, 'build-info.json'),
    JSON.stringify(
      {
        schemaVersion: 1,
        repository: site.repository,
        source,
        mode: release ? 'release' : 'preview',
        node: process.versions.node,
        base,
        inputsSha256: sha256(JSON.stringify(inputs)),
        inputs,
        snippets,
      },
      null,
      2,
    ) + '\n',
  );
  await fs.writeFile(
    path.join(destination, '404.html'),
    '<!doctype html><html lang="en"><head><meta ' +
      'charset="utf-8"><meta name="viewport" ' +
      'content="width=device-width, ' +
      'initial-scale=1"><title>Page not found · ' +
      'doba</title><link rel="stylesheet" href="' +
      `${base}` +
      'assets/orbit.css"></head><body><main ' +
      'class="not-found"><p class="eyebrow">404 / Signal ' +
      "lost</p><h1>Let's reconnect.</h1><p>This page " +
      'could not be found.</p><a class="button primary" ' +
      'href="' +
      `${base}` +
      '">Documentation home</a></main></body></html>',
  );
  const integrity = await sealArtifact(destination);
  console.log(
    'Built ' +
      `${pages.length}` +
      ' Orbit pages at ' +
      `${destination}` +
      ' (base ' +
      `${base}` +
      '; ' +
      `${source.revision.slice(0, 12)}` +
      `${source.dirty ? ' + local changes' : ''}` +
      '; ' +
      `${release ? 'release' : 'preview'}` +
      ').',
  );
  return {pages, destination, base, source, integrity};
}
if (
  process.argv[1] &&
  fileURLToPath(import.meta.url) === path.resolve(process.argv[1])
) {
  const index = process.argv.indexOf('--base');
  await build({
    base: index < 0 ? '/' : process.argv[index + 1],
    release: process.argv.includes('--release'),
  });
}
