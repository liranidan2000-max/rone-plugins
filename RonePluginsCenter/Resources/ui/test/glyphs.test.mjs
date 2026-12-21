// Every plugin in the Center has its own mark (src/glyphs.jsx) and its unit from the front
// (Resources/units, made by RonePluginsCenter/tools/center-units.py). A new plugin that joins without them would
// still work - its icon file, no mark behind the unit - but it would look like a stranger between the others.
import test from 'node:test'
import assert from 'node:assert/strict'
import fs from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'

const here = path.dirname(fileURLToPath(import.meta.url))
const res = path.join(here, '..', '..')
const APPS = new Set(['RoneVstManager'])   // its own white icon and its own window (Liran 21.12.2026)
const src = fs.readFileSync(path.join(here, '..', 'src', 'glyphs.jsx'), 'utf8')
const drawn = new Set([...src.slice(src.indexOf('GLYPHS')).matchAll(/^ {2}([A-Za-z0-9_]+)\s*:/gm)].map(m => m[1]))
const units = fs.readdirSync(path.join(res, 'units')).filter(f => f.endsWith('.webp')).map(f => f.slice(5, -5))

test('every unit in the Center has a mark', () => {
  assert.ok(units.length >= 20)
  assert.deepEqual(units.filter(id => !APPS.has(id) && !drawn.has(id)), [])
})

test('RONE VST MANAGER keeps its own icon: no mark, no plate', () => {
  for (const id of APPS) {
    assert.ok(!drawn.has(id), `${id} must not have a mark`)
    assert.ok(fs.existsSync(path.join(res, `${id}_icon.png`)))
  }
})

// The canvas size out of a WebP header (VP8X: 24 bits each, minus one).
function size (file) {
  const b = fs.readFileSync(file)
  assert.equal(b.toString('latin1', 12, 16), 'VP8X', `${path.basename(file)}: a unit is a transparent WebP`)
  return [1 + b.readUIntLE(24, 3), 1 + b.readUIntLE(27, 3)]
}

test('every unit comes from the front view (center-units.py: 900 px on the long side)', () => {
  for (const id of units.filter(id => !APPS.has(id))) {
    assert.equal(Math.max(...size(path.join(res, 'units', `unit_${id}.webp`))), 900, `unit_${id}.webp: run python RonePluginsCenter/tools/center-units.py`)
  }
})
