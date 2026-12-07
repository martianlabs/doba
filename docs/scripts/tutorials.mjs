import fs from 'node:fs/promises';
import path from 'node:path';
import {root, slash} from './lib.mjs';

const options = {
  'common/filesystem': {
    args: 'docs/content/examples/common/filesystem index.md',
  },
  'http/v11/file_download': {
    args: 'docs/content/examples/http/v11/file_download index.md',
  },
  'http/v11/static_file_server': {
    args: 'examples/http/v11/static_file_server/public',
  },
  'http/v11/middleware': {args: '8080', stop: 'Enter'},
  'http/v11/async_routes': {args: '8080', stop: 'Enter'},
};
export async function tutorialSetup(source) {
  const key =
    {
      'learn/getting-started.md': 'http/v11/hello_world',
      'extend/protocols.md': 'protocol/custom_protocol',
      'extend/transports.md': 'transport/custom_transport',
    }[source] || source.match(/^examples\/(.+)\/index\.md$/)?.[1];
  if (!key) return null;
  const directory = path.join(root, 'examples', key);
  let cmake;
  try {
    cmake = await fs.readFile(path.join(directory, 'CMakeLists.txt'), 'utf8');
  } catch (error) {
    if (error.code === 'ENOENT') return null;
    throw error;
  }
  const target = cmake.match(/add_executable\(\s*([a-zA-Z0-9_]+)/)?.[1];
  if (!target)
    throw new Error('Cannot identify the tutorial target: ' + source);
  const tls = ['protocol/tls_echo', 'http/v11/https_hello_world'].includes(key);
  const network =
    !key.startsWith('common/') &&
    !['transport/custom_transport', 'http/v11/processing_turns'].includes(key);
  const config = options[key] || {};
  const args = tls
    ? 'out/tutorial-certs/localhost.pem out/tutorial-certs/localhost-key.pem'
    : config.args || '';
  const relative = 'examples/' + key;
  const linux =
    './out/build/tutorials/' +
    relative +
    '/' +
    target +
    (args ? ' ' + args : '');
  const windows =
    '.\\out\\build\\tutorials\\' +
    relative.replaceAll('/', '\\') +
    '\\Release\\' +
    target +
    '.exe' +
    (args ? ' ' + args : '');
  const repoSource = path.relative(
    path.dirname(path.join(root, 'docs/content', source)),
    path.join(directory, 'main.cpp'),
  );
  const output =
    '## Build it\n\nYou need a **C++20 compiler** and ' +
    '**CMake 3.20 or newer**. Run these from the **doba ' +
    'checkout root**, the folder with the main ' +
    '**CMakeLists.txt**. On Windows, use a Visual ' +
    'Studio developer terminal. If you have not cloned ' +
    'doba yet, follow the [checkout step](' +
    `${slash(
      path.relative(
        path.dirname(path.join(root, 'docs/content', source)),
        path.join(root, 'docs/content/learn/getting-started.md'),
      ),
    )}` +
    '#get-the-code).\n' +
    `${
      tls
        ? 'You also need OpenSSL 3.0 or newer, including its ' +
          'command-line tool.\n'
        : ''
    }` +
    '\n```sh\ncmake -S . -B out/build/tutorials ' +
    '-DDOBA_BUILD_EXAMPLES=ON -DDOBA_BUILD_TESTS=OFF ' +
    '-DCMAKE_BUILD_TYPE=Release' +
    `${tls ? ' -DDOBA_ENABLE_TLS=ON' : ''}` +
    '\ncmake --build out/build/tutorials --config ' +
    'Release --target ' +
    `${target}` +
    '\n```\n\n' +
    `${
      tls
        ? 'For this local exercise, make a short-lived ' +
          'certificate for **localhost**:\n\n```sh\ncmake -E ' +
          'make_directory out/tutorial-certs\nopenssl req ' +
          '-x509 -newkey rsa:2048 -nodes -days 1 -keyout ' +
          'out/tutorial-certs/localhost-key.pem -out ' +
          'out/tutorial-certs/localhost.pem -subj ' +
          '"/CN=localhost" -addext ' +
          '"subjectAltName=DNS:localhost"\n```\n\nThis ' +
          'certificate is for the tutorial. Use your normal ' +
          'certificate setup when deploying.\n\n'
        : ''
    }` +
    '## Run it\n\n### Linux\n\n```sh\n' +
    `${linux}` +
    '\n```\n\n### Windows with Visual ' +
    'Studio\n\n```powershell\n' +
    `${windows}` +
    '\n```\n\n' +
    `${
      network
        ? 'Leave the server running and open a **second ' +
          'terminal** for the requests below. Stop the ' +
          "previous tutorial's server first so the port is " +
          "free. When you're done, " +
          `${
            config.stop === 'Enter'
              ? 'press **Enter** in the server terminal'
              : 'stop it with **Ctrl+C**'
          }` +
          '. On Windows, use **curl.exe** if your shell ' +
          'treats **curl** as a PowerShell command.'
        : 'This program runs on its own and exits. You do not ' +
          'need a client or a second terminal.'
    }` +
    '\n\nYou can follow along in the [complete source](' +
    `${slash(repoSource)}` +
    ').\n';
  return {target, key, network, tls, markdown: output};
}
