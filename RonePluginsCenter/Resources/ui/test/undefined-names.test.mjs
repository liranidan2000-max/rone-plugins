// node --test (npm test): no file of the page uses a name nobody defined or imported.
// Why (support issue 306, Center 2.1.72-2.1.74): UpdatesView.jsx called closeLabel() without importing it. The build
// does not complain, and the line only runs while an update waits for an open DAW - so the whole page fell on customers.
import test from 'node:test'
import assert from 'node:assert/strict'
import fs from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { parse } from '@babel/parser'
import traverseModule from '@babel/traverse'

const traverse = traverseModule.default || traverseModule
const ui = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..')

// What the browser itself gives the page. A name that is missing here is either a bug or a new browser API: add it only then.
const BROWSER = new Set(['window', 'document', 'navigator', 'location', 'history', 'localStorage', 'sessionStorage', 'console', 'fetch',
  'setTimeout', 'clearTimeout', 'setInterval', 'clearInterval', 'requestAnimationFrame', 'cancelAnimationFrame', 'getComputedStyle',
  'matchMedia', 'performance', 'Image', 'Audio', 'URL', 'URLSearchParams', 'Blob', 'FileReader', 'Event', 'CustomEvent', 'Element', 'HTMLElement', 'Node',
  'ResizeObserver', 'IntersectionObserver', 'MutationObserver', 'AbortController', 'TextEncoder', 'TextDecoder', 'crypto', 'atob', 'btoa', 'CSS', 'AudioContext', 'undefined',
  'addEventListener', 'innerWidth', 'innerHeight', 'createImageBitmap'])

function jsFiles (dir) {
  return fs.readdirSync(dir, { withFileTypes: true }).flatMap(e => e.isDirectory() ? jsFiles(path.join(dir, e.name))
    : /\.jsx?$/.test(e.name) ? [path.join(dir, e.name)] : [])
}

function unknownNames (code) {
  const found = []
  traverse(parse(code, { sourceType: 'module', plugins: ['jsx'] }), {
    Program (p) {
      for (const [name, node] of Object.entries(p.scope.globals))
        if (!BROWSER.has(name) && !(name in globalThis && /^[A-Z]|^(parse|isNaN|isFinite|encode|decode|globalThis)/.test(name))) found.push(`${name} (line ${node.loc.start.line})`)
    },
  })
  return found
}

test('the check itself sees a missing import, in plain code and as a component', () => {
  assert.deepEqual(unknownNames('export default ({ t }) => <b>{closeLabel(t)}</b>'), ['closeLabel (line 1)'])
  assert.deepEqual(unknownNames('export default () => <Plate />'), ['Plate (line 1)'])
  assert.deepEqual(unknownNames("import { closeLabel } from './catalog'\nexport default ({ t }) => <b>{closeLabel(t)}</b>"), [])
})

test('every name in src/ is defined, imported or the browser\'s own', () => {
  const files = jsFiles(path.join(ui, 'src'))
  assert.ok(files.length > 30)
  const bad = files.flatMap(f => unknownNames(fs.readFileSync(f, 'utf8')).map(n => path.relative(ui, f).split(path.sep).join('/') + ': ' + n))
  assert.deepEqual(bad, [])
})
