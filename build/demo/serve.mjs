







import http from 'node:http';
import fs from 'node:fs';
import path from 'node:path';

const ROOT = path.resolve (path.dirname (new URL (import.meta.url).pathname), '..');
const PORT = process.env.PORT || 8080;

const TYPES = {
  '.html': 'text/html',         '.mjs': 'text/javascript',
  '.js':   'text/javascript',   '.wasm': 'application/wasm',
  '.tar':  'application/x-tar',  '.json': 'application/json',
};

http.createServer ((req, res) => {
  let rel = decodeURIComponent (req.url.split ('?')[0]);
  if (rel.endsWith ('/')) rel += 'index.html';
  const file = path.join (ROOT, path.normalize (rel));

  
  if (! file.startsWith (ROOT)) { res.writeHead (403); return res.end (); }
  res.setHeader ('Cross-Origin-Opener-Policy', 'same-origin');
  res.setHeader ('Cross-Origin-Embedder-Policy', 'require-corp');

  fs.readFile (file, (err, data) => {
    if (err) { res.writeHead (404); return res.end ('not found: ' + rel); }
    res.setHeader ('Content-Type', TYPES[path.extname (file)] || 'application/octet-stream');
    res.writeHead (200);
    res.end (data);
  });
}).listen (PORT, () => {
  console.log (`octave-wasm demo: http://localhost:${PORT}/demo/`);
});
