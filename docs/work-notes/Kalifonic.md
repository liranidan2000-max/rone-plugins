# KALIFONIC — work notes

## Open

- [x] 6.12.2026 afternoon (1) — "שאני פתוח על פריסטים, אני רוצה שהחצים במקלדת יעבירו אחד אחד בחצים למטה ובלמעלה" ->
  with the preset browser open, the keyboard's down / up arrows load the next / previous sound in the list shown, one per
  press; the row is lit and the list scrolls with it.
- [x] 6.12.2026 afternoon (2) — "שהדברים האלה באמת יישמרו ואני לא אעבוד פה לחינם" (while he stars the pack sounds) -> his
  stars live in Documents/RONE PLUGINS/KALIFONIC/library.json (checked: 116, then 122). A pack favourite is 'f:<place>':
  deleting sounds would move every star onto another sound. Before any delete: a pack favourite by NAME, the old ids moved
  over once. Guard meanwhile: Kalifonic/_scratch/favs-guard (a snapshot by name on every change).
- [x] 6.12.2026 afternoon (3) — "תוסיף לי פה exclude favorites ... זה לא יראה לי את הפייבוריטים, ככה אני אוכל כל פעם
  בהמשכים ... להמשיך את האסיפה שלי" -> a switch under FAVOURITES in the browser's side list: on = every list hides the
  starred sounds, so each visit shows only what is left to hear; it stays on after reopening.
  -> ALL THREE in DEV 0.9.0.55 WINDOWS (Kalifonic 80df91c on feat/serum-bank, pushed; the Mac was off: later
  `dev_publish_mac.py --all`; published, not installed - FL held the VST3, his Center installs it). (1) down / up in the open
  browser, from the search field too, the lit row in view, the list keeps its scroll on a load or a star. (2) pack id =
  'p:<name>'; 'f:<place>' stars move over once while the bank is the same 868 (checked on 4 of his: the names match the
  guard's), bridge.js writes the moved list to library.json. (3) EXCLUDE ★ (dashed row under FAVOURITES, lit when ON):
  every list but FAVOURITES without the starred sounds, the counts = what is left, kept in library.json; a sound starred
  away while it plays: the arrows go on from its place. Gate: finish_check PASS (0 findings).

- [x] 6.12.2026 — THE PACK SOUNDS WITHOUT THEIR STAMP ("כל הפריסטים שיש לנו בתוך התוכנה, תמחק את כל הטקסטים שקשורים
  לחבילות והכל. כדי שהם יהיו בלי החותמת שלהם. אחר כך ... אני אאזין לכל פריסט, ופריסט שאני אוהב אני אוסיף אותה
  למעדפים, ומה שלא אנחנו נמחק") -> DEV 0.9.0.54 WINDOWS + MAC, Kalifonic 9f93b71 on feat/serum-bank (pushed).
  1. tools/build_ui.py puts the pack bank into the page without its file names (src), packs and makers; a table's own
     name (often a maker's code: BASIC_MCB, ANALOG_BD_SIN ...) becomes TABLE 001..550, one number per table file.
     ui-src/factory_bank.local.js keeps them all for the tests (page_bank_check.py reads src from there now).
  2. The browser: a pack sound is its name + its category (no pack chip, no maker - Liran's own 13 still say MINE /
     LIRAN); a chip shows only where a sound carries it (FULL-ON, PROG, DARK, GOA, HI-TECH, ZAP, ALL IN ONE, SERUM
     were empty chips; PERC gets one for the kicks); FROM SERUM is gone while it is empty.
  3. 43 names carried a pack or a maker (ECHOTRONICS, INFINITE ..., VIRTUAL ..., KICK FACTORY #05-11, GRIDER BIT 01-15,
     SAKYA GROOVE, GROOVEMUNI, MARROQUIN SAW, INFINITUS) or a broken one (MATHS BASS (LAYER), FAT SUPERSAW (PLAY 2
     OCTAVES, BASS LAYER SAMPLE ME, EIO Ê Ê): new names in tests/serum_bank/names.local.json, renamed in place.
  The order did not move: a favourite is 'f:<place>', every star stays on its sound.
  Gates: finish_check PASS (0 findings); the built page in a headless browser: 868 pack sounds, makers only "" / LIRAN,
  no row or page text with a pack word, chips LEAD BASS PAD PLUCK FX KEYS SEQ ATMOS ACID STAB MINE PERC; the table
  names with the plugin's answer stood in: TABLE nnn on 12 sounds, no original name. page_bank_check on the standalone
  PASS at 13:05 (1101 sounds: values, tables, noises, 4972 FX units, 570 delays, the RONE bank's mod slots - 0 differ;
  a first run at 10:37 stopped when Liran came back to the PC). Installed on the PC after FL closed.
  NEXT (Liran): he listens to every sound and stars what he likes; then everything without a star goes, and later
  only our own sounds remain. RONE ORIGINAL (233 of our own) was not touched.
- [x] 6.12.2026 — GENRE PACKS ("אני רוצה שתיצור לנו כמה חבילות לפי סגנון מוזיקה, מלודיק טכנו, אינדי דנס כמו מכבי
  האוס, פסאי טרנס, סינמטיק, אפרו האוס, ועוד שתי ז'אנרים הכי חזקים שיש ... פריסטים ברמה גבוהה ... מחולקים לפי קטגוריות
  והז'אנרים שלהם") -> DEV 0.9.0.53 WINDOWS + MAC, Kalifonic b2b2bf0 on feat/serum-bank (pushed). RONE ORIGINAL is now
  8 packs, 233 sounds of our own: CORE 31 (round 1) + PSYTRANCE 31 (142, F#) + MELODIC TECHNO 29 (124, Am) + INDIE DANCE
  29 (118, E / Hijaz) + AFRO HOUSE 28 (122, Gm) + TECH HOUSE 29 (126, Fm) + HARD TECHNO 28 (150, F#m) + CINEMATIC 28
  (120, Dm). The two extra genres: tech house and hard techno. Every sound is a recipe (tests/rone_bank/packs/<key>.py on
  rone.py; README.md there is the how-to + the traps): KALIFONIC's own tables and noises only, four named macros, MOD
  WHEEL + velocity, mono lows, -16 LUFS, QC pass, CPU under 3 % a voice. Splice's top packs per genre were read for WHAT
  a pack carries (categories, roles), nothing taken from them.
  1. Browser: RONE ORIGINAL opens into its packs (a row each, BPM + style as its tooltip); in a pack the chips are its
     categories (BASS ACID LEAD PLUCK KEYS STAB SEQ PAD ATMOS FX); a sound's label reads "PSYTRANCE · BASS"; the card
     names a library table by its name. The bank file writes each sound against one neutral start (454 KB for 233).
  2. Loading all 233 in the plugin found 6 it would not play as rendered: three SMEARs in the rack (the page's rack has
     no SMEAR unit - the slot was dropped and the units after it moved up), an osc SEMI of 19 / 14 (range +-12: clamped
     to 12, a drawbar quint and a ninth became octaves), a MOD ENV decay of 0 (min 1 ms). Fixed in the recipes;
     verify_js.py now fails both kinds, rone_probe / page_bank_check also compare a RONE sound's mod slots and curves.
  3. rone.py: CONVOLVE's trim default was 1 (5 % of the IR - a small room for every call without trim) -> 0. rone_qc.py
     keeps only the current names in qc.json / levels.json.
  Gates: finish_check PASS, idle_pump PASS, page_bank_check PASS (the 868 pack sounds + all 233 RONE sounds with their
  library tables, noises and mod slots), every pack's QC 233/233 (CPU a voice 1.8-2.6 % at worst per pack), the core
  pack bit-identical to round 1.
  OPEN: his ears (8 mp3s by Telegram, one per pack, times by category); which packs ship in 1.0. The designers' engine
  wishes: AMP ATTACK / SUSTAIN as matrix destinations, formant filters that follow CUTOFF (engine_rev 0 writes ignore it),
  a chaos LFO that does not stall at slow rates (ROSSLER is not seeded per voice), a ducker after the rack / sidechain,
  arp + scale-quantizer destinations, DRAWBARS past the 8th harmonic, rone.phaser() in the factory bank's cheaper mode 1.

- [x] 6.12.2026 — THE RELEASE REVIEW'S FIRST ROUND ("צור לנו בנק מקורי אבל אל תמחק עדיין תקיימים שם, דבר שני גבה מה שצריך
  לגבות כמו שאמרת שלא מגובה, תקן את רשימת הגלים וסבב תיקונים על הדברים הקטנים") -> DEV 0.9.0.52 WINDOWS + MAC, Kalifonic
  0f51e1e on feat/serum-bank (pushed). Gates: finish_check PASS (now opens the wave list), idle_pump PASS, kalitests all
  pass (+13o OUTPUT CLIP), old presets 85/85 bit-identical, the RONE bank 31/31 on the standalone (values, library
  tables + names, library noises). page_bank_check's 868 pack sounds NOT re-run: its window was minimised within
  seconds every time (he was working in Studio Pro) - run it when the PC is free.
  1. BANK: RONE ORIGINAL, 31 sounds of our own (tests/rone_bank, ui-src/factory_bank_rone.js, in the repo): only our
     180 library tables and noise library, -16 LUFS each, 4 named macros each. The pack bank stays (not deleted).
  2. BACKUP: the 4 Kalifonic branches pushed to the private repo; the 1.5 GB data (packs, Factory WAVs, captures) zipped
     to Dropbox.
  3. The wave list opens again (a 'let' inside a comment since 3.12).
  4. Small round: macros named by what they move, OUTPUT CLIP switch (settings > QUALITY), the hexagon's DROP ANY
     SAMPLE HERE hint, FINE with three oscillators, CUT ITSELF (was 1 PER KEY), WARP menus show a caret, right-click
     copy / paste of an OSC / ENV / LFO, the MODS list names every source (was 'X30') and shows whole destinations.
  OPEN: his ears on the 31 sounds (an mp3 went by Telegram); content path for 1.0 (more RONE sounds vs the packs);
  the engine's DIST curves rest on a DC offset (-56 dBFS at DIODE 1 drive 22) - the bank works around it with a 15 Hz cut.

- [x] 3.12.2026 — HIS FL ROUND on DEV 0.9.0.50 ("תאסוף תיקונים" -> "תחפש עוד בעיות ותמצא אותם ותסדר") -> DEV 0.9.0.51
  WINDOWS (the Mac was off: later `dev_publish_mac.py --all`), Kalifonic 7112a1f local. kalitests all pass (+29j, 29k; the
  psy-bass BUDGET gate swings 0.64-0.81 % before AND after under load), kalifuzz 0 NaN, page_bank_check PASS (868 sounds):
  1. Dragging an LFO onto CUTOFF painted blue squares over every knob (a text selection: the body's rule read
     `-webkit user-select` - a typo the Mac's WebKit ignores). Fix: the prefixed rule on every element but the typing
     fields, `selectstart` refused outside them, the selection cleared when a source drag starts, no image drag.
  2. ENVELOPE: "I can grab A, not D" - a decay longer than the held note put the D handle on the release tail (on the
     floor right of R, or out of the box). Fix: D stands at SUSTAIN where the decay ends; past NOTE OFF a faint dashed line.
  3. OSC on / off: "B on stays OFF, A off keeps playing" - buildOsc's handlers kept S.osc[i] from the first build; a
     preset replaces the object (applyState), so the buttons, the table arrows and the screen drag edited a dead copy.
     Fix: every handler reads S.osc[i] when it runs.
  4. A sweep for more of the same (every knob moved on INIT and on a factory sound, every handler audited).
  FOUND AND FIXED in the sweep (two read-only audits + a browser harness: tools/preview_page.py ?fake=1 now keeps every
  listener and serves /defs.json from `kalirender --defs tests/build/defs.json`; all 178 knobs wheeled on INIT and on
  SYNC 303 reach a parameter, also with the page's timers throttled):
  5. Factory sounds: an edit was the hand's only inside a 600 ms window - late timers (hidden / busy WebView) lost it and
     the sound's value came back (12 knobs dead in one run). Now any page edit since the last send counts (handNow);
     a value rawBase never had counts too; host automation on a factory sound is the player's (rawOff); MIDI CC = a touch.
  6. Envelope drag used s = H / 330 while the drawing used its own scale: the handle ran from the hand, S never hit 0.
  7. ENV 4 / HOLD handles never took a factory value over (the drag says A/D/H/R, the wheel x; the hook read a/d/h/r).
  8. LEGATO (keys panel) wrote S.play.legato, which nothing sent: it is glide_mode now. TRIG LEGATO in POLY did
     nothing: it takes MONO along (and POLY sets RETRIG). LOOP and the envelope's BPM switch had no engine behind them:
     hidden until they do.
  9. LFO SYNC switch and the lit LFO tab did not follow the LFO shown (after a preset / reopen: knobs edited LFO 3 under a
     lit LFO 1).
  10. Host automation re-built the whole FX rack every 30 ms (a knob there died under the hand): a light repaint now.
  11. Reopening the window after automation showed the old knob values (restore never read HOST): it does now.
  12. Macro names: all eight sent every time (fewer names left the last sound's in the plugin / host).
  13. Mod popups: an index of -1 removed the LAST mod; the wave list and the SPLITTER bands panel kept dead objects.
  14. DISTORTION LO CUT reached no parameter at all (any sound): new p8 = Hz, 12 dB/oct before the shaper, 0 = as
      before (no bank sound sets it; gate 29k).
  15. Engine: OSC ON / OFF under a held note now fades 4 ms (it clicked; gate 29j); a SAMPLE / GRANULAR oscillator
      switched on again under a held note starts its sample (it stayed silent); an oscillator that does not play is no
      mod source (OSC A..C held their last sample).
  16. Plugin: uiState / macro names behind a lock (a host autosave on another thread); a sample dropped while the last
      one is still analysed gets a message (it returned silently and the old result came under the new name).

- [x] 1.12.2026 night — the DC in 24 factory sounds ("כן, תנקה") -> DEV 0.9.0.47 Windows (the Mac was off: later
  `dev_publish_mac.py --all`). Kalifonic 6fc3871, local. A 3 Hz one-pole high pass in Engine::renderBlock after the FX
  and the macro chains, before gain / EQ / limiter / soft clip; part of clipOutput (the measuring tests turn it off),
  cleared by kill() (CC 120). Whole bank before / after: every resting DC gone (worst FX Errorhead -26 dBFS); levels
  per third octave above 20 Hz move 0.04 dB median, 0.62 dB at most (FX Slither, which carried infrasound under 5 Hz);
  peaks moved over 1 dB only in FX Slither (-2.8) and LD Acid Fighters (+1.4). kalitests / fx2 / tablelib / noise /
  sampler / fuzz all pass.

- [x] 1.12.2026 evening — HIS NOTES + QUESTIONS ("תאסוף הערות ... ואת השאלות אחר כך") -> DEV 0.9.0.46 Win + Mac
  (Kalifonic e93fd2f, local, not pushed). Mockup with before / after: docs/mockups/kalifonic-notes-1-12
  (https://claude.ai/artifact/FnWpD8nBLuv9AnHaDFQ5KG).
  Notes: (1) a fresh instance opens on INIT, not PSY LEAD (default_state.json = the page's INIT); (2) the category line
  5 px off the preset name, box 38 px; (3) ARP FLOW: SPACE + MOVE at 0 (make_bank.py TWEAKS, survives bank runs);
  (4) drag targets: a near-white ring + ice halo on every knob a source can land on; (5) a visible macro lock (padlock
  on the knob's corner, yellow when locked, LOCK key in the window; he chose it, "ב', בפינה"; variant A before
  the name removed in Kalifonic a66cde9); (6) the macro window rebuilt in KALIFONIC's parts - APPROVED. His word on the
  whole round in FL: "כל השאר הדברים שראיתי, הכל עובד".
  Questions answered: FISH N CLIPS = Serum 2 key ranges per oscillator (by its maker; only it and ANALOG ARP use them);
  macros open in 128 of 177 sounds = the Serum maker's places - AND our macro chains rode on them (TAKI: our
  reverb / delay / width / compressor on top) -> FIXED: a factory sound starts with no chain of ours; every sound in the
  bank is translated from Serum (76 his folder, 101 ECHOTRONICS), 170 on engine_rev 1, 7 kept on v1.
  Gates: finish_check PASS, page_bank_check PASS, idle_pump_check PASS (fails if a saved standalone state opens on
  the FX page - run it with no KALIFONIC.settings), page scripts node --check OK. Fresh VST3: 1.2 % playing, 0.08 % rest.
- [ ] 1.12.2026 — FL CPU 461 % ("עדיין בעיה", FL's plugin performance list: KALIFONIC 461 %) -> FIXED in DEV 0.9.0.45
  Windows (Kalifonic 42f04ad, local, not pushed). The real cause, not the window: JUCE's VST3 wrapper calls
  setNonRealtime() on EVERY process() call, and ours stopped + joined the FX worker and started it again each time:
  the audio thread waited for a thread every block (sampler on the real VST3: ~93 % of samples in Fx2Worker::stop).
  Now it acts only on a real change. RonePerfHost, default sound, 4-note chord, % of one core: 48k/512 93.5 -> 3.5
  (slowest block 13.9 -> 0.6 ms), 44.1k/64 50..459 -> 3.8, at rest 3.4 -> 0.6. No DSP change. idle_pump_check PASS.
  RonePerfHost gained `--profile` in the dsp phase (names a plugin's own functions from its PDB: build RelWithDebInfo).
  Waits for his FL check (FL must load the plugin again: remove + add, or reopen the project).
- [ ] 1.12.2026 — VISUAL AUDIT: "תעבור עכשיו על כל הפלאגין ותחפש בעיות ויזואליות ... כפתורים שברחו, דברים שיצאו במסגרת ... גם דברים שהם לא סימטריים" -> 35 issues in a mockup (docs/mockups/kalifonic-visual-audit), his answer: "את הכל"
  -> FIXED in DEV 0.9.0.44 Windows (Kalifonic f8d0ee0, local, not pushed). All 35, in `ui-src` only (no DSP, no
  parameter, old presets untouched):
  BROKEN: LFO MOVES box 12px out of the LFO panel in every preset (M1: it gives way); the LFO shape menu cut by the
  window (M2: it scrolls inside the room left); the MODS popover far from its key (M4: under it); a hash instead of
  the table name after the wave editor (S2: the factory name, or FACTORY TABLE); the roll's key column had holes for
  black keys in the dark theme (A1: black keys lie on white ones, ARP + CLIP); the splitter BANDS popover over the
  plugin head (F1: no popover rises over the head row; one that runs past its panel lines up with it - also S3);
  PLATE's empty frame (F2); the FX filter screen drew no curve (F3: its label was drawn first and the curve's stroke
  went round the label) and the distortion curve ran into its chip.
  OUT / CUT: long preset names (H1: 9px step, then the name glides under the mouse), wave / noise names (S1: tighter
  head, OSC C's x on the screen's corner), filter texts under the curve (S5), envelope values on the handles (M3: the
  curve keeps 11/9/27px clear), K1 keyboard letters under the black keys (below them now), the ARP pattern list
  (A2: fixed head, the list scrolls and fades), GR 0.0 dB (F4) and the delay label (F10) under their lines, the
  preset browser cutting the page (W1: the page under it darkens).
  NOT SYMMETRIC / POLISH: one preset-bar width (H2), SUB popover to its content (S4), hexagon NO SAMPLE label (S6) and
  its drop boxes inside it (S7), SINE label over a triangle (M5: the drawn shape's name, or CUSTOM), the knob mod
  popover over DRAG ANY SOURCE (M6: above the knob), PITCH notch + the corner screw under the grip (K2), FOLLOW over
  ALL / BASS / SCALE / CHORD (A3), one row of knobs and one card width on the FX page (F5), the EQ's empty line in the
  page's type + the help row clear of +12 (F6), an empty BUS = one round + ADD AN EFFECT (F7), toasts in capitals at
  the bottom of the stage (F8), the chosen FX view in the light theme (F9), "1 voice" (W2), the wave editor's strip
  under its drawing + the library in the editor's size (W3), the settings VOICE row + THIS SOUND at the foot of the
  PRESET card (W4), the About sticker and version line (W5). Also: a settings popover now closes when the page
  changes (the NOISE settings stayed open over the FX page).
  Checked: the 88 tour states + the 177-preset sweep re-shot (before / after crops in the mockup), finish_check
  PASS (0 findings), page_bank_check PASS, idle_pump_check PASS. Left: a wave name still gets "..." where FINE shows a value too (17 of 177 presets, was 76; the full name on hover); the
  longest preset name glides under the mouse. Mac: offline -> `dev_publish_mac.py --all`. Waits for his look.

- [ ] 1.12.2026 — IDLE CPU: "נתקע לי הכרטיס קול כשאני מפעיל את הקליפוניק ... כלום לא מתנגן, ה-CPU בשמיים בתוך ה-FL"
  -> FIXED in DEV 0.9.0.43 Windows (Kalifonic c4c82f3, local, not pushed; Mac offline -> `dev_publish_mac.py --all`).
  The engine was never it (~1 % of a core at rest, voices end). The WINDOW was: measured in the real plugin
  (`_daw-lab/perf-audit` RonePerfHost, window open, nothing playing, WebView2 % of one core): default sound 55 -> 3,
  LD -LIRAN ASTRIX 61 -> 3, LD Liquid Acid 12 -> 3; playing 99 -> 60; two windows 19 -> 10. Causes:
  (1) four drawing loops asked for every screen frame (144/s on his screen) for ever -> KALI_PUMP: 4/s at rest,
  woken by any input / host note / sound / parameter, 60/s max while busy; (2) 24 factory sounds rest on a
  constant DC offset after their FX (a shaper with f(0) != 0, -94 .. -39 dBFS, old engine too) that the meter and
  scope counted as sound -> peak around the resting value, scope counts movement (audio unchanged); (3) an ALL
  NOTES OFF left the page's notes held -> let go when the plugin reports no voice. Gate: `tests/resynth/
  idle_pump_check.py` PASS; finish_check + page_bank_check PASS. Waits for his test in FL.
  Still open: the DC itself is in the sound (inaudible, eats headroom) - removing it changes old presets' samples:
  his call.

- [ ] 1.12.2026 — MATCH ROUND: "כל מה שמפריד בינינו בשביל לגרום לזה להישמע ממש מדויק ותואם בפריסט ... שלא יהיה חסר לנו
  שום דבר" -> the factory bank made to SOUND like Serum 2, not only to carry its settings.
  -> BUILT in DEV 0.9.0.42 Windows (Kalifonic d2efc07, local, not pushed; Mac waits: the Mac was offline - run
  `python tools/dev_publish_mac.py --all`). Three rounds of workers, every law measured against Serum 2 in the lab
  REAPERs, every engine change only at the new hidden `engine_rev` 1 (old presets / projects: bit-identical, checked
  85/85 at the plugin's own float flags; translator v1 byte-identical). Built: Formant ONE/TWO (0.25 dB), Scream, the RMT
  ring filter, H18/H6 open top, HEQ6, driven combs, key-track ref; the volume-knob law (knob^2, held at 1); unison
  detune modes Super / Exp / Random + range; ASYM warps; stereo noise samples; LFO rate law, LFO point modulation by
  another LFO, LFO delay / rise, envelope-LFO end, arp notes run to their end; plate, flanger, FX-filter stereo + the
  voice-filter laws inside the FX filter, chorus start, downsample, new FX mod destinations (delay offsets / BW, chorus
  delays, reverb damp). The whole bank now uses v2 except 6 sounds where the old one scored higher (KKK, CHOIR GATE, SEE IN
  THE DARK, SIGNAL DETECTION, IDIOT MODE, WIREWORK); JOYRIDER V1 (the old one) sits at the end for the A/B.
  Against Serum's own renders (176 sounds, full sound): median 53.2 -> 60.4 %, mean 51.1 -> 59.9 (our own ceiling, random
  phase, 72.5); Echotronics mean 43.5 -> 57.5; voice only 54.8 -> 64.1 mean. Biggest: TROUBLEMAKER 1.6 -> 86,
  OOWAH 15 -> 88, GLISTENING OCEAN 43 -> 85, ROUGH NIGHT 39 -> 79, PUT ON RUN 36 -> 58, CHOIR OZORA 58 -> 69.
  Still open: SNH1 / Reverb1 FX-filter types (one sound each), synced-delay TIME slot law, Serum's alternate L/R unison
  pan at width 100, RM carrier at knob 1, Sub octave 3. Waits for his ear (A/B folder: Serum / old / new per sound).
- [ ] 30.11.2026 — "עכשיו יש פי 10 יותר כלים להעתיק אותם ... תשאיר את הגרסה שכבר עשית, ותיצור לי גרסה חדשה עם היכולות
  החדשות. ואני אבדוק את ההבדל ביניהם" -> one ARP / SEQ sound translated again with the new engine, beside the shipped one.
  -> BUILT in DEV 0.9.0.41 (Kalifonic 2275a16): the translator's v2 carries Serum's mod-row CURVE / OUTPUT / AUX CURVE /
  AUX INVERT (measured in the lab: our curve law is Serum's, 1:1) and 64 slots. "JOYRIDER V2" sits at the end of the
  bank beside JOYRIDER (SEQ). Against Serum's own render: 44.2 % -> 49.2 % (short notes 46 -> 62); the old one plays
  osc A's pitch moved by MACRO 3, Serum and V2 do not. Other SQ sounds: Clappenhaus +2.6, the rest unchanged.
  Waits for his ear: if V2 wins, v2 goes over the whole bank (each sound kept where v2 is not better).
- [ ] 30.11.2026 — SERUM 2 PARITY: "אני רוצה שתעשה הכל מהכל. תחזור אליי רק שהכל מוכן ... אני רוצה להיות פלאגין שלא נופל מהסרום 2
  בהגדרות שלו" (after the gap research of the same day: the engine held far more than the page showed; QUALITY, bend range
  and A4 never reached the plugin; missing: sample / granular / multisample / spectral oscs, a noise library, a table
  library + editor, aftertouch / MPE, mod curves, freq shifter, convolve, splitters, a mixer, microtuning).
  -> BUILT in DEV 0.9.0.40 (Kalifonic 6caceb8 .. 62432c1, six local commits, not pushed): QUALITY ECO / HIGH 2x / ULTRA 4x
  for real (voices, distortion, master clip); bend range up / down, A4, transpose, Scala + MTS-ESP; poly up to 32 + steal;
  aftertouch, poly AT, MPE (X / Y / Z, release velocity); MOD MATRIX window with 64 slots (aux source, curve, bipolar,
  bypass, 49+ sources, 244 destinations incl. SPLIT FX units); filter 2 + all ~104 types; 25 warps x 2; ENV 4 + HOLD (a
  handle on the envelope screen); 8 LFOs; unison blend / width / stack; SUB | NOISE switch with a 96+ sound noise
  library drawn as its real wave + own WAVs; osc modes SAMPLE (markers, loop, slices) / GRANULAR / MULTISAMPLE (SFZ zone
  map) / SPECTRAL; TABLE LIBRARY (180 tables, 13 groups) + WAVETABLE EDITOR (draw, formula, harmonics, process); FX
  FREQ SHIFT, CONVOLVE (17 own IRs + user IRs), SPLITTER L/H, L/M/H, M/S with a chain per band, PLATE, BASIN, UTILITY;
  BUS 1 / BUS 2 racks + MIXER view; CC 120 / 121 / 123. All content is generated by our own code (nothing of Serum's).
  Gates: old presets 85/85 bit-identical, kalitests / fx2 / noise / sampler / tablelib all pass, finish_check + 10 page
  checks pass. CPU: psy bass 0.39 % of a core (budget 0.7), poly 8 x 2 x 16 about 7.3-7.8 % (was ~7.0).
  Known: FX TYPE 12 -> 18 entries and mod destinations 199 -> 244 shift old DAW automation lanes on those two choice
  params; user IRs / samples / edited tables live in the project state, not in page presets; MULTI has no playhead on the
  zone map; the grain display is a picture of the settings, not the engine's grains. Release notes: Kalifonic/docs/parity-notes.md.
- [ ] 29.11.2026 (12) — wavetable: "אני עדיין רואה את האוסילטור הישן ... לא את מה שהבאת לי חדש בהדמיה" (DEV 0.9.0.34 had B, identical to the
  mockup's B - too close to the old one at frame 1). Shown A / B / C / D side by side on HOLLOW; HE PICKED D (LIT SURFACE).
  -> BUILT in DEV 0.9.0.35: the 9 frames joined into one solid skin, lit by height and slope (peaks in the accent, valleys
  dark), the sounding frame a bright line across it; an LFO on the position still moves it. Checked in both themes.
- [ ] 29.11.2026 (13) — "במצב דארק רואים את האור של הכפתור הדלקה, כאילו הוא נחתך, ה-GLOW שלו" -> the power key's green glow is cut
  square in the dark theme (an ancestor clips it).
  -> FIXED in DEV 0.9.0.35: the display head (`.dhead`, overflow hidden for long names) had the key on its very left edge; it
  now has 10 px of room around it, taken back by a negative margin - all 43 parts of the heads and displays stay to the pixel.
- [ ] 29.11.2026 (14) — "לדעתי 2 LFO זה זול מדי. צריך להיות פה לפחות 6" -> LFO 1-6 (engine params, mod sources, the tabs, presets /
  factory sounds keep LFO 1-2). Engine work - after he says he is done with notes.
  -> BUILT in DEV 0.9.0.36 (Kalifonic 48bc2cb): tabs LFO 1-6 (a used one is underlined), LFO 3-6 are mod sources on every
  knob (engine sources 8, 9, 21, 22 - the engine already had 8), factory sounds' LFO 5-6 now drawn too; an LFO that moves
  nothing goes out as the plugin's default. The head row keeps its size (checked: no overlap with TRIG / ENV / FREE).
- [ ] 29.11.2026 (15) — ARP: "כשאני לוחץ על כמה טבים ביחד, זה כאילו יעשה לי תיאור של ארפ ביניהם ... ככה זה בסרום 2 ... אבל אצלנו
  יש את הכתיבה הזאת, אז תראה איך זה אמור להשתלב נכון" -> with ARP on, a held chord should be walked (up / down / up-down / order
  played ...), as in Serum 2. Today the ARP page is a written pattern (a piano roll, its notes relative to the key). Design how
  both live together: e.g. the pattern's rows = the held notes in order (row 1 = lowest held, ...), or a "CHORD" mode beside the
  written one. Mockup first.
  -> MOCKUP READY (29.11), waits for his pick: `Kalifonic/ui-dev/mockup-arp15/` (gitignored, preview port 8872). A = the
  FOLLOW button gets CHORD: the roll's rows become the held keys (1 = lowest, 2, 3 ...; past the last = an octave up), so the
  written pattern IS the walk - plus CHORD WALK patterns (UP, DOWN, UP-DOWN, UP 2 OCT, THUMB, CONVERGE, CHORD 1/8, BROKEN
  1/16). B = a classic MODE strip (WRITTEN / UP / DOWN / UP-DOWN / ORDER / RANDOM / CHORD) above the library. Recommended A
  (no new head button, the writing stays the heart). The engine already plays it (pattern `keyed` + `wrap`).
  -> HE PICKED A (29.11). BUILT in DEV 0.9.0.37 (Kalifonic d77753e): FOLLOW = ALL / BASS / SCALE / CHORD; in CHORD the rows
  are the held keys (1 C4, 2 E4 ... 1↑ C5), KEY / OCT / SCALE / SNAP dimmed, the CHORD WALK group first in the list (a walk
  turns CHORD on, any other pattern off); the bridge sends the keyed pattern, 12 semitones a round; the plugin tells the page
  the keys held (arpKeys). Checked: kalitests 13e + notes_2911_check (15) on the standalone. Not yet heard by him in FL.
- [ ] 29.11.2026 (16) — "כל הפריסטים שמבולגנים בשם, תסדר את זה ... יש מלא סתם שמות ארוכים" (e.g. PLUCK "ARP - SFM_VS_KEYS_RISING_FILTER_V...")
  -> every factory sound gets a short clean name (no prefixes, underscores, pack codes, version tags); unique; the same in the
  bank, the browser and the preset files.
  -> BUILT in DEV 0.9.0.36 (Kalifonic 48bc2cb): all 176 factory sounds show a short clean name (`tests/serum_bank/bank_names.py`;
  the packs' table in `names.local.json`, not in the repo), at most 30 letters, each once; a sound keeps its file name as `src`.

- [ ] 29.11.2026 (3) — "אני לא אוהב באוסילטור את התצוגה של ה-Wave Table ... משהו שם קצת מגעיל בפייד של הדברים. זה אמור להיות טיפה יותר חי, יותר יפה ... לעצב את זה מחדש"
  -> the OSC display's 3-D stack of frames behind the main wave (the faded grid going back). A redesign: mockup with directions first.
  MOCKUP 29.11 (the real page + `Kalifonic/ui-dev/mockup-2911/mock.js`; `make.py` -> kalifonic-mockup-2911.html, launch.json
  `kalifonic-mockup-2911`, port 8871): A today / B SOLID LAYERS (one crisp line per frame, the front ones hide the back ones, no
  fading) / C BIG WAVE + FRAMES (the sounding frame large and flat, all nine small in a strip, a click goes there) / D LIT SURFACE
  (the table as one solid skin, peaks lit). B-D also draw the frame as it sounds while an LFO moves the position (today it stands
  still). Waits for his pick.
  -> HE PICKED B (29.11). BUILT in DEV 0.9.0.34 (Kalifonic 845b78d): the 9 frames as solid layers, one crisp line each, the front
  ones hide the back ones (filled with the display's own --display gradient, so the light theme holds too); the frames by the
  position lit, the sounding frame on top in the accent; an LFO on the position moves the live frame while a note sounds.
- [ ] 29.11.2026 (4) — "כפתור שמכבה את כל האפקטים במכה" -> a one-click bypass of the whole FX rack (click again = back as it was). None exists today.
- [ ] 29.11.2026 (5) — "צד שני עם העכבר פותח לי את זה, זה לא צריך לקרות" -> a right click where the page has no menu of its own opens the WebView's
  browser menu (Back, Refresh Ctrl+R, Save as, Print). Never show it; Ctrl+R / F5 must not reload the page. The page's own right-click uses stay.
  -> FIXED 29.11 (DEV 0.9.0.33): the page takes the context menu everywhere; F5 / F3 / F7, Ctrl+R/P/S/F/G/U/O/N/W/J/H/D/L and Alt+arrows
  stay in the page. Gate: `tests/serum_bank/notes_2911_check.py`.
- [ ] 29.11.2026 (6) — "שיהיה לי אפשרות לפתוח תפריט ולבחור בעצמי. קשה קצת עם החצים כל פעם" -> ARP SCALE (and KEY): a click on the name opens
  the full list; the arrows stay for one step.
  -> FIXED 29.11 (DEV 0.9.0.33): a click on SCALE's name lists all 10 scales, on KEY's the 12 keys (4 columns); a pick moves the notes
  as the arrows do. Esc / a click outside closes it. Gate in notes_2911_check.py.
- [ ] 29.11.2026 (7) — "קצת ארוך להגיע לדף של הארפ ואז לכבות אותו ... אותו דבר לגבי ה-FX. שאני אוכל לשלוט בכל הדברים, גם מהדף הרגיל" -> ARP / FX
  (and CLIP) on / off from the SYNTH page, done smartly. Idea: the dot by each page tab becomes its switch (dot = on / off, name = the page);
  FX's dot = note 4. Mockup first.
  MOCKUP 29.11 (same page as note 3), notes 4 + 7 together: B THE DOT IS THE SWITCH (ARP on / off, FX = every effect off at once and
  back exactly as it was, CLIP play / stop; the word still opens the page) / C A STRIP OF THREE under the tabs (ARP + its pattern,
  FX on / all, CLIP). Both add BYPASS ALL to the FX rack's head. Checked on the page: ARP turned on without leaving SYNTH; FX
  [1,0,1,1,1] -> all off -> [1,0,1,1,1]. Waits for his pick.
  -> HE PICKED B (29.11), with: "don't make a mess of the plugin's look - in your example UNDO / REDO ran over things". BUILT in
  DEV 0.9.0.34 (Kalifonic 845b78d): NO new dot - the dot already in each tab's left corner is the switch (ARP on / off, CLIP
  play / stop, FX every effect off and again back exactly; a changed rack is not restored); the page stays. The head is the same
  to the pixel (SYNTH 64, ARP / CLIP / FX 56, the tabs 1.7 px after REDO as before; checked at 960, 1100, 1280 and 1600 wide).
  BYPASS ALL in the FX rack head (its row keeps the hint's height: the rack and the FINAL EQ do not move). Leaving the CLIP page no
  longer stops the clip. Gates added to notes_2911_check.py; all page checks PASS. Waits for his FL check.
- [ ] 29.11.2026 (8) — "לחצתי על init, זה לא באמת עושה init" -> INIT PRESET (menu page) leaves parts of the sound before it. Find what stays; INIT clears all.
  -> FIXED 29.11 (DEV 0.9.0.33). Cause (his FL page-errors.log): INIT built its sound with `factoryState(0, 0)`, which throws in
  `factoryArp` (no LIB[0][0]) - nothing was loaded and the last sound stayed. Now `initState()`: OSC A only (PSY SAW), filter open,
  plain envelopes, no mods / effects / macros / factory values / pattern; the plugin holds the same. Gate in notes_2911_check.py.
- [ ] 29.11.2026 (9) — "יש כאלה שהם ממש חלשים יותר, ויש כאלה גבוהים ... צריכים להיות זהים בווליום ... לא בדינמיות, אלא בווליום, בצליל הראשוני"
  -> the factory sounds came over at Serum's own levels, which differ. Measure each on one note and store a fixed level trim in the bank
  (built in, not a button); dynamics untouched.
  -> FIXED 29.11 (DEV 0.9.0.33): `tests/serum_bank/bank_level.py` renders each of the 176 sounds on one held note (BASS on C2, the rest
  C3) and measures the loudest 400 ms of its first 2 s (BS.1770): they spread over 37 LU (-40.4 .. -3.3 LUFS). Each sound's MASTER
  now brings it to the bank's median, -16.1 LUFS (`levels.local.json`, not in the repo; `make_bank.py` writes it in; run it again
  when the translator changes a sound's level). A sound that rises later is held so its loudest moment is at most 6 LU over.
  Four reach MASTER's +6 dB end and stay quieter: LAYER MID_BASS_PARADISE, PL PLUCK_REFLECTIONS, FX CREEPY CRAWLER, PL FUTURE RETRO.
  Found on the way (OPEN): PL FUTURE RETRO is 28 dB and FX CREEPY CRAWLER 10 dB quieter than Serum's own render - their
  translation is wrong, not their level. Most of the spread is Serum's own (the others match Serum's render within ~2 dB).
- [ ] 29.11.2026 (10) — "הפתיחת סאמפל בשביל אנלייז צריך להיות בכל דף ... כשאני מושך סאמפל ... שיפתח לי גם ריבוע של אנלייז או אקזקט" -> a sample dropped
  on any page (ARP, CLIP, FX, menu) opens the ANALYSIS / EXACT COPY choice; today only the core hexagon on SYNTH takes it.
  Trap: the drop overlay once ate other windows' clicks (8.11) - it may exist only while a file is dragged over the page.
  -> FIXED 29.11 (DEV 0.9.0.33): a file dragged over any page but SYNTH shows EXACT COPY / ANALYSIS in the middle (only while a file is
  over the window: shown on dragenter, gone on drop / dragleave / dragend); on SYNTH the toast still says drop it on the core.
  Gate in notes_2911_check.py (a drop on ANALYSIS from the ARP page analyses and shows the card).
- [ ] 29.11.2026 (11) — "one shot של בס, הוא יצר לי אותו עם ריברב כזה ... הוא רושם פה 100%, משהו שם לא קורה נכון"
  -> `D:\Sampels\All In One Sampels\Jilax Sample Pack Vol. 2\Bass\Bass Multisamples\Prog Bass\F 3.wav` (one bass note, 1.7 s) came back as
  "6 NOTES · 4 WITH A PITCH + 2 HITS / CHORDS" in the CLIP, OSC A = the sample's own sound in 6 zones, FX "in the sound"; his render
  `D:\FL STUDIO DATA\FL Studio\Audio\Rendered\Pattern 1 (consolidated)_18.wav` (1.5 s) has a reverb-like tail. SOUNDS LIKE IT said 100 %.
  One note must stay one note, and the score must not say 100 % for this.
  -> FIXED 29.11 (DEV 0.9.0.33 Windows + Mac, Kalifonic 83d1d4d with notes 5, 6, 8, 9, 10): the "reverb" was the note cut into 6 zones that each key press plays in turn (the round-robin of zones
  on one key): a 50 ms attack, slices of 2 cycles. The note cutter (`KaliModel.h onsetsOf`) now knows a LOW NOTE (under 100 Hz, its
  first three harmonics hold its power - `lowBodyShare`; a chord's common period reads low and clear too but holds none) and for it:
  levels over whole cycles, a pitch step read over 80 ms (an octave slip is not a note), the first 150 ms are its attack, the same
  pitch before / after = the same note; a note's release is not a new note. F 3.wav = 1 note, 1 zone; the 60 Jilax bass multisamples
  27 -> 60 of 60 one zone; the 142-sample journey: 21 fewer cuts (one-shots, kicks, held basses), none more, its arps unchanged;
  `plugin_model_check.py --n 40`: 40 / 40 at 95 % or more (median 100). The 100 %: SOUNDS LIKE IT replays all zones in order, so it
  is 100 % by itself - with one zone it is now true; how the card should score key play is not changed (open).
- [ ] 29.11.2026 (1) — "כשלחצתי על דיס, זה יצר לי כתיבה חדשה בארפ, ועדיין מנגן לי את הישן" (ACID - FSS_SPTEV3_DRIVE_RUNNER_TWO, his FL)
  -> FIXED 29.11, DEV 0.9.0.32 Windows (Kalifonic dbe5845; Mac was off): a factory sound with its own pattern sent that pattern to the plugin until the page's pattern was
  marked EDITED; DICE and a pattern picked from the list clear that mark, so the plugin kept the old one (reproduced: 8 notes / 32
  steps sent after every DICE). Now a rolled or picked pattern is the page's own (`S.arp.mine`, bridge.js) and goes out at once;
  loading a sound with its own pattern again plays that pattern. Gates in `tests/serum_bank/arp_page_check.py`.
- [ ] 29.11.2026 (2) — "כל הפלאגין תקוע ויזואלית. גם שאני משנה את הסוסטיין והריליס, כלום לא זז. אבל כן משתנה בסאונד" (same FL session,
  right after the DICE; the piano froze with A3 lit)
  -> Cause NOT proven: the page in his FL was alive (about 14 % of a core) but drew nothing; the DICE alone does not do it on the
  standalone (no error, the loop runs). Two candidates: one error killed both drawing loops (the displays' `frame` and the knobs'
  `tick` asked for their next frame only on their last line), or the WebView stopped presenting. Done 29.11 (DEV 0.9.0.32): both
  loops ask for the next frame first and run every display / knob under its own guard; every page error, a 3 s stop of the screen
  frames while the page says it is visible, and a click on a page the browser calls hidden are written to
  `%APPDATA%\KALIFONIC\page-errors.log`. Next time it freezes: read that file.
  The log caught a real one on its first run: the knobs' live LFO marker read `S.lfo[i].pts` of an LFO the page does not hold
  (a factory sound's LFO 3 / 4 left raw = null slot) while a note sounds - in the old build that error stops the whole `frame`
  loop for good. 12 factory sounds draw such a mod (PL HANG SINGLE, SQ GLASSWORKS, LD BANSI FOREVER, PD KATHMANDU ...;
  DRIVE_RUNNER_TWO is not one), so it is the likely cause if one of them was played earlier in that FL session - not proven.
  Fixed 29.11: `lfoPts` / `lfoValue` read a missing LFO as a flat line.

- [ ] 26.11.2026 (5) — "מה קוראים... זה אמור להיות משהו חכם... כל המקרואים צריכים להיות אפקטים מחושבים... לוחץ פעמיים על אחד מהמקרואים... יפתח לי כמו חלון גדול של מקרו... הם לא נוגעים בפלאגין הקיים... כמו פלאגין אפקט חיצוני שפתחתי אחרי הסינטי... סלוטים... כפתור של דיס... לשמור אותם בעצמך"
  -> PUNCH / DIRT / SPACE / MOVE become designed effect chains AFTER the synth (never its parameters): double-click opens the macro's window (its effects, each with a from -> to range over the macro's turn, reorder, + ADD EFFECT), DICE rolls a new chain, SAVE AS MY MACRO keeps your own. Mockup 26.11 (board 2): https://claude.ai/artifact/KVhDoELrLTXwtVa2SZ6aAw - waits for his OK. Open question in it: his "smear" example as an external effect (granular freeze, keeps his rule) vs touching decay / release.
- [ ] 26.11.2026 (4) — "ב-FX לא כל כך אהבתי את העניין של הריברב... זה לא מובן... נראה כמו עיצוב זול" -> the reverb unit's display (a straight falling line over random stems). Mockup 26.11 (board 1, same link): A THE TAIL (recommended), B SPECTRAL DECAY, C THE ROOM - waits for his pick.
- [ ] 26.11.2026 (1 + 6) — "כל פריסט שאני מדבר עליו אמור להיות מועתק בפרמטר שלו. אם התנועה נוצרת בגלל שיש LFO על הקאט-אוף, אז גם אצלנו צריך להיות LFO על הקאט-אוף באותו מידה" (LD - INIT ARP FOR FILTERVERSE: Serum's LFO 1 -> cutoff, ours played it from raw values and the page showed MODS 0 and a default sine); "SQ Singular Rarity... אין לי אותו גם בקליפ ולא בארפ. אני רוצה לשנות טיפה את המלודיה" (Serum holds one key, LFO 1 draws the rhythm on a closed filter).
  -> BUILT 26.11, local (DEV pending): bridge.js `factoryMods` draws a factory sound's LFO 1-4 (shape, rate, mode, unipolar, smooth) and every slot the page can hold as page mods (1208 mods in 171 of 176 sounds, 335 LFOs); the engine gets the same slots (checked as a set, `mods_page_check.py`). Kept raw, not yet on the page: 1023 slots (LFO 5-8, ENV 4, a second source, bipolar, destinations with no knob - e.g. pitch A/B, FX aux 2/3, matrix-only targets). Translator: a rhythm on a CLOSED FILTER now plays from the ARP (the loop stays drawn, its rises are the pattern's notes, pattern `hold`): SQ Singular Rarity (66.7 -> 66.0 %), SQ Clappenhaus, PL Le Fatboy, PD Destitution City, FX Reese - each within 1.5 points. Riding notes on a LEVEL loop came out ~10 dB low (Wind_Whisper 86 -> 16) - not used, open.
- [ ] 26.11.2026 (2) — "ברגע שמנוגן הארפ, יהיה לי כמו פס רץ שמראה לי מתי זה מתנגן" -> BUILT 26.11 (DEV pending): the engine reports the pattern's step (`patPosition`), the editor sends `arpPos`, the roll draws a line through the notes and the velocity lane and lights the sounding step.
- [ ] 26.11.2026 (3) — "כשאני מנגן יורד ל-G, אז רק ה-A... הבסיס, ירד ל-G, והשאר יישארו באותו ארפ שכתבתי" -> BUILT 26.11 (DEV pending): FOLLOW button on the ARP row: MOVE ALL (as before) / MOVE BASS (only the pattern's lowest note follows the key, the rest sound where the roll draws them) / IN SCALE (every note moves by the scale's steps). Gate 29. He picks which one he keeps.

- [ ] 15.11.2026 (round 3, ANALYSIS on melodies and tonal phrases - the goal is NOT reached) — "אני רוצה שתאמן את עצמך. יותר על דברים שהם מלודיות וצלילים. כדי שתהיה יותר טוב ותקין באנלייז. זה כרגע טוב, אבל יש פספוסים וזה לא מספיק טוב. הפספוסים, אנחנו צריכים להגיע לכמעט 90% מהסריקה של תאימות." + "אני מתכוון להצליל שישמע אותו דבר."
  Where it stands after DEV 0.9.0.10 (his Equinox pack, read-only; the card's SOUNDS LIKE IT, now weighted by loudness): bass one-shots 25 of 25 at 90 % or more (mean 96); hook_fx 51 sounds: mean 31 %, none over 67 %; synth_one_shots (13-20 s phrases): mostly 5-45 %. What these are: phrases of several notes, often chords, under a long ping-pong echo - not one voice. What fails, by measurement: (1) chords are read as ONE low note whose harmonics are the chord (dreamer_C#: C#2 for a C#4 / F4 / D#5 chord), so the notes written on the CLIP are wrong; octave jumps (galactic_F#: 107, 103); (2) a searched "knobs" voice stands 5-8 dB from such a sound whatever the knobs; (3) the echo tail - DONE in DEV 0.9.0.12 (FEEDBACK to 0.97, see Done): on ten hooks the level difference over the whole file fell from 24 dB to 7.4 dB; the whole hook folder was not scored again after it. What helped and is in: a line whose notes are harmonics of one tone is read on that tone ("series": eternal_D 7.4 -> 2.4 dB, alien_A 34 -> 64 %), guarded - kept only where closer than the notes reading. Next steps (not started): several notes at once (a chord as its own notes: the CLIP is already polyphonic), a per-note table for struck phrases, a truth set (known phrases rendered through the factory sounds, analysed, the notes compared) so the note reading is scored against an answer and not against a file name. The file-name key is not a fair score for a phrase (29 of 51 "agree").
- [ ] 15.11.2026 (round 3, the factory bank - his ears) — the 68 sounds were finished in DEV 0.9.0.10 against the density of "[Infinite Structures]" (see Done). Waiting: his verdict, and the answer to "which presets of that pack do you love most" (asked, not answered) - with names, the next pass copies their MOVES (what moves what, how fast), not their numbers.
- [ ] 15.11.2026 (left from the round above, mine) — not yet looked at closely after the finish pass and the new knobs: the FX drawer, the piano view, the three-oscillator layout. The SPUN knob's light theme (brushed silver) is a design he has not approved. Not heard / seen in a DAW yet: the motion's smoothness in FL, the sample's notes on the ARP (limits: 8 s, one note at a time, a wet arp whose patch is a held note's cycle gets no pattern; EDIT AS NOTES was never run on a real sample).
  (DEV 0.9.0.9 (15.11.2026): the FX drawer is now the FX page and was looked at, dark and light; the SYNTH page in the light theme too. Still not looked at closely: the ARP and CLIP pages in the light theme, the key family at 4x.)
- [ ] 15.11.2026 (clean-up the knob kit lists, same writer as the page) — `tools/build_ui.py` still inlines the four old `knobs/*.webp` (about 90 KB of base64) and the src keeps the old knob parts (`.b-kbody/.b-kface/.b-kgloss/.b-kdot/.b-kin`, the svg in `addKnob`, the three.js module scripts, `--knob-*`). The manual's screenshots show the old knob: re-shoot before a release.
- [ ] 29.11.2026 (17) — FACELIFT (his words: "מתיחת פנים ... שאנשים יראו אותו, ייפול להם הלסת"; the fixes paused for it).
  MOCKUP on the real page (its own Web Audio engine plays): `docs/mockups/kalifonic-facelift/` (`make.py` = ui-src page +
  facelift.css/js, read only; no bank), artifact https://claude.ai/artifact/FQUsSm1cnGQ2d1NHFZFDa9, local preview
  `kalifonic-facelift` (8873). Ten switches, before / after: 1 glass screens (metal lip, reflection, light on the plate
  with the level) · 2 metal + one light (engraved band titles, cross-head screws) · 3 one ink in the screens (the light
  theme's violet keys / lavender words -> the screens' navy) · 4 the core = lit metal prism, at rest OSC A's wave breathing,
  spectrum + halo while it sounds · 5 a colour per source (ENV 1/2/3 own violets, the LFO line in its LFO's colour, the mod
  range ring in the source's colour) · 6 "MOVES" chips beside the ENV / LFO knobs (hover lights the knob, drag / wheel =
  depth, dbl-click = off, empty chip = drag source) · 7 + OSC to the SOURCES title row, the power key carries the letter,
  table names get the width · 8 the main knob of each module dark in a pocket (light chassis) · 9 the preset name on its
  own small screen + a clip lamp by OUT · 10 power-on (screens light in turn, knobs sweep to their values).
  Research basis: Pigments 6/7, Phase Plant, Serum 2, Vital, Synplant 2, Current, Twin 3 reviews.
  HIS PICK 29.11: "את כל העשרה" -> BUILT the same day in DEV 0.9.0.38 (Kalifonic 504bf88, local; Windows only - the Mac
  was off: `python dev_publish_mac.py --all` when it is on). The page carries the mockup's code: an early script after
  `<meta charset>` puts the ten `fl-*` classes on `<html>` (taking one off = that part's old look), `<style id="facelift-css">`
  + `<script id="facelift-js">` at the end of `kalifonic.src.html`, 3 patches in `knobkit.js` (HERO palette, the range ring
  in the source's colour) and 3 in the page (SRC_COL per ENV, FLBOOT sweep, the dark main knob). CPU: the core at rest
  redraws 30 times a second (halo + body are cached layers), the light under the screens moves in 5 % steps, the tabs /
  MOVES chips / room refresh every 120 ms. finish_check PASS (0 findings) + notes_2911 / arp_page / macros_page /
  mods_page / page_bank checks PASS. Not yet seen by him in FL.

## Done

- [x] 29.11.2026 (18) — "חסר לי רמת גימור בקטעים האלה. עם הכפתורים, כאילו הכפתור יוצא מבחוץ" (screens' keys: LFO 1-6, ENV 1-3,
  1/16..LAST) -> the chosen key's coloured ring (facelift 5) sits outside the key: it must sit inside, cut to the key.
- [x] 29.11.2026 (19) — "שכל הכפתור על envelope יהיה הנפשה כזה, כאילו הוא עובר ימינה שמאלה" -> the lit ENV key slides to the
  chosen ENV (an animated highlight under the keys).
- [x] 29.11.2026 (20) — "וגם ב-LFO, כאילו הוא קופץ כזה יפה" -> the chosen LFO key pops (a short spring) when picked.
- [x] 29.11.2026 (21) — "באפקסים לעשות כל אפקט בעצם בצבע אחר, שיהיה לו את הצבע שלו" -> FX page: each unit its own colour (its
  screen's line, the light under it, its knobs' rings, its power key).
- [x] 29.11.2026 (22) — "כל הפסים האלה המקווקבים פה מבלגנים לי גם את העין ... לא צריך אותם בגדול" (ENV screen) -> drop most dashed
  lines (grid, the dashed shadow curves); keep the envelope and the sound. Also seen there: a point over "FREE · LIVE VOICE",
  the readout order A R D S.
- [x] 29.11.2026 (23) — "פה הכפתור העיגול בורח כזה" ("LFO 1 MOVES" title) -> the dot stands off the letters' line: centre it.
- [x] 29.11.2026 (24) — "שאני משחק עם הכפתור של הפיץ', כאילו כל הממשק של הפיאנו רועד" -> moving PITCH shakes the bottom strip: find
  what changes size and lock it.
  -> (18-24) ALL BUILT 29.11 in DEV 0.9.0.39 (Kalifonic 4a24230, local; Windows - the Mac was off). Each a class on <html>
  (fl-keys, fl-fxcol) or a page change; the PITCH column was 34 -> 43 px with "+1.23 st" (now fixed at 34). finish_check +
  the five page checks PASS. Not yet seen by him in FL.

- [x] **Delay: FEEDBACK top 0.9 -> 0.97 (an analysed hook's echoes died too soon)** - asked by me in the round-3 report, 15.11.2026.
  Liran: "כן, להעלות".
  **DEV 0.9.0.12 (15.11.2026):** the knob's law is `0.9 k + 0.07 k^8` (page `delayFb`, bridge, analysis `delayFb` /
  `delayKnobOf`; the engine already took 0.98): under 60 % of the knob nothing moves (less than 0.002), so every
  preset and saved sound plays as before; 90 % -> 0.84, 95 % -> 0.90, 100 % -> 0.97. The analysis: a tail the delay
  "cannot hold" now starts at 0.97, and the echoes are held to the WHOLE file's fall (it reads only the first 8 s:
  alien_A sounds 27 s and was held to 8). alien_A: FEEDBACK 0.96, the difference over the whole file 27.6 -> 6.6 dB;
  ten hooks: 24 -> 7.4 dB. Its SOUNDS LIKE IT reads 54 % (was 64 %): it is now heard against all 8 s with the
  echoes, before against the first 1.9 s - not comparable. Known and left: the sample's echoes stay almost level and
  fade at the file's end, the patch's fall evenly to the same end (his round-2 rule: a one-shot must not ring past
  the sample). A held chord with FEEDBACK at the top builds up more than before (the limiter is behind it).
  Gates passed on the build: kalitests, clip_fuzz, pages_check, plugin_analysis_check, drop_params_check. Not heard.
  (0.9.0.11 is the same build: its "what's new" text missed this line.)
- [x] **CLIP: PLAY stopped answering after playing around** - DEV 0.9.0.9, 15.11.2026 (round 3).
  Liran: "לאחר ששיחקתי טיפה עם הדברים, לחצתי פליי, כבר הכפתור לא עובד, זה נתקע כל הקטע של קליפ."
  -> Cause (found with a real mouse on the standalone, never with a scripted click): the hidden FX page kept
  `pointer-events: auto` on its units and is last in the markup, so it took the mouse over the ARP and CLIP pages
  (1353 of 1470 probe points) and part of SYNTH (207 of 1505). The key was never clicked.
  **DEV 0.9.0.10 (15.11.2026):** a hidden page takes no mouse (`.page:not(.on) *{pointer-events:none!important}`);
  the clip player rewritten (keeps its place when GRID / STEPS change, LOOP off ends at the end of the pass, a late
  tick skips, a held key is let go before it starts again, a drag ends when the button is up, a shorter STEPS keeps
  the notes). Gate in the repo: `python tests/resynth/clip_fuzz.py [seed] [rounds]` - a real mouse, first that what
  the mouse meets belongs to the page shown (2279 points per page, 0 on another page), then random moves; seeds 3
  and 7 pass. Not checked: inside FL (the standalone only).
- [x] **ANALYSIS: the photonpulse bass must come out exact** - DEV 0.9.0.9, 15.11.2026 (round 3).
  Liran: "לדוגמה, קח את הבאס הזה עכשיו, אני רוצה שהוא יהיה מדויק. בדיוק כמו הסאמפל. כי כרגע הוא לא יוצא דומה."
  Sample (read-only): `...\one_shots\bass_synth_one_shots\ZEN_EQUI_bass_synth_one_shot_photonpulse_A#.wav`.
  -> What was wrong: a 116 Hz bass's level over 2 ms moved with every cycle, so each cycle read as a struck note:
  two 59 ms notes, 7 clip notes, 0.17 s long. And a searched voice cannot reach a sound like that (1.5 dB at best).
  **DEV 0.9.0.10 (15.11.2026):** low notes are levelled over their own period; one note is now read along itself
  (method `note`): its own cycles become the wavetable's frames (left and right apart on OSC A / B, a side that
  starts late on its own grid and oscillator phase), LFO 4 (and 3) walk them in time, its own bend on LFO 2, 10 ms
  release when the file ends while it sounds; taken only when closer than the searched voice. photonpulse: A#2,
  0.415 s, attack 7.6 ms as the sample's, the waveform follows the sample at 0.995 in both channels, 0.27 dB by
  ear-weighted level (the searched voice alone: 2.2). The whole bass folder: 25 of 25 at 90 % or more (mean 96,
  lowest 91), the note right on 25 of 25. Through the real VST3 (pedalboard): the same sound as the bench (0.00 dB),
  the saved state plays the same; through the standalone's page: 0 parameters differ
  (`tests/resynth/drop_params_check.py`). The card's SOUNDS LIKE IT is now weighted by loudness: stricter - the old
  numbers are not comparable. Not heard by anyone; not tried in FL. A/B files for his ears:
  `Kalifonic/tests/resynth/out/r3-listen` (git-ignored).
- [x] **ANALYSIS: alien_A sounds less "electric" than the sample** - DEV 0.9.0.9, 15.11.2026 (round 3).
  Liran: "הקובץ הזה נשמע יותר חשמלי, הוא זיהה אותו, כתב את התווים נכון, אבל במקור הוא נשמע יותר חשמלי כזה, ואצלנו לא.
  תראה, אם יש פרמטרים או אפקטים או אוסילטורים או כל דבר אחר שחסר לנו בתוך הפלאגין בשביל להגיע לצבע הזה."
  -> The answer: nothing is missing in the engine; the analysis threw the colour away. The "notes" G5, E4, E5 are
  the 7th, 3rd and 6th harmonics of ONE tone, A2 = 110 Hz (the A of the file's name): one held key whose colour
  jumps from harmonic to harmonic (a hard-synced oscillator / a formant sweep). Between each note's own harmonics
  the sample has 140 partials on the 110 Hz grid, the strongest 24 dB under the note - that buzz is the "electric".
  Read as three notes of one wave, the patch had none of them (-49 dB), and its 1-2 kHz band stood 14-17 dB low.
  **DEV 0.9.0.10 (15.11.2026):** such a line is read on its tone (method `series`): the frames on the tone's own
  harmonics, one key held, no pitch line; kept only where it is closer than the notes reading (and never when one
  of the notes is the tone itself). A cut note's release is read on the cut, not on the echoes under it (543 ms ->
  77 ms). alien_A: 34 % -> 64 %; the first 0.6 s within 1-2 dB of the sample in every band. Still off: the echoes
  (the FEEDBACK cap, Open). By hand the same colour is OSC warp SYNC with the wave position moving. Not heard.
- [x] **Factory presets are still not there - the Serum pack as the bar** - DEV 0.9.0.9, 15.11.2026 (round 3).
  Liran: "לגבי פריסטים, זה עדיין לא שם. יש לי פריסטים ממש טובים בסרום, אני אשלח את התיקייה של זה."
  Reference (read-only, third-party: nothing copied): `Documents\Xfer\Serum 2 Presets\Presets\[Infinite Structures]`.
  -> Studied: its 104 presets were opened in Serum itself (the lab REAPER) and every knob read; counted against
  ours. The pack: two oscillators or more in 79 % (ours 22 %), a stack of 3 voices or more in 78 % (21 %), a sub
  or noise layer in 82 % (38 %), 6 effects per sound (3), 16 modulation slots (2; 7 with the macros); leads with
  FM from the sub and filter drive 61 %, pads with noise + delay + reverb on every one, plucks with a noise attack.
  **DEV 0.9.0.10 (15.11.2026):** every one of the 68 gets what its kind has there, per sound (`K_FIN` in
  `ui-src/kalifonic.src.html`): a second / third layer, stacks, a noise click or air, the note / velocity / wheel /
  chance / slow LFOs on the wave and the filter, a chain of 5-6 effects with an EQ before the glue; the psy basses
  keep one clean mono voice (wave opens with the pluck, a half-semitone tok, EQ). Now: two oscillators or more 87 %,
  sub / noise 87 %, 6 effects, 6-9 moves + the macros (13 of the 16 slots). Levels recalibrated (-3 dB peak), the
  zaps still fall, the basses stay mono with their fundamental. Not done: unison stacks on basses and zaps (35 %
  of all sounds have one; by kind that is right), LFO 3 / 4 (the page edits two). NOBODY HAS HEARD IT.
- [x] **Taller displays, a lower keyboard strip (SYNTH page proportions)** - DEV 0.9.0.8, 15.11.2026, with a
  screenshot of the whole SYNTH page (PSY LEAD).
  Liran: "מבחינת נראות, חשוב לי שיהיה יותר מקום לכל הוויזואלרים, באוסילטור, בפילטר, ב-LFO ובאנבלופ. הם כרגע צרים,
  אני רוצה אותם יותר גבוהים, שיהיה להם יותר אורך לגובה בעצם. הייתי יכול, כשאני מסתכל על זה, הייתי יכול להקטין את
  הפיאנו רול, הוא גדול מדי סתם. כל הסקשן למטה של הפיאנו רול, יחד עם כל הדברים שם, יכול להיות יותר צר, ולתת יותר
  מקום לכל הוויזואלרים שיהיו טיפה יותר רחבים, ויהיה כיף לראות אותם בעין ולשחק איתם ויהיה יותר גמישות. שים לב
  שהכל יהיה סימטרי כמובן, ותעבור על הכל כדי שזה יהיה כיף לראות את זה בעין."
  -> Meaning: the four kinds of display - oscillator wavetable, FILTER curve, ENV, LFO - are too low (in the shot
  about 110-140 px of a 937 px page); he wants them clearly TALLER (and a little roomier), so they are a pleasure
  to look at and easier to edit by hand (envelope points, LFO points, the filter dot). The height comes from the
  bottom strip ("piano roll" = the on-screen KEYBOARD with PITCH / MOD / OCTAVE / FX / GLIDE): it is about 150 px
  tall for no reason and can be much lower - the whole strip, with everything in it.
  **Rules he set:** everything stays SYMMETRIC (equal display heights within a row: OSC A = OSC B = SUB = FILTER;
  ENV = hexagon = LFO; equal gaps, knob rows on one line), and a full pass over the page so it is good to look at.
  **Where to look / what to decide:** the page's row heights in `ui-src/kalifonic.src.html` (SOURCES row,
  MODULATION row, keyboard strip); the keyboard at roughly half its height (keys still playable, the QWERTY
  letters still readable - or drop them to the white keys only); PITCH/MOD wheels and the OCTAVE/FX/GLIDE block
  shrink with it (GLIDE knob is missing there anyway - note 2); the yellow root key (note 6) must still read on a
  low keyboard. The freed height split between the two rows' displays; knobs stay the SPUN size. Check the
  3-oscillator layout, the piano view/clip view and the minimum window size (the corner-resize + aspect lock) -
  the canvases must redraw at the new size at 2x. Ties: FX leaves the bottom drawer for its own page (note 11),
  so the strip no longer has to host it; the FINAL EQ / filter LIVE SPECTRUM (note 10) gain from the height.
  A before/after screenshot of the real standalone, both themes, before he sees it in FL.
  **DEV 0.9.0.9 (15.11.2026):** the sources band is 296 px (the displays about 150 px high), the bottom strip is one row of 78 px (wheels, keys, voice keys, GLIDE, SPREAD, LEGATO), an oscillator's name stays on one line. Not checked by eye: the smallest window size, the page with three oscillators.
- [x] **Factory presets sound childish - rebuild the factory bank to the top level** - DEV 0.9.0.8, 15.11.2026.
  Liran: "אני שומע את הפריסיטים שלנו, ואני כאילו שומע שכל נשמע די ילדותי. אני לא שומע פריסיטים שמעיפים אותי. לעומת
  פריסיטים שיש לי בסרום, של הפסיכדליק וכל מיני דברים כאלה. אפילו זאפ, רשום פה זאפ, אבל אני לא שומע באמת זאפ. קריאה
  כזאת. קיצור, תעבור על העניין של הפריסטים, אני רוצה לראות שיש לנו באמת פקטורי פריסט ברמה גבוהה ביותר, שכל פריסט
  הוא בצבע."
  -> Meaning: the whole factory bank fails his ear test - nothing "blows him away" next to the psytrance banks he
  owns for Serum. Named example: a preset called ZAP does not sound like a zap (the name promises a sound the
  patch does not deliver). He wants every factory preset at the highest level; "כל פריסט הוא בצבע" - my reading:
  every single preset hits the mark (no fillers); to confirm with him if it matters (could also mean each preset
  has its own colour/character).
  **How to work it (after "סיימתי"):**
  1. Inventory: every factory preset (name, category, what it uses) - where they live in the repo, how many.
  2. The reference is HIS Serum library, read-only: `Documents\Xfer` - his own banks "1 RONE" and "All In One"
     plus the psychedelic packs (memory `serum2-library-import`). Render reference notes from those presets where
     possible, and use the resynthesis rig (kalianalysis + the corpus gates) to MEASURE each of ours against a
     real target of its category - spectrum over time, pitch sweep, transient, stereo - not by taste alone.
  3. A name is a contract: ZAP = a fast downward pitch sweep with a hard transient (the classic psy zap/laser);
     the same check for every name/category (BASS, LEAD, ACID, FX, PAD, PLUCK, ZAP...). A preset that does not
     deliver its name is rebuilt or renamed or cut.
  4. Fewer and better: cut the weak ones rather than ship fillers. Every preset: macros mapped to something
     musical (ties to the DICE note), level-matched, plays right across the keyboard, sounds finished with its FX
     (ties to the FX page note - better FX = better presets, so the bank's final pass comes AFTER the FX work).
  5. He judges by ear: give him rendered audio (one short clip per preset, his own doctrine: his audio,
     spectrograms, measured) before/after, not a list. If the engine itself is the limit (e.g. no pitch
     envelope fast/deep enough for a real zap, weak unison/distortion), say so and fix the engine first.
  **DEV 0.9.0.9 (15.11.2026):** the 40 seeded sounds are gone; 68 hand-made sounds (PSY 23, FULL-ON 14, NIGHT 13, FX 18), four named macros on each, every one played through the engine and measured (tests/resynth/preset_bank.py): the zaps fall four octaves, the basses carry their fundamental, levels matched (K_TRIM: every sound peaks at -3 dB, the limiter untouched). Found on the way: the filter's DRIVE is gain (25 % = +13 dB, Serum's law) and was pushing most sounds into the compressor and the limiter; stacks of voices started together spiked +14 dB on every note (they run free now). NOT HEARD by anyone yet - a measurement is not an ear: the judgement is Liran's. Clips of every sound: Kalifonic/tests/resynth/out/presets. 'כל פריסט בצבע' was read as 'every preset hits the mark' - not confirmed with him.
- [x] **FX gets a whole page (redesign + richer effects)** - DEV 0.9.0.8, 15.11.2026, with a screenshot of the FX
  drawer (DELAY / REVERB / COMPRESSOR / COMPRESSOR / DELAY / DIMENSION in one low row).
  Liran: "כל האפקס לדעתי צריך לקבל טיפה יותר מקום. כרגע הוא פותח רק שורה קטנה, אולי זה אמור להיפתח יותר גדול. אני
  רוצה שם השקעה מטורפת, שזה ייראה מטורף, שגם הוויזואל ייראה טוב, גם הכפתורים של ה-on ו-off שם, לשנות גם כמו
  ששינינו, כמו שאנחנו משנים באוסילטור, בכפתור הדלקה כזה, ושהוויזואלר של כל אחד מהם ייראה טוב. אני רוצה השקעה גם
  באפקטים עצמם. אם חסר לדעתך משהו, או איזה פיצ'ר מסוים, לדוגמה דאקינג ברברב, כל מיני דברים כאלה שהופכים את הכל
  לרמה יותר גבוהה. אפשר לדוגמה בדילי יש לואו קאט והיי קאט, וגם ברברב, אפשר לעשות להם כזה מיני פרוקיו כזה גם,
  שרואים בו את התדרים ואפשר לחתוך לפי העין, זה יראה יותר טוב. בקיצור, לתת לה FX דף שלם, עכשיו יהיה לנו יותר מקום
  כדי להציג את זה יותר יפה וטוב."
  -> Meaning, in four parts:
  1. **Layout:** FX stops being a low drawer under the synth and becomes a full PAGE (beside SYNTH | ARP, the way
     SETTINGS became a page). Each unit gets a tall card: a big live display on top, the controls under it, room
     for more than five knobs. Decide: all units in one scrolling row of tall cards, or a chain strip on top + the
     selected unit large (my default: tall cards side by side, drag to reorder, since "signal flows left to
     right" already is the model). FINAL EQ lives on the same page, last, at full width.
  2. **Finish:** the unit's on/off square -> the same POWER key as the oscillator (note 8 - one key for osc, FX,
     SUB/NOISE, FINAL EQ). Every unit's visualiser redrawn to a high standard and LIVE (it shows what the unit is
     doing to the sound now, not a static icon): delay taps moving with TIME/FEEDBACK and the tempo, reverb decay
     tail, compressor transfer curve + moving gain-reduction, dimension/chorus voices, etc. Today's small
     pictograms (the "ooo", the arch, the arrows) go or become real displays.
  3. **Mini EQ per unit ("mini Pro-Q"):** DELAY and REVERB replace the LO CUT / HI CUT knobs with a small
     frequency display - the unit's wet spectrum behind, two draggable cut handles on it (drag = frequency, maybe
     wheel = slope). Same drawing code as the FINAL EQ spectrum of note 10. Applies to any unit with cuts.
  4. **The effects themselves, a level up** - he asked for MY proposals. Starting list to review against the
     engine (Source/DSP, what each unit has today) and against Serum 2 / Pigments / Phase Plant / Valhalla:
     REVERB: DUCK (wet ducks under the dry signal, amount + release), PRE-DELAY synced to tempo, DAMP, WIDTH,
     FREEZE, more types (PLATE, ROOM, SHIMMER?); DELAY: DUCK, tempo-synced TIME with dotted/triplet, separate
     L/R times, tape WOW/saturation in the feedback path, FREEZE; COMPRESSOR: a real gain-reduction meter,
     ATTACK/RELEASE/RATIO instead of AMOUNT/SPEED only (or an ADVANCED fold), sidechain from the kick grid
     (psytrance: a built-in tempo ducker is worth more than a classic compressor); missing units to consider:
     DISTORTION types, FILTER, PHASER/FLANGER, OTT-style multiband. Do NOT touch the delay FEEDBACK cap (0.9)
     without him.
  **How to work it:** a MOCKUP first (docs/mockups, real behaviour - the mockup runs the real displays on real
  audio, not toy drawings), both themes, with the SPUN knobs; a written list of proposed effect features for him to
  tick before any engine work. New parameters = engine + APVTS + preset format: check that old presets still load.
  This note swallows the previous round's leftover "close look at the FX drawer with the new knobs".
  **DEV 0.9.0.9 (15.11.2026):** FX is the fourth page: tall units, a live display per unit (the delay's echoes on the beat, the reverb's tail, the compressor's curve with the level and the gain reduction, the comb / the notches moving, the spectrum behind the filters), POWER keys, DUCK on the delay and the reverb, WIDTH on the reverb, a small EQ on both (drag LO CUT / HI CUT by eye), the FINAL EQ under the chain. Not done: new effect types; a small EQ on the other units.
- [x] 15.11.2026 (DEV 0.9.0.8) — "בפיינל EQ שיראו גם את התדרים עצמם מתנגנים" (צילום: FINAL EQ עם שלוש רצועות) → the FINAL EQ display also shows the sound itself: a live spectrum behind the curve, on the same frequency axis (30 Hz .. 20 kHz), moving only while there is sound. The filter display already has one (LIVE SPECTRUM, from the plugin's scope block); to settle: the spectrum before the EQ, after it, or both (after = what he hears). Seen in his screenshot, a finish bug of the same kind as SYNC | HZ: on the FX RACK | FINAL EQ keys the LED sits on the first letter of the label.
  **DEV 0.9.0.9 (15.11.2026):** the FINAL EQ shows the output's live spectrum behind its curve (smooth between the bins in the bass); the lamp no longer sits on the label (those two keys are gone: the EQ is always on the FX page).
- [x] 15.11.2026 (DEV 0.9.0.8) — "בארפ שמתי לב שחסר כפתור של אוקטבה למעלה, אוקטבה למטה. וגם תוך כדי שבקי העליתי בחצים למעלה, זה לא השתנה עד שלא עשיתי סטופ ולחצתי פליי עוד פעם. אני מדבר על הפליי שבתוך הארפ. אז אמור להיות להשתנות תוך כדי אוטומטי" (צילום: דף ה-ARP, KEY = F#, PLAY דולק) → two things on the ARP page: (1) missing: an OCTAVE up / down control in its bar (beside KEY), so the pattern is heard an octave higher / lower without leaving the page; (2) a bug: while PLAY runs, the KEY arrows do not change what is heard - only after stop and PLAY again. PLAY must follow KEY (and the new octave) at once, on the next step. Where to look: the bridge holds one fixed note for the preview (`syncPreview`: the note is taken once when PLAY goes on, 48 or the pattern's home key) and never changes it while it is held.
  **DEV 0.9.0.9 (15.11.2026):** the ARP bar has OCT (down / up); KEY and OCT change the held note while PLAY runs (the new key down before the old one up). The live KEY change was not run as a test on the standalone.
- [x] 15.11.2026 (DEV 0.9.0.8) — "כיבוי ההדלקה של האוסילטור עדיף שיהיו עם הסמל של הכיבוי הדלקה כזה, יותר יפה" (צילום: המתג הריבועי הירוק של OSC A) → the oscillator's on / off switch (today a small square with a green lamp) becomes a key with the POWER symbol (the circle with the line): lit when the oscillator is on, dim when off. The same switch wherever a unit is turned on / off, so they stay one family: OSC A / B / C and the FX rack's units (they carry the same square today); check SUB / NOISE and the FINAL EQ too.
  **DEV 0.9.0.9 (15.11.2026):** the oscillators and the FX units switch with a POWER key (green when on).
- [x] 15.11.2026 (DEV 0.9.0.8) — "העניין עם השליטה של ה-LFO והדברים האוטומטיים בנובים, אני לא אוהב שהשליטה היא כזאת, אני אוהב כמו בסרום, שהשליטה היא בעצם עם חץ בעצמו. תבדוק איך זה בסרום 2 וסרום 1, ככה אני רוצה שזה יהיה אצלנו גם" (צילום: WT POS עם טווח מודולציה אדום, ומתחתיו חלונית OSC A WT POS עם פס כמות קטן ו-X) → the modulation depth of a knob is set today in a small popup under the knob (a slider + X). He wants it as in Serum: set ON THE KNOB itself, by dragging. To do first: look at how Serum 1 and Serum 2 do it (the depth handle / arc at the knob that is dragged, what a click, a drag, alt / shift and a right-click do, one-way against two-way, how several sources on one knob show) and copy that behaviour; then a mockup on our SPUN knob (its coral range ring is already drawn outside the value arc). Seen in his screenshot, a bug of its own: the popup's source name reads `undefined` (in the built plugin, DEV 0.9.0.8).
  **DEV 0.9.0.9 (15.11.2026):** modulation is set on the knob: a lamp per source in the arc's gap, drag a lamp for the depth, double-click removes, right-click flips the sign, ALT+drag on the knob; the popup names the source (the 'undefined' was a macro's name). Built from memory of Serum, not compared side by side with it.
- [x] 15.11.2026 (DEV 0.9.0.8, a new feature) — "אני טוען סאמפל, לדוגמה one shot, שהוא עכשיו ב-F סולמית ... הייתי רוצה שהוא יסומן בצבע צהוב, במקלדת, התו שלו. ככה אני אדע לנגן אותו ישר מהתו הזה ... עד שאני אלחץ עליו רק לפעם הראשונה" (צילום: תצוגת הפסנתר) → after a sample is loaded (EXACT COPY or ANALYSIS) the piano view marks the sample's own key in YELLOW - the key that plays it as it was recorded (the root the plugin read, `r.root`; with its octave, not only the note name). The mark stays until that key is pressed for the first time (mouse, computer keyboard or MIDI), then goes. To settle while building: the key is outside the 5 octaves shown (scroll the piano to it / an arrow at the edge); a sample with no clear pitch gets no mark; the mark comes back after a new sample, not after a preset or a project reopened.
  **DEV 0.9.0.9 (15.11.2026):** after a sample is loaded its own key is yellow on the keyboard until it is played once (checked on the standalone: 046_One_Shot_G marks F4, spark_E marks E4).
- [x] 15.11.2026 (DEV 0.9.0.8, a new feature) — "אמור להיות לנו פיצ'ר כמו קובייה, כפתור קובייה ליד המקרואים למעלה, שכל לחיצה עליו בעצם עושה שיוכים אחרים ומייצרת כפתורים חכמים לאותו פריסט של מקרואים ... כל פעם יוצר אפקט חדש, 4 אפקטים חדשים. אולי אפילו עם אפשרות לשמור גם מקרואים מסוימים" (צילום: PUNCH / DIRT / SPACE / MOVE) → a DICE key beside the four macros in the header: every press builds four NEW smart macros for the sound that is loaded - each one a named knob tied to several controls of the plugin at once (filter, FX, envelopes, oscillators ...), so one press gives four new one-knob effects. Maybe: keep chosen macros (a lock per macro so the dice re-rolls only the others, and / or saving a macro he likes). To design before building: what a rolled macro may touch and how far (musical ranges, nothing that kills the sound or the level), its name, how it shows which controls it moves, undo, whether the roll is saved with the preset. A mockup first.
  **DEV 0.9.0.9 (15.11.2026):** the dice key beside the macros builds four new named macros (22 recipes, several destinations each, inside the 16 modulation slots); right-click a macro's name locks it against the dice. Saving a set of macros as a preset of its own: not done.
- [x] 15.11.2026 (DEV 0.9.0.8) — "העניין של הכפתור הזה והכפתורים האלה עוד לא סודר, זה נראה כאילו הוא לחוץ אבל נחתך כזה. משהו לא נראה תקין בלחיצה שלו. בנראות" (צילום: SYNTH | ARP, ARP לחוץ) → the pressed state of the SYNTH | ARP keys (and the keys of that family) still looks wrong: the pressed key reads as a dark hole cut off by the frame of the pair - it has no edge of its own on the outer side and its corner is clipped by the container, while the key beside it stands raised with a full rim. The 15.11 pass fixed the LED and the label's place, not the pressed look. To do: one pressed state for the whole key family (p-seg pairs, RETRIG / LEGATO / LOOP, MONO | POLY, SYNC | HZ, the ARP bar) - a key that goes in keeps its own shape, rim and corners inside the frame; look at it at x4 in the built plugin, both themes.
  **DEV 0.9.0.9 (15.11.2026):** the pressed keys are redrawn (a well with a raised cap for the tabs, a dark rim for the key family). Looked at in screenshots at 1x, both themes; not at 4x.
- [x] 15.11.2026 (DEV 0.9.0.8; continues the looping one-shot note below) — "זה כנראה הפיצ'ר שהוספנו עם הקליפ, שזה מנגן אותו. אז לדעתי זה לא אמור להיות בתוך הארפ, זה אמור להיות בתוך קליפ. בעצם פיאנו רול משל עצמו שכותב אותו לפי התווים, ונראה לי שזה לא 100%, צריך לשפר את העניין הזה של מידי ... כשעשינו את הבדיקות של האנלייז ... אתה קלעת די טוב בכתיבה של המידי שלהם. אבל פה זה קצת פחות קולע ... תעבור על זה, תעשה בדיקות בעצמך. באמת שכל תווים עובדים, כמו הסמפלים" → HIS DECISION, reverses the 15.11 choice of the ARP page: the notes read off a sample get a CLIP of their own - a piano roll that holds them as they were played (not the ARP's pattern; the ARP stays as it was, off unless he turns it on). Two parts: (1) the place: a clip / piano roll of its own, played by PLAY, nothing sounding by itself after ANALYSIS; (2) the reading: the notes written must be as right as the patch's own phrase reading was on the samples he sent during the ANALYSIS work (that one hit well; `loopNotes` + the step grid hits less). Test it myself, note by note, on his folder of one-shots that play small phrases: `D:\Sampels\Splice Sounds\Samples\packs\Equinox - Psytrance\1Equinox_-_Psytrance_-_Zenhiser\one_shots\fx_one_shots\hook_fx` (read only, never copied into the repo). To weigh: a clip in seconds (free timing, no forced grid) against steps; what the phrase reading already knows (bend, legato, glide) that the ARP pattern dropped.
  **DEV 0.9.0.9 (15.11.2026):** CLIP is a page of its own: a sample's notes land there after ANALYSIS (piano roll: PLAY, LOOP, GRID, STEPS up to 256, OCTAVE, draw / move / stretch / erase, TO ARP, SAVE MIDI); the ARP is left off and nothing sounds until a key or PLAY. The reading: a straight grid first (1/16 when four notes of five sit on it, else 1/32, triplets only when clear), the grid anchored on its best note, a tempo read at half speed doubled, the echoes the delay makes left to the delay, notes under 30 ms dropped. On his hook_fx folder (51 samples): 49 give a clip, 17 on 1/16, 29 on 1/32, 3 on triplets; a third to a half of the notes were echoes. Honest limits: these are effect one-shots soaked in delay - on 29 of them the notes do not sit on any grid; the key the wave is read at agrees with the file's name on 28 of 51 (often a fifth away). SAVE MIDI was not run as a test.
- [x] 15.11.2026 (DEV 0.9.0.8) — "הכפתור של הגלייד נעלם לי מפה, הוא היה פה לפני" (צילום: תצוגת הפסנתר, מימין: OCTAVE, FX, ומתחת לכותרת GLIDE רק המקש LEGATO) → in the piano view the GLIDE knob is gone: its title and the LEGATO key are there, the knob itself is not drawn. First suspect: the SPUN knob patch of 0.9.0.8 (the old knob parts are hidden and the new canvas is not drawn for this knob - a second copy of the same parameter, or a size the kit does not cover). This view was the one not looked at after the knobs went in.
  **DEV 0.9.0.9 (15.11.2026):** GLIDE is back, beside the keys (it follows the same value as the knob on the page).
- [x] 15.11.2026 (DEV 0.9.0.8) — "טענתי לו את הסמפל הזה, והוא מנגן אותו בלי סוף, בלופ. גם כשהארפ כבוי. ישר אחרי האנלייז אני שומע אותו רץ בלופ ... זה בכלל one shot" → after ANALYSIS of a one-shot the sound keeps playing in a loop by itself, with the ARP off. Sample: `D:\Sampels\Splice Sounds\Samples\packs\Spiral - Psytrance\1Spiral_-_Psytrance_-_Zenhiser_r\One_Shots\SPIRALPSY_-_One_Shot_-_Various&_One_Shot_G_-_SPIRALPSY_Zenhiser.wav`. To check first (new in 0.9.0.8): the sample's notes going to the ARP page turn the ARP on / a key left held by PLAY or the pattern (the engine's new tie, LATCH), against the older candidate: the analysis reading it as a held note's cycle (method `loop`, LFO on a held key). Nothing should sound until a key is pressed.
  **DEV 0.9.0.9 (15.11.2026):** fixed on his sample, on the built standalone: nothing sounds by itself, a short key dies within about 5 s (the sample itself: 5.8 s). Two causes: a hook's notes were read as 'a held note's cycle' (now read as notes and sent to the CLIP), and the delay's feedback was set near 1 (now held to the time the sample itself takes to fall 60 dB, never longer than the file). A held key still holds (it is a synth patch).
- [x] 15.11.2026 — "כל מיני בעיות גימור בעיצוב, אני רוצה שתעבור על הכל ותסדר כל בעיה שתמצא" (צילומים: מקשי SYNTH | ARP, מקשי RETRIG / LEGATO / LOOP) → a finish pass over the whole page. His two examples: the page keys do not look like one key family and the ARP LED sits right of the label against the edge; in the envelope keys the LED pushes the label so every row is offset differently. Also seen in his other screenshots: values inside the small knobs (`0°`, `100%`) are struck through by a line; the preset list's right column is cut (`KALIFONI`, `RON`); the page shows through the open preset browser. **Status:** FIXED in the tree 15.11: one key family (LED at a fixed place left, label centred; SYNTH | ARP the same width; RETRIG / LEGATO / LOOP aligned), plain zeros in the knob values, `-0.0 dB` gone, the SUB header and the OUT scale laid out, canvas labels with a rim so nothing reads through them, opaque panels (the page no longer shows through the preset browser), the preset card's cut column. Found on the way and fixed: the ready LFO shapes (SINE was two arcs with cusps, DUCK / RAMP UP bent the wrong way; kept sounds keep their curve and read CUSTOM), the 72 factory sounds carried a stale LFO curve, the page threw on the plugin's voices while a knob turned. Still to look at closely: the FX drawer, the piano view. **Shipped:** DEV 0.9.0.8, 15.11.2026 (0.9.0.7 = the same without the knobs).
- [x] 15.11.2026 — "בLFO יש קו ונקודה שזזים קופצים כזה, הם צריכים להיות חלקים, שה-FPS יהיה גבוה, כל הפלאגין חלק" → the LFO playhead line + dot jump. Motion must be smooth at a high frame rate everywhere in the plugin, not only in the LFO (page draws at 15 fps while moving since 9d6960d; positions come from the plugin at 30 Hz). **Status:** FIXED in the tree 15.11: the page draws at the screen's rate while anything moves (was 15 fps), the still parts of every display are painted once and kept (per frame only the moving parts: 0.09 ms of script), the plugin's timer 30 -> 60 Hz, the LFO restarts with the note as the engine does, the host's tempo reaches the page. Not yet seen in the DAW. **Shipped:** DEV 0.9.0.8, 15.11.2026 (0.9.0.7 = the same without the knobs).
- [x] 15.11.2026 — "עוד בעיה של טקסט ב-ENV1 אחד על השני" → in the envelope display `NOTE OFF` and the note-length label (`1/8`) are drawn on the same spot. **Status:** FIXED in the tree 15.11: NOTE OFF sits left of its line when there is room, else right; a label that would land on another is left out. **Shipped:** DEV 0.9.0.8, 15.11.2026 (0.9.0.7 = the same without the knobs).
- [x] 15.11.2026 — "להוריד את כל החוטים האלה, זה כבר לא רלוונטי" → remove the modulation cables (hover cables and the one that follows the hand while dragging a source). **Status:** FIXED in the tree 15.11: the cables are gone (the layer, its code, the one that followed the hand). **Shipped:** DEV 0.9.0.8, 15.11.2026 (0.9.0.7 = the same without the knobs).
- [x] 15.11.2026 — "להקטין את זה, מעכשיו הוא יהיה רק מציג מידע וה-DRAG SAMPLE (תמחק את כל הטקסטים שיש עליו)" → the hexagon: smaller, a display + the sample drop target only. All texts on it go (`ENV 1/2/3`, `LFO 1/2`, `VELO`, `SILENT`, `30`, `16k`); its six vertex nodes stop being modulation drag sources. **Status:** FIXED in the tree 15.11: 190 px, no nodes, no texts; it shows the sound's live spectrum and takes the sample. **Shipped:** DEV 0.9.0.8, 15.11.2026 (0.9.0.7 = the same without the knobs).
- [x] 15.11.2026 — "לגבי הנובים, זה עדיין לא שמה, אני לא מבסוט ... חייב פתרון לזה" → the knobs are still not at a high level. Handed to its own session (new candidates incl. the house `.arck` knob of the other plugins, a picker + the real screen with a family switch: `docs/mockups/kalifonic-knobs.html`). The plugin changes only after he picks. **Status:** he chose C SPUN in the knobs session and said the main session embeds it; embedded 15.11 with the kit's three add-only steps (`docs/mockups/kalifonic-knobs/plugin/APPLY.md`): one canvas per knob drawn by `ui-src/knobkit.js`, the value takes the name's place while a knob is touched, dark gunmetal + a brushed-silver light theme. Seen in the built standalone in both themes. **Shipped:** DEV 0.9.0.8, 15.11.2026 (0.9.0.7 = the same without the knobs).
- [x] 15.11.2026 — "כשאני מושך סאמפל שהוא כתיבה עם תווים או ARP ... הייתי רוצה שהוא גם ייצור את הכתיבה שהוא זיהה ... ללחוץ פליי ולנגן את מה שהוא עשה, ואפילו לשנות תווים ... אם זה מספיק לנו גם בתוך הארפ שיש במכשיר, אז עדיף" → a dropped sample that plays a phrase / arp also writes the notes it found (key, place, length, velocity) into the plugin's own piano roll: PLAY plays it, the notes and the sound can be edited. Prefer the existing ARP page over a separate Serum-2-style clip. To check first: pattern length (ARP = up to 32 steps), absolute notes (ARP plays relative to the held key), chords. **Status:** BUILT in the tree 15.11: ANALYSIS now writes the sample's notes on the ARP page. A new reading in the plugin (`loopNotes`: every struck note of the whole sample, repeated ones too; a held line's legato steps) -> the page puts them on the grid (the slowest rate every note sits on, the rest a loop starts with kept, the loop's own length, up to 64 steps: STEPS got 48 / 64), from the key the patch was read at (the pattern's home: PLAY holds it). A struck loop: the ARP goes on, a key down is the loop. A line the patch plays on LFO 2 keeps doing so; EDIT AS NOTES on the FOUND card moves it to the ARP (one voice, LEGATO, tied). Engine: a full gate now ties a pattern's notes on one voice. Checked: tests/kali_tests 13c, tests/resynth/phrase_arp_check.py on the standalone, the bench on a 138 BPM bassline (48 of 48 notes, the rolling pattern exact) and a dry arp (36 notes, a few wrong keys, a quiet intro left out). Limits: 8 s, one note at a time (no chords), a wet arp whose patch is a held note's cycle gets no pattern. **Shipped:** DEV 0.9.0.8, 15.11.2026 (0.9.0.7 = the same without the knobs).
- [x] 15.11.2026 — "עמוד הגדרות צריך להיות דף בפני עצמו במכשיר, מסודר ומאורגן יפה ונכון ויזואלית" → the ≡ menu becomes a full page of its own (beside SYNTH / ARP), grouped and designed: PRESET, SAMPLE TO PRESET, WAVETABLES, PLAY, MIDI, VIEW, HELP. Today: bare text lists, a row that wraps (`EXACT COPY · THE SAMPLE ITSELF…`), commands mixed with settings. **Status:** FIXED in the tree 15.11: SETTINGS is a page (the ≡ key opens it, BACK / Esc / ≡ leave to the page it came from): PRESET (the sound it acts on named), SAMPLE TO PRESET (two cards), WAVETABLES, PLAY, MIDI, VIEW, HELP (the version). A command that changes the sound goes back to the synth; a setting stays on the page. **Shipped:** DEV 0.9.0.8, 15.11.2026 (0.9.0.7 = the same without the knobs).
- [x] 15.11.2026 — "כשהתפריט פריסטים פתוח, אני רוצה שאם אני לוחץ על כל מקום אחר שהוא לא התפריט, בפלאגין, זה יסגור אותו אוטומטי" → the preset browser closes on a click anywhere outside it (the click still acts on what was pressed) and on Esc. **Status:** FIXED in the tree 15.11: closes on a press anywhere outside it (the press still acts) and on Esc. **Shipped:** DEV 0.9.0.8, 15.11.2026 (0.9.0.7 = the same without the knobs).
