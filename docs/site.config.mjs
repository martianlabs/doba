export const site = {
  name: 'doba',
  repository: 'https://github.com/martianlabs/doba',
  description: 'Build servers around your protocol. Compose first-class protocol engines and transports, or bring your own. A header-only C++20 framework for Linux and Windows.',
  navigation: [
    ['Overview', 'overview/index.md'],
    ['Learn', 'learn/index.md'],
    ['Protocols', 'protocols/index.md'],
    ['Transports', 'transports/index.md'],
    ['Extend', 'extend/index.md'],
    ['Examples', 'examples/index.md'],
    ['Reference', 'reference/index.md'],
    ['Performance & quality', 'performance/index.md'],
  ],
  journeys: {
    Learn: ['learn/index.md', 'learn/core-model.md', 'learn/getting-started.md', 'learn/limits-and-operation.md'],
    Protocols: ['protocols/index.md', 'protocols/http-1-1.md', 'protocols/middleware.md', 'protocols/customization.md'],
    Transports: ['transports/index.md', 'transports/tcp-and-tls.md'],
    Extend: ['extend/index.md', 'extend/protocols.md', 'extend/transports.md', 'extend/verification.md'],
    'Performance & quality': ['performance/index.md', 'performance/benchmarks.md', 'performance/coverage.md'],
  },
};
