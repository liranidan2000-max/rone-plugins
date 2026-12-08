// node --test (npm test) - products sold apart, collections and sample libraries (8.12.2026).
// The rule: a product sold apart is bought on its own. ALL ACCESS (comp, trial or paid), "free" and the
// gift path never open it - only the owned list, as MainComponent::mayUse and the plug-in itself decide. It is
// never one of "all N plugins", never in My Rack or the Center's own banner slides, and its card sits under its
// collection's label. Entries without the new fields behave exactly as before.
import test, { beforeEach } from 'node:test'
import assert from 'node:assert/strict'
import { makeT } from '../src/i18n.js'
import {
  isUnlocked, updatable, countedPlugins, mainCatalog, collectionsOf, collectionOf, libraryNeed, fullName, brandOf, sortPlugins,
} from '../src/catalog.js'
import { buildSlides } from '../src/heroSlides.js'
import { pickAnnouncement } from '../src/announcements.js'
import { installErrorText, translateStatus } from '../src/messages.js'

const t = makeT('en')
const store = new Map()
globalThis.localStorage = {
  getItem: (k) => (store.has(k) ? store.get(k) : null),
  setItem: (k, v) => { store.set(k, String(v)) },
  removeItem: (k) => { store.delete(k) },
}
beforeEach(() => store.clear())

const PASS = { licensed: true, signedIn: true }
const SIGNED = { licensed: false, signedIn: true }
const apart = (extra = {}) => ({ id: 'EditionInstrument', name: 'EDITION Instrument', soldApart: true, collection: 'SPECIAL EDITION',
                                 library: true, price: 69, status: 'not_installed', unitUrl: '/units/EditionInstrument.webp', ...extra })
const P = (id, extra = {}) => ({ id, name: 'RONE ' + id.replace(/^Rone/, ''), status: 'not_installed', unitUrl: `/units/${id}.webp`, price: 29, ...extra })

test('sold apart opens on the owned list only - never a pass, "free" or a gift claim', () => {
  assert.equal(isUnlocked(apart(), PASS), false, 'ALL ACCESS does not open it')
  assert.equal(isUnlocked(apart({ free: true }), SIGNED), false, 'a stray free flag does not open it')
  assert.equal(isUnlocked(apart({ gift: 3 }), PASS), false)
  assert.equal(isUnlocked(apart({ owned: true }), SIGNED), true, 'bought: open')
  assert.equal(isUnlocked(apart({ owned: true }), { licensed: false, signedIn: false }), true)
  // entries without the field: exactly as before
  assert.equal(isUnlocked(P('RoneThrow'), PASS), true)
  assert.equal(isUnlocked(P('RoneThrow', { owned: true }), SIGNED), true)
  assert.equal(isUnlocked(P('RoneClipper', { free: true }), SIGNED), true)
  assert.equal(isUnlocked(P('RoneHook', { gift: 3 }), PASS), false)
})

test('a pass holder is never offered its update, an owner is', () => {
  const list = [apart({ status: 'update_available' }), P('RoneThrow', { status: 'update_available' })]
  assert.deepEqual(updatable(list, PASS).map(p => p.id), ['RoneThrow'])
  list[0].owned = true
  assert.deepEqual(updatable(list, SIGNED).map(p => p.id), ['EditionInstrument'])
})

test('never one of "all N plugins"; its collection is its own section, in manifest order', () => {
  const list = [P('RoneThrow'), apart(), P('RoneIron'), apart({ id: 'EditionTwo', name: 'EDITION Two' }),
                { id: 'Other', name: 'X', collection: 'LAB', status: 'not_installed' }, { id: 'RoneVstManager', kind: 'app' }]
  assert.deepEqual(countedPlugins(list).map(p => p.id), ['RoneThrow', 'RoneIron', 'Other'])
  assert.deepEqual(mainCatalog(list).map(p => p.id), ['RoneThrow', 'RoneIron', 'RoneVstManager'])
  assert.deepEqual(collectionsOf(list).map(c => [c.label, c.plugins.map(p => p.id)]),
                   [['SPECIAL EDITION', ['EditionInstrument', 'EditionTwo']], ['LAB', ['Other']]])
  assert.equal(collectionOf({ collection: '  ' }), '')
  assert.deepEqual(collectionsOf([P('RoneThrow')]), [], 'no collection: no section')
  // sorting inside a section works like the grid
  const sorted = sortPlugins([apart(), apart({ id: 'Mine', owned: true, status: 'up_to_date' })], SIGNED)
  assert.equal(sorted[0].id, 'Mine')
})

test('the sample library: what the card says, only for an installed product', () => {
  assert.equal(libraryNeed(apart()), null, 'not installed: nothing to say')
  assert.deepEqual(libraryNeed(apart({ status: 'up_to_date', libraryState: 'missing' })), { missing: true })
  assert.deepEqual(libraryNeed(apart({ status: 'up_to_date', libraryState: 'downloading', libraryProgress: 0.25 })),
                   { busy: true, state: 'downloading', progress: 0.25 })
  assert.deepEqual(libraryNeed(apart({ status: 'update_available', libraryState: 'checking' })), { busy: true, state: 'checking', progress: 0 })
  assert.deepEqual(libraryNeed(apart({ status: 'up_to_date', libraryState: 'error', libraryError: 'disk' })), { error: 'disk' })
  assert.equal(libraryNeed(apart({ status: 'up_to_date', libraryState: 'ok' })), null)
  assert.equal(libraryNeed(P('RoneThrow', { status: 'up_to_date', libraryState: 'missing' })), null, 'no library field: nothing')
})

test('names: "RONE " + short name as always; a name of its own line is said as it is', () => {
  assert.equal(fullName(P('RoneThrow')), 'RONE Throw')
  assert.equal(fullName({ id: 'RoneX' }), 'RONE RoneX', 'no name: as before')
  assert.equal(fullName(apart()), 'EDITION Instrument')
  assert.equal(fullName(apart({ name: 'RONE Edition' })), 'RONE Edition')
  assert.equal(brandOf(P('RoneThrow')), 'RONE')
  assert.equal(brandOf(apart()), 'SPECIAL EDITION')
})

test('the banner: never in the trial rack, "your rack" or the newest drop - a console banner may still name it', () => {
  const now = Date.parse('2026-12-08T12:00:00Z')
  const plugins = [P('RoneThrow'), P('RoneIron'), P('RoneRise'), P('RoneStucker', { owned: true }), P('RoneStutter'), P('RoneFlanger'),
                   apart({ released: '2026-12-07' })]
  const ctx = { t, plugins, app: null, access: SIGNED, account: { signedIn: true }, license: { licensed: false }, tips: [],
                banners: [], hidden: {}, ups: [], hasTrial: true, optinOn: false, now }
  const slides = buildSlides(ctx)
  const trial = slides.find(s => s.key === 'trial')
  assert.ok(trial && !trial.rack.some(u => u.id === 'EditionInstrument'), 'not in the ALL ACCESS rack')
  assert.equal(trial.body, t('hero.trialBodyOwner', { n: 5 }), 'the count leaves it out')
  const coll = slides.find(s => s.key === 'coll')
  assert.ok(coll && !coll.units.some(u => u.id === 'EditionInstrument') && coll.units.length === 6)
  assert.ok(!slides.some(s => s.key === 'new'), 'the newest drop is not it')
  const banner = { id: 'launch', kind: 'unit', product: 'EditionInstrument', title: 'x', cta: 'plugin' }
  const withBanner = buildSlides({ ...ctx, banners: [banner] })
  const b = withBanner.find(s => s.key === 'b:launch')
  assert.ok(b, 'a console banner can still show it')
  assert.equal(b.acts[0].act.type, 'buy', 'and its button buys it')
})

test('a popup about it never says "Included in your ALL ACCESS pass"', () => {
  const popup = { id: 'plugin:EditionInstrument:1', kind: 'plugin', title: 'x', price: '$69', cta: { label: 'See it', url: '/x/' } }
  const plugins = [apart()]
  const forPass = pickAnnouncement([popup], { plugins, ownedKeys: new Set(), licensed: true, ignoreMemory: true, t })
  assert.equal(forPass.primary.kind, 'url', 'a pass holder is sent to the page, not to Install')
  assert.equal(forPass.priceLine, '$69')
  const owner = pickAnnouncement([popup], { plugins, ownedKeys: new Set(['editioninstrument']), licensed: true, ignoreMemory: true, t })
  assert.equal(owner.primary.kind, 'install')
  assert.equal(owner.priceLine, t('ann.inAccount'))
})

test('library messages are said in the user\'s language', () => {
  const pt = makeT('pt')
  assert.equal(installErrorText('Not installed', 'EDITION Instrument', t), 'Install EDITION Instrument first - its sound library comes with it.')
  const m = translateStatus({ code: 'library_ready', type: 'success', text: 'x', params: { name: 'EDITION Instrument' } }, pt)
  assert.equal(m.text, 'A biblioteca de sons do EDITION Instrument está pronta.')
  for (const code of ['library_current', 'library_not_available', 'library_offline', 'library_disk', 'library_in_use', 'library_failed']) {
    const x = translateStatus({ code, type: 'error', text: 'fallback', params: { name: 'N' } }, t)
    assert.ok(x.text.includes('N') && x.text !== 'fallback', code)
  }
})
