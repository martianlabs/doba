import http from 'node:http';
import fs from 'node:fs/promises';
import {watch} from 'node:fs';
import path from 'node:path';
import {build} from './build.mjs';
import {docs, root} from './lib.mjs';
// Keep preview rebuilds separate from release builds and verification runs.
const output = path.join(root, 'out', 'docs-preview');
await build({destination: output});
let building = false,
  queued = false,
  timer;
async function rebuild() {
  if (building) {
    queued = true;
    return;
  }
  building = true;
  try {
    await build({destination: output});
  } catch (error) {
    console.error(error.message);
  } finally {
    building = false;
    if (queued) {
      queued = false;
      await rebuild();
    }
  }
}
for (const directory of [
  path.join(docs, 'content'),
  path.join(docs, 'theme'),
  path.join(root, 'examples'),
])
  watch(directory, {recursive: true}, () => {
    clearTimeout(timer);
    timer = setTimeout(rebuild, 150);
  });
const types = {
  '.html': 'text/html; charset=utf-8',
  '.css': 'text/css; charset=utf-8',
  '.js': 'text/javascript; charset=utf-8',
  '.json': 'application/json; charset=utf-8',
  '.svg': 'image/svg+xml',
  '.png': 'image/png',
  '.jpeg': 'image/jpeg',
  '.jpg': 'image/jpeg',
  '.woff2': 'font/woff2',
};
const port = Number(process.env.DOBA_DOCS_PORT || 4173);
const server = http.createServer(async (req, res) => {
  try {
    const url = new URL(req.url, 'http://127.0.0.1');
    let file = path.resolve(output, '.' + decodeURIComponent(url.pathname));
    if (file !== output && !file.startsWith(output + path.sep)) {
      res.writeHead(403);
      res.end('Forbidden');
      return;
    }
    let stat;
    try {
      stat = await fs.stat(file);
    } catch {}
    if (stat?.isDirectory()) {
      if (!url.pathname.endsWith('/')) {
        res.writeHead(301, {Location: url.pathname + '/' + url.search});
        res.end();
        return;
      }
      file = path.join(file, 'index.html');
    }
    let buffer,
      status = 200;
    try {
      buffer = await fs.readFile(file);
    } catch {
      file = path.join(output, '404.html');
      buffer = await fs.readFile(file);
      status = 404;
    }
    res.writeHead(status, {
      'Content-Type': types[path.extname(file)] || 'application/octet-stream',
      'Cache-Control': 'no-store',
      'X-Content-Type-Options': 'nosniff',
    });
    res.end(req.method === 'HEAD' ? undefined : buffer);
  } catch {
    res.writeHead(400);
    res.end('Bad request');
  }
});
server.listen(port, '127.0.0.1', () =>
  console.log(`Orbit docs: http://127.0.0.1:${port}/`),
);
server.on('error', (error) => {
  console.error(error.message);
  process.exit(1);
});
