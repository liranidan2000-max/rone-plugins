// node --test (npm test): what the Mac's system WebKit cannot run must not reach the page.
// vite lowers syntax to safari13, but a RegExp is built at run time: a lookbehind (?<= / (?<!
// throws "invalid group specifier name" before Safari 16.4 (every Catalina, older Big Sur and
// Monterey). One in catalog.js put such a Mac on "Something went wrong" as soon as an update
// was waiting (Zanon, 14.12.2026).
import test from 'node:test'
import assert from 'node:assert/strict'
import fs from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'

const ui = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..')
const LOOKBEHIND = /\(\?<[=!]/

function files (dir) {
  return fs.readdirSync(dir, { withFileTypes: true }).flatMap(e =>
    e.isDirectory() ? files(path.join(dir, e.name)) : /\.(jsx?|mjs)$/.test(e.name) ? [path.join(dir, e.name)] : [])
}

test('no regex lookbehind in src/ (Safari before 16.4 throws on it)', () => {
  const hits = files(path.join(ui, 'src')).flatMap(f => fs.readFileSync(f, 'utf8').split('\n')
    .map((line, i) => LOOKBEHIND.test(line) ? `${path.relative(ui, f)}:${i + 1}` : null).filter(Boolean))
  assert.deepEqual(hits, [])
})

test('no regex lookbehind in dist/bundle.js (a library could bring one)', () => {
  const bundle = fs.readFileSync(path.join(ui, 'dist', 'bundle.js'), 'utf8')
  const at = bundle.search(LOOKBEHIND)
  assert.equal(at, -1, at < 0 ? '' : 'lookbehind in the bundle: ' + bundle.slice(Math.max(0, at - 120), at + 60))
})
