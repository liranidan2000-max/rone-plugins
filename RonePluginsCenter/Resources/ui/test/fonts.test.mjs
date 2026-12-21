import test from 'node:test'
import assert from 'node:assert/strict'
import fs from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'

// Liran 21.12.2026: the monospace of the small labels ("NEW DROP", "HIDE FOR 14 DAYS", "FL STUDIO 2026") read as AI
// slop. The page has two faces: Archivo SE (names, keys) and Manrope (every other word), and small words are plain letters.
const src = fileURLToPath(new URL('../src/', import.meta.url))
const files = (d) => fs.readdirSync(d, { withFileTypes: true }).flatMap(f => f.isDirectory() ? files(path.join(d, f.name)) : /\.(jsx?|css)$/.test(f.name) ? [path.join(d, f.name)] : [])

test('no monospace in the page, except the technical report in Support', () => {
  for (const f of files(src)) {
    const s = fs.readFileSync(f, 'utf8')
    assert.ok(!/plex|jetbrains|space mono|courier/i.test(s), `${path.basename(f)} names a monospace face`)
    const n = (s.match(/font-mono|\bmonospace\b/g) || []).filter(x => !/^monospace$/.test(x) || !/no monospace|the monospace/.test(s)).length
    assert.equal(n, path.basename(f) === 'SupportView.jsx' ? 1 : 0, `${path.basename(f)} uses a monospace`)
  }
})

test('the small words are not spaced capitals', () => {
  const css = fs.readFileSync(path.join(src, 'index.css'), 'utf8')
  for (const c of ['.engr', '.lbl', '.plate', '.readout', '.tag', '.fp-engr', '.fp-plate', '.fp-readout', '.strip > span > i']) {
    const m = new RegExp('(^|\\n)' + c.replace(/[.>]/g, '\\$&') + ' \\{[^}]*\\}').exec(css)
    assert.ok(m, c + ' is gone from index.css')
    assert.ok(!/uppercase|letter-spacing/.test(m[0]), c + ' is spaced capitals again')
  }
})
