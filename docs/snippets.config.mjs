// Each included implementation must have a compilation context.
export const snippetExamples = {
  'examples/http/v11/hello_world/main.cpp': {target: 'hello_world'},
  'examples/http/v11/static_routes/main.cpp': {target: 'static_routes'},
  'examples/http/v11/query_parameters/main.cpp': {target: 'query_parameters'},
  'examples/http/v11/request_body_text/main.cpp': {target: 'request_body_text'},
  'examples/http/v11/response_body_values/main.cpp': {
    target: 'response_body_values',
  },
  'examples/http/v11/middleware/main.cpp': {target: 'http_middleware'},
  'examples/protocol/custom_protocol/main.cpp': {target: 'custom_protocol'},
  'examples/transport/custom_transport/main.cpp': {
    target: 'custom_transport',
    output: 'hello from memory',
  },
};
