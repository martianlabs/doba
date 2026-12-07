export const site = {
  name: 'doba',
  repository: 'https://github.com/martianlabs/doba',
  description:
    'Build servers around your protocol. Compose ' +
    'first-class protocol engines and transports, or ' +
    'bring your own. A header-only C++20 framework for ' +
    'Linux and Windows.',
  navigation: [
    ['Overview', 'overview/index.md'],
    ['Start here', 'learn/index.md'],
    ['Protocols', 'protocols/index.md'],
    ['Transports', 'transports/index.md'],
    ['Extend', 'extend/index.md'],
    ['Tutorials', 'examples/index.md'],
    ['API reference', 'reference/index.md'],
    ['Performance & quality', 'performance/index.md'],
  ],
  journeys: {
    'Start here': [
      'learn/index.md',
      'learn/getting-started.md',
      'learn/core-model.md',
      'learn/limits-and-operation.md',
    ],
    Protocols: [
      'protocols/index.md',
      'protocols/http-1-1.md',
      'protocols/middleware.md',
      'protocols/customization.md',
    ],
    Transports: ['transports/index.md', 'transports/tcp-and-tls.md'],
    Extend: [
      'extend/index.md',
      'extend/protocols.md',
      'extend/transports.md',
      'extend/verification.md',
    ],
    'Performance & quality': [
      'performance/index.md',
      'performance/benchmarks.md',
      'performance/coverage.md',
    ],
  },
  learningPaths: [
    {
      id: 'http',
      label: 'Build an HTTP server',
      description:
        'Start with a working server. Add routes, read a ' +
        'request, and send something back.',
      steps: [
        ['learn/getting-started.md', 'Get your first reply'],
        ['examples/http/v11/static_routes/index.md', 'Give each request a job'],
        [
          'examples/http/v11/query_parameters/index.md',
          'Read what the client asks for',
        ],
        ['examples/http/v11/request_body_text/index.md', 'Receive a message'],
        [
          'examples/http/v11/response_body_values/index.md',
          'Choose your response',
        ],
        [
          'examples/http/v11/middleware/index.md',
          'Wrap a handler with middleware',
        ],
        ['examples/http/v11/https_hello_world/index.md', 'Add TLS'],
      ],
    },
    {
      id: 'protocol',
      label: 'Build your own protocol',
      description:
        'Make a line-based echo server over TCP. Then give ' +
        'that same conversation TLS.',
      steps: [
        ['extend/protocols.md', 'Teach the server a new conversation'],
        [
          'examples/protocol/tls_echo/index.md',
          'Encrypt your protocol with TLS',
        ],
      ],
    },
    {
      id: 'transport',
      label: 'Build your own transport',
      description:
        'Run an engine in memory, then learn how to give it processing turns.',
      steps: [
        ['extend/transports.md', 'Run an engine without a socket'],
        [
          'examples/http/v11/processing_turns/index.md',
          'Keep deferred work moving',
        ],
      ],
    },
  ],
};
