// The $20 gift toward a first plugin (src/gift.js; the server: worker/_lib/gift20.js on the site).
import test from 'node:test'
import assert from 'node:assert/strict'
import fs from 'node:fs'
import { makeT } from '../src/i18n.js'
import { giftLeft, giftLive, giftPopupKey, mockGift } from '../src/gift.js'
import { priceOf } from '../src/catalog.js'
import { buildSlides } from '../src/heroSlides.js'

const NOW = Date.parse('2027-01-06T18:00:00Z')
const at = (h) => new Date(NOW + h * 3600000).toISOString()

test('the clock reads hours, not days, and stops at zero', () => {
  assert.equal(giftLeft(at(72), NOW), '72:00:00')
  assert.equal(giftLeft(at(1.5), NOW), '01:30:00')
  assert.equal(giftLeft(at(-1), NOW), '00:00:00')
  assert.equal(giftLeft(null, NOW), '00:00:00')
})

test('a gift nobody has seen yet is not live; one that is over is not either', () => {
  assert.equal(giftLive(undefined, NOW), null)
  assert.equal(giftLive({ endsAt: null }, NOW), null)
  assert.equal(giftLive({ endsAt: at(-0.1) }, NOW), null)
  assert.ok(giftLive({ endsAt: at(1) }, NOW))
})

test('the popup: once at first, once more in the last 24 hours', () => {
  const g = { endsAt: at(72) }
  const first = giftPopupKey(g, NOW), last = giftPopupKey(g, NOW + 49 * 3600000)
  assert.notEqual(first, last)
  assert.equal(giftPopupKey(g, NOW + 47 * 3600000), first)
  assert.equal(giftPopupKey(g, NOW + 71 * 3600000), last)
})

test('the price with the gift: the gift is named, and the regular price stays beside it', () => {
  assert.deepEqual(priceOf({ price: 29, giftPrice: 9 }), { live: 9, regular: 29, onSale: true, kind: 'gift' })
  assert.equal(priceOf({ price: 29 }).kind, undefined)
})

test('the banner leads with the gift and offers no trial and no deals list beside it', () => {
  const plugins = ['A', 'B', 'C', 'D'].map(id => ({ id, name: id, kind: 'plugin', status: 'not_installed', unitUrl: '/u', price: 39, giftPrice: 19 }))
  const ctx = { t: makeT('en'), plugins, app: null, access: { licensed: false, signedIn: true }, account: { signedIn: true }, license: { licensed: false },
    tips: [], banners: [], hidden: {}, ups: [], hasTrial: true, optinAsk: () => {}, optinOn: false, now: NOW }
  const withGift = buildSlides({ ...ctx, gift: mockGift('', NOW) }).map(s => s.key)
  assert.equal(withGift[0], 'gift')
  assert.ok(!withGift.includes('optin') && !withGift.some(k => /trial|all/i.test(k)), withGift.join())
  assert.ok(!buildSlides(ctx).some(s => s.key === 'gift'))
})

test('the test view never ships: the built bundle does not carry it', () => {
  const js = fs.readFileSync(new URL('../dist/bundle.js', import.meta.url), 'utf8')
  assert.ok(!js.includes('GIFT_TEST'))
  assert.ok(!/owned:\[\],passSource:""\}\)/.test(js), 'dist was built with VITE_GIFT_TEST=1')
})
