import test from 'node:test'
import assert from 'node:assert/strict'
import fs from 'node:fs'
import { aboutOf, fromDescription, _about } from '../src/about.js'

const manifest = JSON.parse(fs.readFileSync(new URL('../../../../versions.json', import.meta.url), 'utf8'))

test('every plugin in the manifest has its three answers, in three languages', () => {
  for (const p of manifest.plugins) {
    for (const lang of ['en', 'pt', 'es']) {
      const a = (p.about && (p.about[lang] || p.about)) || Object.entries(_about).find(([id]) => id.toLowerCase() === p.id.toLowerCase())?.[1]?.[lang]
      assert.ok(a, `${p.id} has no ${lang} answers: add them to src/about.js or as "about" in versions.json`)
      assert.ok(a.what && a.what.length <= 190, `${p.id} ${lang} what: ${a.what?.length} characters`)
      for (const k of ['when', 'special']) {
        assert.equal(a[k].length, 3, `${p.id} ${lang} ${k}: three lines`)
        for (const x of a[k]) { assert.ok(x.length <= 100, `${p.id} ${lang} ${k}: "${x}" is long`); assert.ok(!/[.!]$/.test(x), `${p.id} ${lang}: "${x}" ends with a mark`) }
      }
      assert.ok(!/[\u2014\u2013!]/.test(JSON.stringify(a)), `${p.id} ${lang}: a dash or an exclamation mark`)
    }
  }
})

test('the manifest wins, in the language of the person, and falls back to English', () => {
  const p = { id: 'RoneStutter', about: { what: 'New words.', when: ['a'], special: ['b'], pt: { what: 'Palavras novas.', when: ['c'], special: [] } } }
  assert.equal(aboutOf(p, 'en').what, 'New words.')
  assert.equal(aboutOf(p, 'pt').what, 'Palavras novas.')
  assert.equal(aboutOf(p, 'es').what, 'New words.')
  assert.equal(aboutOf({ id: 'ronestutter' }, 'xx').what, _about.RoneStutter.en.what)
  assert.equal(aboutOf({ id: 'RoneStutter', about: 'broken' }, 'en').what, _about.RoneStutter.en.what)
})

test('a plugin with no answers gets its description in the same sections, never an empty page or a crash', () => {
  const a = aboutOf({ id: 'RoneVocoder', description: 'A vocoder with chords. It snaps to the scale. GLIDE is 0.5 s at most.' })
  assert.deepEqual(a, { what: 'A vocoder with chords.', when: [], special: ['It snaps to the scale', 'GLIDE is 0.5 s at most'] })
  assert.deepEqual(fromDescription(undefined), { what: '', when: [], special: [] })
  assert.equal(aboutOf({ id: 'x' }).what, '')
})
