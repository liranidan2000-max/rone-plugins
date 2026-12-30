import React from 'react'
import { nameKey } from './nameKey.js'

// The mark of every plugin, as line art on one 100 x 100 grid (21.12.2026, the "Hardware" Center).
// Same shapes as the plugin's own icon file, drawn once as SVG: crisp at 30 px on a plate and at
// 300 px behind a unit, and coloured by the plugin's own accent (currentColor). Depth is opacity
// only - no gradients and no ids, so a mark can stand on the page many times.
//
// A NEW plugin: add its mark here. Without one nothing breaks - Plate falls back to the plugin's own
// icon file and the card simply has no mark behind the unit (test/glyphs.test.mjs lists who has one).

const C = 'currentColor'
const L = { fill: 'none', stroke: C, strokeLinecap: 'round', strokeLinejoin: 'round' }

const bar = (x, y, w, h, r = 2, o) => <rect key={`${x}-${y}`} x={x} y={y} width={w} height={h} rx={r} fill={C} opacity={o} />
const dot = (x, y, r, o) => <circle key={`${x}-${y}-${r}`} cx={x} cy={y} r={r} fill={C} opacity={o} />
const line = (d, w = 4, o) => <path key={d} d={d} {...L} strokeWidth={w} opacity={o} />

// Marks round a circle: [from, to] radius, every `step` degrees
const rays = (cx, cy, r1, r2, step, w, o, from = 0, to = 360) => {
  const out = []
  for (let a = from; a < to; a += step) {
    const t = a * Math.PI / 180
    out.push(<line key={a} x1={cx + Math.cos(t) * r1} y1={cy + Math.sin(t) * r1} x2={cx + Math.cos(t) * r2} y2={cy + Math.sin(t) * r2}
                   stroke={C} strokeWidth={w} opacity={typeof o === 'function' ? o(a) : o} />)
  }
  return out
}

// A ring folded `n` times (RONE Shifter's picture): radius r, fold depth k, turned by `ph`
const folded = (r, k, ph, n = 6) => {
  const pts = []
  for (let a = 0; a < 360; a += 4) {
    const t = a * Math.PI / 180, q = r * (1 + k * Math.cos(n * t + ph))
    pts.push(`${(50 + q * Math.cos(t)).toFixed(1)} ${(50 + q * Math.sin(t)).toFixed(1)}`)
  }
  return `M${pts.join('L')}Z`
}

// The VU window: a lit face, the scale and the needle cut out of it (no colour of their own)
const vu = (x, y, w, h, scale, needle) => (
  <>
    <rect x={x} y={y} width={w} height={h} rx="4" fill={C} opacity=".92" />
    <path d={scale} fill="none" stroke="#101215" strokeWidth="2.4" strokeLinecap="round" />
    <path d={needle} fill="none" stroke="#101215" strokeWidth="2.8" strokeLinecap="round" />
  </>
)

export const GLYPHS = {
  ReverseReverb: line('M24 74C47 74 47 25 75 25V74', 9),

  RoneStutter: <>{bar(16, 34, 9, 32, 4.5)}{bar(35.5, 20, 9, 60, 4.5)}{bar(55, 34, 9, 32, 4.5)}{bar(74.5, 20, 9, 60, 4.5)}</>,

  RoneStucker: <>{line('M75 50A26 26 0 1 1 66 30', 9)}{line('M70 17V31H56', 9)}</>,

  RoneThrow: <>
    {line('M5 51H95', 2.2, 0.6)}
    {bar(8, 20, 8, 28)}{bar(41, 25, 8, 23)}{bar(74, 30, 8, 18)}
    {bar(24.5, 54, 8, 26)}{bar(57.5, 54, 8, 21)}{bar(87, 54, 8, 16)}
  </>,

  RoneClipper: <>
    {bar(18, 28, 8, 54, 1.5)}{bar(33, 40, 8, 42, 1.5)}{bar(48, 32, 8, 50, 1.5)}{bar(63, 46, 8, 36, 1.5)}{bar(78, 28, 8, 54, 1.5)}
    <path d="M8 24H96" fill="none" stroke={C} strokeWidth="2.6" strokeDasharray="6 4" opacity=".75" />
    {bar(18, 14, 8, 7, 1.5, 0.45)}{bar(78, 14, 8, 7, 1.5, 0.45)}
    {line('M8 87H96', 1.8, 0.45)}
  </>,

  RoneRise: <>
    <path d="M28 63A22 22 0 0 1 72 63Z" fill={C} />
    {rays(50, 63, 27, 41, 18, 2.6, (a) => (a % 36 === 0 ? 0.9 : 0.55), 198, 343)}
    {line('M9 63.5H91', 2.6)}
    {line('M33 72H67', 2.8, 0.75)}{line('M38 78.5H62', 2.8, 0.5)}{line('M42 85H58', 2.8, 0.3)}
  </>,

  RoneIron: <>
    <path d="M11 46C15 43 18 44 21 40C24 36 26 40 28 33L30 29V63L27 60C24 55 23 52 20 49C17 48 14 48 11 46Z" fill={C} opacity=".8" />
    <path d="M34 36C36 32 38 32 40 38C42 33 45 34 47.5 38V75C45 71 44 77 41 73C39 77 36 77 34 72Z" fill={C} opacity=".9" />
    <path d="M51.5 22L53 24C55 14 58 11 60 24C62 17 64 17 65 21V70C63 74 61 73 60 68C58 78 55 79 53 67L51.5 69Z" fill={C} />
    <path d="M69 38C72 37 73 44 75 46C78 47 80 50 83 51C85 51.5 87 52.5 89 53.500C85 55 82 55 80 56C77 58 75 58 74 61C72 66 71 69 69 69Z" fill={C} opacity=".8" />
  </>,

  RoneFlanger: line('M50 50C43 39 37 34 29 34A16 16 0 0 0 29 66C37 66 43 61 50 50C57 39 63 34 71 34A16 16 0 0 1 71 66C63 66 57 61 50 50Z', 9),

  RoneAfterspace: <>
    <circle cx="20" cy="50" r="5" fill="none" stroke={C} strokeWidth="5" />
    {line('M31 38A16 16 0 0 1 31 62', 6.5, 0.95)}
    {line('M42 30A26 26 0 0 1 42 70', 6.5, 0.72)}
    {line('M53 22A37 37 0 0 1 53 78', 6.5, 0.5)}
    {line('M64 15A47 47 0 0 1 64 85', 6.5, 0.3)}
  </>,

  RONEAnalyzer: line('M10 54H22C29 54 29 21 35 21C42 21 42 81 49 81C56 81 56 34 62 34C68 34 68 54 76 54H90', 5.6),

  Rone1176: <>
    {vu(4, 23, 63, 46, 'M7 53A42 42 0 0 1 64 53', 'M28 43L34.5 68')}
    {bar(74, 23, 20, 11, 2, 0.35)}{bar(74, 37.5, 20, 11, 2, 0.35)}{bar(74, 52, 20, 11, 2, 0.35)}{bar(74, 66.5, 20, 11, 2)}
  </>,

  Rone2A: vu(11, 24, 78, 48, 'M16 52A52 52 0 0 1 84 52', 'M36 40L48 71'),

  RoneSidechain: <>
    {line('M5 52C8 20 14 20 19 45C24 78 29 78 34 52C38 32 43 32 48 48', 5, 0.5)}
    {line('M51 57C55 86 60 88 64 54C68 18 74 18 79 54C83 88 89 88 94 53', 5)}
    {dot(49.5, 52, 7)}
  </>,

  RoneDelay: <>
    {bar(16, 18, 6.5, 64)}{bar(32, 22, 6.5, 27, 2, 0.9)}{bar(45, 52, 6.5, 21, 2, 0.75)}{bar(58, 33, 6.5, 16, 2, 0.6)}{bar(70, 52, 6.5, 12, 2, 0.45)}{bar(82, 40, 6.5, 9, 2, 0.32)}
    {line('M28 50.500H92', 1.4, 0.35)}
  </>,

  RoneReverb: <>
    <ellipse cx="11" cy="50" rx="3.5" ry="25" fill="none" stroke={C} strokeWidth="2.2" />
    <path d="M22 50C25 27 29 18 36 18C49 18 66 45 92 50C66 55 49 82 36 82C29 82 25 73 22 50Z" fill={C} fillOpacity=".34" stroke={C} strokeWidth="2.2" strokeLinejoin="round" />
    <path d="M27 50C28 40 31 36 35 37C42 39 48 47 55 50C48 53 42 61 35 63C31 64 28 60 27 50Z" fill={C} opacity=".7" />
    <ellipse cx="46" cy="50" rx="5" ry="27" fill="none" stroke={C} strokeWidth="1.4" opacity=".5" />
    <ellipse cx="66" cy="50" rx="2.6" ry="11" fill="none" stroke={C} strokeWidth="1.4" opacity=".5" />
  </>,

  RoneFilter: <>
    <path d="M40 15A18 18 0 0 1 60 15A20 20 0 0 0 60 47A18 18 0 0 1 40 47A20 20 0 0 0 40 15Z" fill={C} />
    {line('M9 91H16C31 91 25 64 34 64H66C75 64 69 91 84 91H91', 3.4)}
  </>,

  RoneGrain: <>
    {line('M8 47C14 30 24 26 31 45C37 60 40 71 51 69', 9)}
    {dot(60.5, 58, 4.8)}{dot(70, 42.5, 3.9, 0.85)}{dot(80.5, 38, 3.2, 0.7)}{dot(91, 50.5, 2.6, 0.55)}
  </>,

  RoneHook: line('M71 12V61A21 21 0 0 1 29 61V47', 8),

  RoneListen: <>
    {dot(50, 50, 8.5)}
    {line('M31 34A25 25 0 0 0 31 66', 6)}{line('M69 34A25 25 0 0 1 69 66', 6)}
    {line('M18 20A45 45 0 0 0 18 80', 6.5, 0.8)}{line('M82 20A45 45 0 0 1 82 80', 6.5, 0.8)}
  </>,

  RoneFuzz: <>
    {line('M9 57C13 28 16 29 20 29C29 29 26 77 36 77', 3)}
    {line('M24 77C34 77 31 29 40 29C49 29 46 77 56 77', 3)}
    {line('M44 77C54 77 51 29 60 29C69 29 66 77 76 77', 3)}
    {line('M64 77C74 77 71 29 80 29C84 29 87 28 91 57', 3)}
    {line('M9 77H91', 1.8, 0.7)}
    {line('M11 25H89', 3.4)}
  </>,

  RoneWide: <>
    <path d="M50 12L88 50L50 88L12 50Z" fill={C} fillOpacity=".08" stroke={C} strokeWidth="2.8" strokeLinejoin="round" />
    <ellipse cx="50" cy="50" rx="28" ry="11.5" fill={C} opacity=".22" />
    <ellipse cx="50" cy="50" rx="21" ry="8" fill={C} opacity=".35" />
    <ellipse cx="50" cy="50" rx="13" ry="4.6" fill={C} opacity=".7" />
    {bar(8, 40, 7, 20, 2)}{bar(85, 40, 7, 20, 2)}
  </>,

  RonePanorama: <>
    {line('M9 44C28 18 72 18 91 44', 3.6)}
    <path d="M50 77L27 30M50 77L73 30" fill="none" stroke={C} strokeWidth="1.2" opacity=".3" />
    {line('M50 26V71', 3.6)}
    {dot(50, 24, 5.4)}
    <circle cx="50" cy="77" r="4.2" fill="none" stroke={C} strokeWidth="2.6" />
  </>,

  RoneTimer: <>
    <circle cx="50" cy="50" r="24" fill={C} opacity=".12" />
    <path d="M50 14A36 36 0 0 0 14.7 57" fill="none" stroke={C} strokeWidth="5" opacity=".25" />
    {line('M50 14A36 36 0 1 1 15 58', 5)}
    {dot(14, 57, 4.4)}
    <path d="M50 50V39M50 50L60 57" fill="none" stroke={C} strokeWidth="4.6" strokeLinecap="butt" />
    {dot(50, 50, 3.4)}
  </>,

  RoneMax: <>
    <path d="M24 77A35 35 0 1 1 84 46" fill="none" stroke={C} strokeWidth="6" strokeLinecap="butt" />
    <path d="M84 46A35 35 0 0 1 76 77" fill="none" stroke={C} strokeWidth="6" opacity=".25" />
    <circle cx="50" cy="51" r="23" fill={C} opacity=".16" />
    {dot(64, 49, 4)}
  </>,

  // --- Not in the public catalogue yet (dev builds and the next releases) ---
  x80372b7d: <>
    <path d="M50 12L83.5 31V69L50 89L16.5 69V31Z" fill="none" stroke={C} strokeWidth="2.8" strokeLinejoin="round" />
    {line('M29 37L41 35V51L55 49V38L69 35V49', 1.8, 0.4)}
    <path d="M28 54L41 46V64L69 46V63L71.5 64" fill="none" stroke={C} strokeWidth="4.6" strokeLinejoin="round" strokeLinecap="round" />
  </>,

  RoneBassline: <>
    {bar(27, 27, 10, 29, 4, 0.75)}{bar(45, 35, 10, 21, 4, 0.75)}{bar(62.5, 41, 10, 15, 4, 0.75)}
    {line('M14 75C22 64 27 64 32 73C38 85 44 85 50 74C56 64 62 64 67 73C73 85 79 85 86 75', 4.6)}
  </>,

  // Look for a sound: a glass over a wave (Liran's pick, 30.12.2026)
  RoneBrowser: <>
    <circle cx="43" cy="43" r="31" fill={C} fillOpacity=".08" stroke={C} strokeWidth="5" />
    {line('M66 66L89 89', 9)}
    {bar(24, 37, 5, 12, 2.5, 0.6)}{bar(32.3, 29, 5, 28, 2.5, 0.85)}{bar(40.5, 22, 5, 42, 2.5)}{bar(48.7, 32, 5, 22, 2.5, 0.85)}{bar(57, 38, 5, 10, 2.5, 0.6)}
  </>,

  RoneChannels: <>
    {line('M26 36V84', 2.6, 0.45)}{line('M50 34V84', 2.6)}{line('M74 36V84', 2.6, 0.45)}
    {bar(19, 60, 14, 8)}{bar(42, 46, 16, 9)}{bar(67, 68, 14, 8)}
    {line('M50 8V22', 3)}<path d="M43 20H57L50 29Z" fill={C} />
  </>,

  RoneControl: <>
    {line('M54 76L46 48L44 35L43 27L42 20', 2.6)}{line('M54 76L66 52L69 43L71 37L73 31', 2.6)}
    {line('M46 48L53.5 46.500L60.5 48.500L66 52', 2.6)}{line('M53.5 46.500V32L52.5 17', 2.6)}{line('M60.5 48.500L62 35L63.5 21', 2.6)}
    {line('M54 76L46 70L38.5 63L33 57L28 51', 2.6)}
    {[[42, 20], [52.5, 17], [63.5, 21], [73, 31], [28, 51]].map(([x, y]) => dot(x, y, 3.4))}
    {[[43, 27], [44, 35], [46, 48], [53, 24], [53.5, 32], [53.5, 46.5], [62.7, 28], [62, 35], [60.5, 48.5], [71, 37], [69, 43], [66, 52], [33, 57], [38.5, 63], [46, 70], [54, 76]].map(([x, y]) => dot(x, y, 2.4))}
    <ellipse cx="50" cy="85.5" rx="24" ry="2.2" fill="none" stroke={C} strokeWidth="1.6" opacity=".75" />
  </>,

  RoneEQ: <>
    {line('M8 50C20 50 23 24 34 24C48 24 56 70 71 70C80 70 82 50 92 50', 7.5)}
    <circle cx="34" cy="24" r="5.4" fill="#101215" stroke={C} strokeWidth="4.6" />
    <circle cx="71" cy="70" r="5.4" fill="#101215" stroke={C} strokeWidth="4.6" />
  </>,

  RoneGater: <>
    {bar(13, 20, 14, 16)}{bar(32, 20, 8, 16)}{bar(48, 20, 20, 16)}{bar(76, 20, 8, 16)}
    {line('M13 44H94', 1.8, 0.45)}
    {bar(13, 52, 14, 24, 2, 0.75)}{bar(32, 52, 8, 24, 2, 0.75)}{bar(48, 52, 20, 24, 2, 0.75)}{bar(76, 52, 8, 24, 2, 0.75)}
  </>,

  RoneReel: <>
    {bar(2, 20, 41, 8, 2, 0.35)}{bar(9, 33, 84, 8, 2, 0.35)}{bar(2, 46, 50, 8, 2, 0.35)}{bar(23, 60, 73, 8, 2, 0.35)}{bar(5, 73, 35, 8, 2, 0.35)}
    <rect x="31" y="9" width="37.5" height="82" rx="5" fill="none" stroke={C} strokeWidth="3.4" />
    {bar(52.5, 11, 3, 78, 0)}
  </>,

  RoneStage: <>
    {line('M9 32C30 8 70 8 91 32', 3)}{line('M9 82H91', 3)}
    {[[13, 38], [13.5, 45.5], [14.5, 53], [16, 60.5], [18, 68]].map(([x, y]) => bar(x, y, 12.5, 5.6, 1.4))}
    {[[74.5, 38], [74, 45.5], [73, 53], [71.5, 60.5], [69.5, 68]].map(([x, y]) => bar(x, y, 12.5, 5.6, 1.4))}
    <path d="M50 30L41 78H33ZM50 30L54 78H46ZM50 30L67 78H59Z" fill={C} opacity=".4" />
  </>,

  RoneStemSorter: <>
    {bar(9, 23, 20, 5.6, 2.4, 0.45)}{bar(16, 33, 16, 5.6, 2.4, 0.45)}{bar(8, 43, 23, 5.6, 2.4, 0.45)}{bar(13, 53.5, 14, 5.6, 2.4, 0.45)}{bar(9, 64, 19, 5.6, 2.4, 0.45)}{bar(17, 74, 12, 5.6, 2.4, 0.45)}
    {line('M44 34L54 50L44 66', 3.4)}
    {bar(62, 25, 4.6, 6.4, 1.2)}{bar(62, 36, 4.6, 6.4, 1.2)}{bar(62, 55, 4.6, 6.4, 1.2)}{bar(62, 66, 4.6, 6.4, 1.2)}
    {bar(69, 25, 22, 6.4, 1.6)}{bar(69, 36, 22, 6.4, 1.6)}{bar(69, 55, 22, 6.4, 1.6, 0.65)}{bar(69, 66, 22, 6.4, 1.6, 0.65)}
  </>,

  RoneTonic: <>
    {line('M23 15V87', 1.6, 0.35)}{line('M77 15V87', 1.6, 0.35)}
    <path d="M58 30C52 46 54 84 46 85V88H70V85C62 84 64 46 58 30Z" fill={C} opacity=".25" />
    {line('M10 88C28 88 42 88 47 82C54 72 54 40 58 32C62 40 62 72 69 82C74 88 82 87 90 88', 3.4)}
    {line('M58 15V87', 1.8, 0.7)}
    {line('M36 36C40 18 52 14 57 26', 2)}
    <circle cx="36" cy="42" r="3.4" fill="none" stroke={C} strokeWidth="2" />
    {dot(58, 31, 4.6)}
  </>,

  // The Color dial of its screen: the metal drop with a face inside the ring, and the line it plays for a mouth
  RoneAcid: <>
    <path d="M20.3 79.7A42 42 0 1 1 77 17.8" fill="none" stroke={C} strokeWidth="5.4" strokeLinecap="round" />
    <path d="M77 17.8A42 42 0 0 1 79.7 79.7" fill="none" stroke={C} strokeWidth="5.4" strokeLinecap="round" opacity=".25" />
    <path d="M49 20C61 18 74 27 78 40C83 55 79 68 68 75C58 81 42 81 32 75C21 68 18 55 22 41C26 29 37 21 49 20Z" fill={C} />
    <path d="M32 43L45 48.5M68 43L55 48.5" fill="none" stroke="#101215" strokeWidth="5.4" strokeLinecap="round" />
    <path d="M32 63C34.5 57 38 57 41 63C44 69 47 69 50 63C53 57 56 57 59 63C62 69 65.5 69 68 63" fill="none" stroke="#101215" strokeWidth="4.8" strokeLinecap="round" />
  </>,

  // The comb of lightning from its screen: five bolts on one line
  RoneShock: <>
    {[['M56 8L41 44H58L46 78', 5.6, 1], ['M35 32L25.5 53H37L30 78', 4.8, 0.85], ['M73 32L63.5 53H75L68 78', 4.8, 0.85], ['M17 52L10.5 65H18L14 78', 4, 0.6], ['M90 52L83.5 65H91L87 78', 4, 0.6]].map(([d, w, o]) =>
      <path key={d} d={d} fill="none" stroke={C} strokeWidth={w} strokeLinejoin="miter" strokeMiterlimit="8" strokeLinecap="butt" opacity={o} />)}
    {line('M9 87H91', 4.6)}
  </>,

  // Its big knob, and the folded rings that fly out of it
  RoneShifter: <>
    <circle cx="50" cy="50" r="15.5" fill={C} />
    <circle cx="56" cy="43" r="3.4" fill="#101215" />
    {line(folded(24, 0.05, 0), 3.4)}
    {line(folded(33.5, 0.075, 0.5), 3.4, 0.7)}
    {line(folded(43, 0.095, 1), 3.4, 0.42)}
  </>,

  // A voice, and the one breath in it that is pulled down
  RoneVocal: <>
    {bar(8, 41, 8, 18, 4)}{bar(21, 28, 8, 44, 4)}{bar(34, 13, 8, 74, 4)}
    <rect x="47.2" y="27" width="7.6" height="46" rx="3.8" fill="none" stroke={C} strokeWidth="1.8" opacity=".55" />
    {dot(51, 50, 4)}
    {bar(60, 20, 8, 60, 4)}{bar(73, 31, 8, 38, 4)}{bar(86, 42, 8, 16, 4)}
  </>,

  // One of the singers on its screen: the helmet, two eyes in the dark visor, and its voice on the chest
  RoneVocoder: <>
    {bar(20, 23, 6.5, 15, 3)}{bar(73.5, 23, 6.5, 15, 3)}
    <path d="M50 3C65 3 71 13 71 27C71 43 63 57 50 57C37 57 29 43 29 27C29 13 35 3 50 3Z" fill={C} />
    <path d="M50 14C59.5 14 64 20 64 29C64 40 59 49.5 50 49.5C41 49.5 36 40 36 29C36 20 40.5 14 50 14Z" fill="#101215" />
    {bar(40, 25, 7.5, 4.4, 2.2)}{bar(52.5, 25, 7.5, 4.4, 2.2)}
    {bar(40, 60.5, 20, 3.6, 1.8, 0.65)}
    <path d="M9 95V82C9 74 16 69 26 68H74C84 69 91 74 91 82V95Z" fill={C} />
    <path d="M34 78V85M42 74.5V88.5M50 77V86M58 73.5V89.5M66 78V85" fill="none" stroke="#101215" strokeWidth="4" strokeLinecap="round" />
  </>,

  // Three modules side by side, each with its own knobs
  RoneRackVST: <>
    {[[8, -40], [37.5, 35], [67, 100]].map(([x, a]) => {
      const t = (a - 90) * Math.PI / 180, cx = x + 12.5, at = (q) => `${(cx + q * Math.cos(t)).toFixed(1)} ${(40 + q * Math.sin(t)).toFixed(1)}`
      return <React.Fragment key={x}>
        <rect x={x} y="12" width="25" height="76" rx="4.5" fill={C} fillOpacity=".12" stroke={C} strokeWidth="3.4" />
        <circle cx={cx} cy="40" r="8.2" fill={C} /><path d={`M${at(2)}L${at(6)}`} stroke="#101215" strokeWidth="2.8" strokeLinecap="round" />
        <circle cx={cx} cy="68" r="4.8" fill={C} opacity=".75" /><circle cx={cx} cy="21.5" r="1.9" fill={C} />
      </React.Fragment>
    })}
  </>,

  ZafrirGuitar: <>
    <rect x="21" y="21" width="58" height="58" fill="none" stroke={C} strokeWidth="2.8" strokeLinejoin="round" />
    <path d="M50 10L90 50L50 90L10 50Z" fill="none" stroke={C} strokeWidth="2.8" strokeLinejoin="round" />
    <circle cx="50" cy="50" r="15" fill="none" stroke={C} strokeWidth="2" />
    {[0, 22.5, 45, 67.5, 90, 112.5, 135, 157.5, 180, 202.5, 225, 247.5, 270, 292.5, 315, 337.5].map((a) =>
      <circle key={a} cx={50 + 19.5 * Math.cos(a * Math.PI / 180)} cy={50 + 19.5 * Math.sin(a * Math.PI / 180)} r="1.2" fill={C} />)}
    <path d="M40 16V84M44 16V84M48 16V84M52 16V84M56 16V84M60 16V84" fill="none" stroke={C} strokeWidth="1.1" opacity=".75" />
  </>,

  ZafrirVoices: <>
    <path d="M20 46C19 33 27 27 37 26.500C41 26.5 44 29 49 30L52 36L51 39L55 38L52 43L56 45L54 52L51 58L57 69L40 77L33 66L26 62C22 58 20 52 20 46Z" fill={C} />
    {line('M53 35A6 6 0 0 1 59 39', 2.6)}{line('M53 28A14 14 0 0 1 66 38', 2.6, 0.8)}{line('M53 21.500A20 20 0 0 1 72 35', 2.6, 0.55)}
    {rays(50, 50, 34, 41, 12, 2, (a) => (a % 24 === 0 ? 0.95 : 0.55))}
  </>,
}

const glyphOf = (id) => GLYPHS[id] || GLYPHS[nameKey(id)]   // (nameKey: a product whose name is not public yet)

export const hasGlyph = (id) => !!glyphOf(id)

// The bare mark. `color` is the plugin's accent; the size comes from the class.
export function Glyph ({ id, color, className = '', style }) {
  const g = glyphOf(id)
  if (!g) return null
  return <svg viewBox="0 0 100 100" className={className} style={{ color, ...style }} aria-hidden="true" focusable="false">{g}</svg>
}
