// The $20 gift toward a first plugin (Liran 27.12.2026; the server side is worker/_lib/gift20.js on the site).
// `upsell.gift` from /api/v1/upsell?gift=..: { amount, hours, endsAt, prices: { id: { price, regular } }, picks, lines }.
// endsAt null = there is a gift, and nobody has seen it yet: the clock starts when the popup comes up ("seen").

/** What is left as HH:MM:SS (72 hours read as 72, never as 3 days); 00:00:00 once it is over. */
export function giftLeft (endsAt, now = Date.now()) {
  const s = Math.max(0, Math.floor((Date.parse(endsAt) - now) / 1000)) || 0
  const pad = (n) => String(n).padStart(2, '0')
  return pad(Math.floor(s / 3600)) + ':' + pad(Math.floor(s % 3600 / 60)) + ':' + pad(s % 60)
}

/** The gift while its clock runs, else null. */
export const giftLive = (gift, now = Date.now()) => (gift?.endsAt && Date.parse(gift.endsAt) > now ? gift : null)

/** The popup comes up twice: the first time, and once more in the last 24 hours. The key it is remembered by. */
export const giftPopupKey = (gift, now = Date.now()) =>
  'rone_center_gift_seen:' + gift.endsAt + (Date.parse(gift.endsAt) - now < 24 * 3600000 ? ':last' : '')

/** ?gift in the dev preview: a fresh gift. ?gift=last: its last hours. */
export function mockGift (mode, now = Date.now()) {
  const prices = {
    RoneStucker: [9, 29], RoneDelay: [9, 29], RoneReverb: [9, 29], RoneFilter: [9, 29], RonePanorama: [9, 29], RoneRise: [15, 39], RoneGrain: [15, 39],
    RoneThrow: [19, 39], RoneIron: [19, 39], RoneFlanger: [19, 39], RoneStutter: [29, 49], ReverseReverb: [29, 49], RoneAfterspace: [39, 59], RONEAnalyzer: [60, 80],
  }
  return {
    amount: 20, hours: 72, endsAt: new Date(now + (mode === 'last' ? 5.2 : 71.97) * 3600000).toISOString(),
    prices: Object.fromEntries(Object.entries(prices).map(([id, [price, regular]]) => [id, { price, regular }])),
    picks: ['RoneStucker', 'RoneIron', 'RoneStutter'],
    lines: { RoneStucker: 'Rolls the loop up tighter, then lets go on the beat', RoneIron: 'Turns a vocal into a metallic chop instrument', RoneStutter: 'Fills, edits and glitch builds, locked to tempo' },
  }
}
