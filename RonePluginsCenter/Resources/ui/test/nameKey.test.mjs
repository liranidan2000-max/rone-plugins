// A product whose name is not public yet: the page, the C++ side and the icon file must hold the same key
// (src/nameKey.js, Source/UnnamedProduct.h). The day its name is public all of them go, and this test with them.
import test from 'node:test'
import assert from 'node:assert/strict'
import fs from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { nameKey } from '../src/nameKey.js'

const here = path.dirname(fileURLToPath(import.meta.url)), res = path.join(here, '..', '..')
const read = (...p) => fs.readFileSync(path.join(here, ...p), 'utf8')

test('one key on the page, in the C++ and on the icon file', () => {
  const key = 'x' + read('..', '..', '..', 'Source', 'UnnamedProduct.h').match(/hash = 0x([0-9a-f]{8})u/)[1]
  assert.match(read('..', 'src', 'glyphs.jsx'), new RegExp(`^ {2}${key}: <>`, 'm'))
  assert.ok(fs.existsSync(path.join(res, `${key}_icon.png`)))
})

test('the key does not care for capitals, and no other product falls on it', () => {
  assert.equal(nameKey('RoneThrow'), nameKey('RONETHROW'))
  assert.equal(nameKey('a'), 'xe40c292c')               // FNV-1a's own published value
  const icons = fs.readdirSync(res).filter(f => /_icon\.png$/.test(f)).map(f => f.slice(0, -9))
  assert.equal(new Set(icons.map(nameKey)).size, icons.length)
})
