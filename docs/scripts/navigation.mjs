import path from 'node:path';
import {escape} from './lib.mjs';

const directoryLabels = {
  auth: 'Authentication',
  headers: 'Headers',
  body: 'Bodies',
  rules: 'Framing rules',
};

// Every page is assigned once. New pages inside a known area join its tree
// automatically; the final completeness check catches new, unclassified areas.
export function navigationTree(pages) {
  const claimed = new Set();
  const leaf = (page) => {
    claimed.add(page.source);
    return {label: page.title, source: page.source};
  };
  function group(
    label,
    prefix,
    {recursive = false, overviewLabel = 'Overview'} = {},
  ) {
    const members = pages.filter((page) => page.source.startsWith(prefix));
    const index = members.find((page) => page.source === prefix + 'index.md');
    const children = members
      .filter(
        (page) =>
          page !== index &&
          (!recursive || path.posix.dirname(page.source) + '/' === prefix),
      )
      .map(leaf);
    if (index) claimed.add(index.source);
    if (recursive) {
      const directories = [
        ...new Set(
          members
            .filter((page) => path.posix.dirname(page.source) + '/' !== prefix)
            .map((page) => page.source.slice(prefix.length).split('/')[0]),
        ),
      ].sort();
      for (const directory of directories)
        children.push(
          group(
            directoryLabels[directory] || directory,
            prefix + directory + '/',
            {recursive: true},
          ),
        );
    }
    return {label, source: index?.source, overviewLabel, children};
  }
  const referenceRoot = pages.filter(
    (page) =>
      path.posix.dirname(page.source) === 'reference' &&
      page.source !== 'reference/index.md',
  );
  const protocolRoot = pages.filter(
    (page) => path.posix.dirname(page.source) === 'reference/protocol',
  );
  const referenceIndex = pages.find(
    (page) => page.source === 'reference/index.md',
  );
  if (referenceIndex) claimed.add(referenceIndex.source);
  const transports = group('Transports', 'reference/transport/', {
    recursive: true,
  });
  const transportPages = transports.children;
  const take = (predicate) =>
    transportPages.filter((node) =>
      predicate(path.posix.basename(node.source, '.md')),
    );
  const tcp = take(
    (name) =>
      name.startsWith('tcp') &&
      !name.startsWith('tcp_linux') &&
      !name.startsWith('tcp_windows'),
  );
  const tls = take((name) => name.startsWith('tls'));
  const linux = take((name) => name.startsWith('tcp_linux'));
  const windows = take((name) => name.startsWith('tcp_windows'));
  const nested = new Set([...tcp, ...tls, ...linux, ...windows]);
  transports.children = [
    ...transportPages.filter((node) => !nested.has(node)),
    {label: 'TCP', children: tcp},
    {label: 'TLS', children: tls},
    {
      label: 'Native backends',
      children: [
        {label: 'Linux', children: linux},
        {label: 'Windows', children: windows},
      ],
    },
  ];
  const reference = {
    label: 'API reference',
    source: referenceIndex?.source,
    overviewLabel: 'API overview',
    children: [
      {label: 'Server and contracts', children: referenceRoot.map(leaf)},
      {label: 'Protocol contracts', children: protocolRoot.map(leaf)},
      group('HTTP utilities', 'reference/protocol/http/common/', {
        recursive: true,
      }),
      group('HTTP/1.1 engine', 'reference/protocol/http/v11/', {
        recursive: true,
      }),
      transports,
      group('Common utilities', 'reference/common/', {recursive: true}),
      group('Platform internals', 'reference/network/', {recursive: true}),
    ],
  };
  const examplesIndex = pages.find(
    (page) => page.source === 'examples/index.md',
  );
  if (examplesIndex) claimed.add(examplesIndex.source);
  const http = group('HTTP/1.1', 'examples/http/v11/', {
    overviewLabel: 'HTTP tutorial overview',
  });
  const buckets = [
    ['First reply', ['hello_world']],
    [
      'Routes and controllers',
      [
        'static_routes',
        'parametrized_routes',
        'wildcard_routes',
        'controllers',
      ],
    ],
    [
      'Read a request',
      ['request_information', 'query_parameters', 'request_headers', 'cookies'],
    ],
    [
      'Request bodies and limits',
      ['request_body_text', 'request_body_binary', 'request_limits'],
    ],
    [
      'Build a response',
      [
        'response_statuses',
        'response_headers',
        'response_body_values',
        'response_body_writers',
        'large_response_bodies',
        'head_requests',
      ],
    ],
    ['Serve files', ['file_download', 'static_file_server']],
    [
      'Middleware and authentication',
      ['middleware', 'basic_auth', 'bearer_auth'],
    ],
    ['Async handlers', ['async_routes', 'processing_turns']],
    ['HTTPS', ['https_hello_world']],
    [
      'Customize HTTP',
      ['custom_http_request', 'custom_http_response', 'custom_http_router'],
    ],
  ];
  const assigned = new Set();
  const topics = buckets
    .map(([label, keys]) => ({
      label,
      children: keys.flatMap((key) => {
        const item = http.children.find(
          (item) => item.source === `examples/http/v11/${key}/index.md`,
        );
        if (!item) return [];
        assigned.add(item.source);
        return [item];
      }),
    }))
    .filter((topic) => topic.children.length);
  const extra = http.children.filter((item) => !assigned.has(item.source));
  if (extra.length)
    topics.push({label: 'More HTTP tutorials', children: extra});
  http.children = topics;
  const start = group('Start here', 'learn/', {
    overviewLabel: 'Choose a learning path',
  });
  const firstSteps = [
    'learn/getting-started.md',
    'learn/core-model.md',
    'learn/limits-and-operation.md',
  ];
  start.children.sort((a, b) => {
    const rank = (node) => {
      const index = firstSteps.indexOf(node.source);
      return index < 0 ? firstSteps.length : index;
    };
    return rank(a) - rank(b);
  });
  const tree = [
    ...pages
      .filter((page) => page.source === 'overview/index.md')
      .map((page) => ({...leaf(page), label: 'Overview'})),
    start,
    {
      label: 'Guides',
      children: [
        group('Protocols', 'protocols/'),
        group('Transports', 'transports/'),
        group('Bring your own', 'extend/'),
      ],
    },
    {
      label: 'Tutorials',
      source: examplesIndex?.source,
      overviewLabel: 'All tutorials',
      children: [
        group('Your own protocol', 'examples/protocol/'),
        group('Your own transport', 'examples/transport/'),
        http,
        group('Common utilities', 'examples/common/', {
          overviewLabel: 'Utility tutorial overview',
        }),
      ],
    },
    reference,
    group('Performance & quality', 'performance/'),
  ];
  const missing = pages.filter((page) => !claimed.has(page.source));
  if (missing.length)
    throw new Error(
      'Pages missing from sidebar: ' +
        missing.map((page) => page.source).join(', '),
    );
  return tree;
}

export function renderSidebar(tree, page, {url, repository}) {
  const contains = (node) =>
    node.source === page.source || node.children?.some(contains);
  const link = (source, label) =>
    '<a href="' +
    `${url(source)}` +
    '" data-doc-page="' +
    `${escape(source)}` +
    '"' +
    `${source === page.source ? ' aria-current="page"' : ''}` +
    '>' +
    `${escape(label)}` +
    '</a>';
  function branch(node) {
    if (!node.children?.length)
      return node.source ? `<li>${link(node.source, node.label)}</li>` : '';
    const active = contains(node);
    return (
      '<li><details' +
      `${active ? ' open data-active="true"' : ''}` +
      '><summary>' +
      `${escape(node.label)}` +
      '</summary><ul>' +
      `${
        node.source
          ? `<li>${link(node.source, node.overviewLabel || 'Overview')}</li>`
          : ''
      }` +
      `${node.children.map(branch).join('')}` +
      '</ul></details></li>'
    );
  }
  const track = page.learningPath;
  const journey = track
    ? '<nav class="local-nav" aria-label="Learning ' +
      'path"><div class="sidebar-label">' +
      `${escape(track.label)}` +
      '</div><ol class="path-steps">' +
      `${track.steps
        .map(
          ([source, label]) =>
            '<li><a href="' +
            `${url(source)}` +
            '"' +
            `${source === page.source ? ' aria-current="step"' : ''}` +
            '>' +
            `${escape(label)}` +
            '</a></li>',
        )
        .join('')}` +
      '</ol><a href="' +
      `${url('learn/index.md')}` +
      '">Choose another path</a></nav>'
    : '';
  return (
    '<aside class="sidebar" id="docs-navigation" ' +
    'aria-label="Documentation navigation">' +
    `${journey}` +
    '<nav class="documentation-tree" aria-label="All ' +
    'documentation"><div class="sidebar-label">All ' +
    'documentation</div><ul>' +
    `${tree.map(branch).join('')}` +
    '</ul></nav><div class="sidebar-bottom"><a href="' +
    `${repository}` +
    '">Source on GitHub</a><span>C++20 / Linux + ' +
    'Windows</span></div></aside>'
  );
}
