# LESSONS - Liran's standing rules for every RONE plugin

Read before building or changing any plugin. Each line came from a real correction.
Format: `- rule (DD.MM.YYYY, where it came from)`. Newest at the bottom of its section.
Plugin-only details stay in `docs/work-notes/`; only what holds for the NEXT plugin goes here.

## Look & text
- A plugin must never scare the user: no walls of read-outs, hints or labels on the page. Secondary info goes into tooltips; show options only when their mode is on (11.11.2026, Iron).
- One label per handle; details (slopes, values) appear only while pointing at the control (01.11.2026, Delay filter strip).
- A read-only status looks like a lamp, never like a key - if it looks pressable and doesn't press, it's a bug. Real switches stay keys (03.12.2026, Delay DUCKING/SAFE).
- Prefer seeing over paging: two things he sets together are shown side by side, not behind a page switch (01.11.2026, Delay DUAL two TIME dials).
- Where a frequency control exists, show the signal's spectrum faintly behind it, like Pro-Q (03.12.2026, Delay filter).
- Build pages only from the UI kit (`Shared/ui`): keys never get a transform of their own, the element under the mouse never changes while a key is held (20.11.2026, Iron LFO key; checked by `Shared/tests/press-hold`).
- A moving marker (playhead, live-voice dot) never wears a handle's look (white fill, glow, ring): if it looks grabbable and isn't, it's a bug - and the thing he reaches for there should be grabbable (20.12.2026, a synth envelope: the parked voice dot looked like the decay handle).
- Lights (tab LEDs, on-dots) glow in the plugin's own accent colour; a colour from a mockup that is not in the plugin's palette never ships (20.12.2026, a synth's tab LEDs came out green instead of its cyan).
- Every keyboard a plugin draws (the bottom piano, a roll's side keys) uses the same 3D key drawing (20.12.2026, a synth's CLIP roll keys were flat).
- Nothing on a page changes size when the user adds an item (an EQ band, a row): its details open inside its own box (20.12.2026, a synth's FINAL EQ band row squeezed the effect cards).
- A page's master controls (mix of everything, bypass / compare) are full size like the other knobs and keys, never shrunk into a header (20.12.2026, a synth's ALL FX MIX).
- Section titles separate without eating height: a small engraved name on the frame, not a big heading (20.12.2026, a synth's SOURCES / MODULATION).
- Every group title sits on its group's frame, never floating apart from it (20.12.2026, a synth's VOICE group).
- Displays you draw in (LFO, envelope) get real room: a synth window near 3:2 like Serum 2, not a wide letterbox (20.12.2026, a synth's LFO was too short to draw).
- A rack of effects reads as a list of rows (one per unit) beside a small EQ, not a wide strip of cards that scrolls sideways (20.12.2026, a synth's FX page).
- No control sticks out of the drawn frame it stands in, not by 2 px: measure control box against frame box on every page, a cut-text check does not see it (21.12.2026, a synth's ARP: SYNC | HZ was 83 px wide in an 80 px frame).
- Switches he flips while working (which sources go through a filter) are keys on the page, one click each, never inside a menu (21.12.2026, a synth's filter).
- SYMMETRY everywhere ("I want symmetry in the whole plugin, everything in its place"): in a row one gap between everything and the same margin at both ends; page titles on one line; the same kind of key in one size. Measure every row, not only the one he photographed (21.12.2026, a synth: the ENV knobs hugged the left corner, UNDO | REDO leaned on the page tabs).
- A frame's title keeps real air from the control under it and stays inside the frame's width; a title that touches a key or ends in the corner reads as a mistake (21.12.2026, a synth's ENV TRIGGER).
- A colour strip means "this one works": an LFO / ENV number is lit in its colour only while it moves something, otherwise grey (21.12.2026, a synth's LFO 1-8).
- The whole area of a chosen source wears that source's colour: knobs, keys, rate, sync, frame, never half blue (21.12.2026, a synth's LFO).
- A screen he draws or edits in has clear vertical lines (stronger on the beats), and a time screen says ms / s under them, few numbers (21.12.2026, a synth's LFO and ENV, "as in Serum 2").
- An effect rack is a chain of hardware units: faceplate, screws, the colour, sign and picture of OUR plugin of that kind, its own parameters. The plugin's original modes are ADDED beside the house modes; an old sound never changes (21.12.2026, a synth's FX page).
- In a list of units the controls he reaches for all the time (MIX, ON) stand in one fixed column on the right, the same place in every unit whatever its other knobs are; the delete X is never beside them. Few big units on screen (six at most), the rest by the wheel (21.12.2026, a synth's FX page: MIX stood third in one unit and fourth in the next).
- MORE belongs to the unit it opens from: same colour, same metal, joined to it like one more plate of the same rack, the units below move down. Never a grey floating box in the house accent (21.12.2026, a synth's FX page: "it looks as if it is not related").
- The plate of a native plugin window is a dark graphite with body: about #22262C to #1C1E24, keys about #2D3038 to #20222A, and a soft light of the plugin's colour from the sign's corner (about 40% at its strongest). Lighter (#2D3038 with a green wash over half the plate) "feels childish"; all #14161A with almost no colour was one step too dark: he approved it and asked for the middle (22-23.12.2026, an EQ). Before showing a new window, put it beside two released plugins.
- A wavetable (or any 3D data) picture is never a solid meshed surface with grid lines: it reads as generic, "like Blender". Light, fine lines and depth, something he enjoys looking at (21.12.2026, a synth's oscillators).
- On hover a value takes the place of the knob's name, it is never drawn over it (21.12.2026, a synth's HOLD).
- A result window (what an analysis found) shows only what helps him decide: the find and its number, no explanations beside them, no row for something that is off. Its KEEP / UNDO are the plugin's own keys, never a filled accent button beside an outlined one: that pair reads as AI slop (21.12.2026, a synth's sample analysis).
- "A touch bigger" means 10-15 %, never 40 %: put two or three sizes side by side at real size before building one (21.12.2026, a synth's top row went 54 -> 76 px: "fat for nothing, it should be thinner").
- A control's footprint is everything it draws: ring, glow, lamp and name, not the round cap. No footprint touches another, its own name or the window's edge; measure the ring, not the cap (21.12.2026, a synth's OUT: its ring lay 11 px over the word OUT and 6 px over the window's top).
- One family of sizes for the whole plugin (three knob sizes, three key heights, one gap step). No place gets a size of its own, the master output included (21.12.2026, a synth's OUT).
- Small labels are the reading font in plain letters ("New drop"): no monospace and no small spaced capitals, he calls that font "AI slop"; capitals stay on keys (21.12.2026, the Center's NEW DROP / HIDE FOR 14 DAYS).
- A banner or header never takes half the window: the things the window is for get the room, and a short tag sits beside the name, not in a box above it (21.12.2026, the Center's banner).
- Text about a plugin is three short questions - what does it do, when is it good, what is special about it - never one paragraph (21.12.2026, the Center's plugin page).
- Another program (a DAW) is shown by its own icon, read from the computer, with its name in plain letters (21.12.2026, the Center's top bar).
- One size method per plugin, and a checker for it: 4 px grid, knobs only 32 / 40 / 56, keys only 20 / 32 / 40 tall, gaps 4 inside a group and 12 between panels, 24 at the page's sides, no word under 9.5 px. He approved it for the whole plugin (21.12.2026, an unreleased synth).
- A section's own colour + its live shape faded behind the knobs brings a page to life ('it breathes'); shapes move only while something sounds, and are redrawn at 30 a second at most (21.12.2026, an unreleased synth).
- One thin scroll bar everywhere, never the system's white one with arrows; a list opens with the chosen line in view (21.12.2026, an unreleased synth).
- A drawn filter or cut is the response the engine really has, checked against the engine: a nicer curve than the sound is a lie he will hear (21.12.2026, a synth's delay cut was drawn far steeper than it plays).

- No section out of proportion: on a page of several sections none takes far more room than its neighbours unless it is the page's subject. Two big editors side by side get a section of their own between them (21.12.2026, a synth's ENV and LFO, 611 px each: "ענקיים מדי ביחס לכל שאר הדברים").
- A waveform is the real sample: the lowest, highest and rms value of every column, at the screen's full resolution. A row of rounded bars is a drawing, he sees it at once (22.12.2026, Vocoder).
- At least 12 px of air between a card's header (its on/off key) and the knobs under it, in every effect card: a key never looks as if it sits on a knob (22.12.2026, Vocoder).
- When voices can be SEEN, show one figure for each sounding voice, its mouth moved by what that voice really sings; still and dark when nothing sounds (22.12.2026, Vocoder).
- A plugin's logo is OUR mark: the R line by the name, and the plugin's own sign big in the corner, with an outline, light and real depth, its far end fading into the plate, as in our unreleased synth. A flat small icon or plain text is not a logo (22.12.2026, RONE EQ).
- The lower deck is symmetric: equal wings on both sides, the main knobs in the middle, one gap and one key size. Everything gets room to breathe (22.12.2026, RONE EQ).
- No wide block for a mode that has nothing to set: the modes are one short row of keys, and a mode's own settings sit beside it only while it is on (22.12.2026, RONE EQ).
- A program with a library of many things (sounds, presets, plugins) is friendly at first sight: every category and every kind has its own drawn icon and colour, in the rows too; things glide to their new place in under a third of a second and nothing moves at rest; the user picks the colour, the icons, the row size, what a list shows, and can turn motion off (23.12.2026, a sound library: "friendly and fun, with animations, light, customization").
- A plain on / off switch is low and light: a small lamp and its word, no heavy frame, easy to grab around it. Every switch of the kind looks the same on every page (23.12.2026, a synth's LEGATO / CUT ITSELF / VELO / NOTE: "clumsy and too big").
- Choosing a number (ENVELOPE 1-4, LFO 1-8, FILTER 1|2) is a dark sunken strip with a raised key that slides, as MONO | POLY; only the numbers are in it, the title stands outside (23.12.2026, a synth).
- The top row has even gaps and is balanced around the sound's name in the middle; nothing hugs the corner (23.12.2026, a synth).
- The areas of a big window are visibly separate surfaces: each its own shade (some a step lighter) with a real gap between them, never one black held apart by hairlines. The test: a small, blurred screenshot still shows where each area starts (Liran 23.12.2026: "one big mess", an unreleased program).
- No small picture in a list row that he has to ask what it is. A meter or graph takes only the height its work needs; the room goes to the list (Liran 23.12.2026, an unreleased program).
- No stack of range sliders with big round dots and a word under each end: it reads as AI slop. One quiet line per control, small handles in our own shape, and the value in words only when it is not at rest (Liran 23.12.2026, an unreleased program).
- A window full of sounds: raised graphite, what is chosen is a raised key of the same metal, the house accent is only for what plays now, and every other colour belongs to the sound (its kind, and its wave: low red, mid yellow, high blue). No spaced capitals, no typewriter digits (24.12.2026, approved on an unreleased program).
- Every program we install shows its own icon in Windows Settings > Installed apps, never the blank one: `#include "app-icon.iss"` in its installer + `python installer/art/source/app_icons.py`; release-check fails without it (24.12.2026, all plugins).
- Every plug-in window has ONE inviting signature: a high-quality 3D character or object, our own, that reacts to what really plays and that people remember at once when they see the window online. A clean, beautiful panel of knobs and screens alone is "beautiful but cold". A known sign of the genre is only the start of the idea, never copied as it is; show him 3 different ones moving before one goes in (Liran 24.12.2026, an unreleased synth).
- The first screen of an effect is a living picture, not a wide low strip of frequencies: a nearly square window, so the plugin does not feel small, and a picture on top that shows what the effect does to the sound. The plugin's own sign lies big and faded, in its colour, on the faceplate, as in the synth's rack (Liran 28.12.2026).
- The plate of a window is OUR dark graphite, `--panel` #17191E at the top to `--ground` #14161A at the bottom (Shared/ui), as in every plugin we sell. The plugin's colour is a soft light round its sign (about 13 % at its middle, gone before the knobs), never a wash over the plate: yellow over a lighter metal came out gray (Liran 28.12.2026, an unreleased effect: "that is not our colour"). `plate_check.py <Plugin>` measures it, and the DEV preflight stops on it.
- A window that opens never shows an empty dark page: a still picture of the interface stands until the real page is on the SCREEN, not until the page says it is drawn, and it is measured frame by frame on the first opening and on every one after it (30.12.2026, an unreleased synth).

## Controls & behaviour
- Right-click works on everything it can help with, first of all on every knob: a menu that sends the knob to an LFO / envelope / macro on the spot (where the plugin has them), then type a value, reset, copy / paste, lock, MIDI learn, and the DAW's own automation menu. Only the lines that fit the control are shown (21.12.2026, a synth's FX page: no way to send FREQ to an LFO from there).
- Every drawing screen (LFO, envelope, step or curve editor) has a grid you can see: soft lines on every step, stronger on the beats, strongest on the bar; and a snap that is ON by default, shown by a lit key and by a ghost point where the click will land. Drawing follows the grid in time AND in value; free placing only with ALT (21.12.2026, asked twice for a synth's LFO: "כרגע... זה יותר מדי חופשי").
- Knob curves are tuned to feel, not to the maths: 50 % must already do something meaningful (11.11.2026, Delay FEEDBACK 50 % = 0.75 a repeat).
- The top of a knob's travel is the special state (HOLD / ∞), and it must engage at the knob's real top, not only at exactly 100.0 (04.12.2026, Delay HOLD).
- An "infinite / hold" state is truly constant: no slow fade, no run-away (03.12.2026, Delay).
- WET / MIX can be locked so presets don't move it; the lock saves with the project (03.12.2026, Delay; Iron MIX lock).
- Things the user builds for himself across projects (macros, favourites) are global, not per project (11.11.2026, Delay MACRO).
- Movement inside the plugin beats external automation: drawable, tempo-locked LFOs on the main knobs, like Serum (11.11.2026, Iron).
- A pitch picked on a piano also gets a KNOB beside it that rolls through every pitch, up and down in one hand movement: a key = a clean jump, the knob = one sound that slides (24.12.2026, an unreleased effect).
- A piano roll in a plug-in has an EXPAND key: a writing mode where the roll takes the window and the main knobs shrink to one short row above it. The note's full name (G#2) stands on the note itself and on every key at the side, as in FL Studio, in the small view too (Liran 24.12.2026, an unreleased synth).
- No DEPTH knob for a movement beside WET and FEEDBACK: he could not tell them apart. How far something moves is the amount beside the name of the knob it moves, and it can be sent to all the main knobs, the pitch and the cuts too (24.12.2026, an unreleased effect).
- Low cut and high cut live ON the screen that shows the sound, as in Delay and Reverb, never as knobs in the row: two real handles with their full names (not MIN / MAX), dragged left and right, the wheel = the slope in dB per octave (6 to 48), double click = off, the cut part goes dark (24.12.2026, an unreleased effect).
- The whole movement / LFO area is folded away when the plug-in opens: one ADVANCED key at the bottom opens it and the window grows. The movement on / off key stays in sight and lit, so a moving preset is never a riddle (24.12.2026, an unreleased effect).
- Give hands-on control like a sequencer: click a step to edit it, drag, arrow keys to move (03.12.2026, Iron groove).
- An instrument's computer keys play like FL's typing keyboard (lower row from Z, upper row from Q on to ]) by key PLACE (e.code, any layout), with keys to move the octave; a drawn key range never reads as a fence (20.12.2026, a synth: high notes "did not play" past a 2-octave line).
- In a note roll the empty grid shows a pencil, as in FL (a note shows grab / resize); never a crosshair plus (20.12.2026, a synth's CLIP roll).
- SOLO is one button per channel: press = only that channel plays, press again = everything plays, press another = the solo moves there; with no solo on, everything plays (20.12.2026, a channel mixer: nothing played until every S was on).
- A note or sample we cut never stops dead: a short fade at its end (a few ms), or it clicks (20.12.2026, a bass clicked under every kick).
- A row or bar he drags keeps its element for the whole drag: write the new value into it, never rebuild the list under his hand (the pointer is lost and it "does not catch") (21.12.2026, a synth's LFO MOVES row).
- A time knob spends its travel where the ear works: GLIDE is 80 ms at 40 % of the turn and climbs fast after it, as Serum 2's; the number shown is the number the engine gets (21.12.2026, a synth's GLIDE: 40 % was already past 200 ms).
- OCT on an instrument's front moves everything that sounds (every oscillator, ARP, clip, host notes), not only the on-screen keyboard (21.12.2026, a synth's OCT).
- Every screen that shows a sample takes a dropped file right there, on the waveform (and lights up while the file is over it); a LOAD key alone is too much work. The dropped file is kept with the plug-in, so a saved project finds it (22.12.2026, a vocal instrument).
- An effect that brings a tone forward also turns down what clashes with it, on the same knob: find the sound's OWN ring (measure it hit by hit: an open hat has one), pull it down to the level of its surroundings only while it rings, and let the new tone rise only to a set height over its surroundings. Boost alone = "metallic", a comb of cuts = "takes from the character" (22.12.2026, Tonic).
- The tempo is never typed: the plug-in follows the project by itself, and a loaded file's own tempo is found by itself (name, tag, exact length in bars, attacks). When it is not sure it plays at its own speed instead of guessing, and a small menu corrects it (22.12.2026, Vocoder).
- A "make it nicer" effect with an amount nobody can explain (POLISH) is not kept. A small EQ with a curve you drag, the sound's spectrum behind it, is what he wants in that place (22.12.2026, Vocoder).
- The knobs he works with all the time (an EQ's FREQ / GAIN / Q) are the biggest on the page and easy to catch: the whole cell, name and number included, is the handle (22.12.2026, RONE EQ).
- The controls of a chosen point never cover the graph they work on: they have a fixed place outside it, and that place is short (22.12.2026, RONE EQ).
- Nearly every knob, switch and list has LOCK in its right-click menu: it stays while he goes through the presets. A small padlock marks it, UNLOCK ALL frees everything (23.12.2026, a synth).
- A switch of units keeps the value: SYNC to HZ goes on at the very same speed, and the hand takes it faster or slower from there (23.12.2026, a synth's ARP).
- SPREAD in an instrument's VOICE throws every new note left and right in turn (host, keys, clip, ARP), as Nexus; the unison's own width is a knob of the oscillator (23.12.2026, a synth).
- The plug-in's window opens fast: no long entrance animation, the opening time is measured before a release (23.12.2026, a synth).
- A list with columns has a header row that stays while scrolling: a click on a title sorts by it, the next click turns the order round, a small arrow shows which (Liran 23.12.2026, an unreleased program).
- A sound wave on a page is playable: a thin line follows the mouse, a click plays from that very spot (Liran 23.12.2026, an unreleased program).
- Side panels, the areas of a window and every column of a list can be dragged wider or narrower, are remembered, and go back with a double click (Liran 23.12.2026, an unreleased program).
- The filter used most (loops / one-shots) sits large beside what it filters. A switch he asks for although it is on the page is a switch that is not seen (Liran 23.12.2026, an unreleased program).
- What a program finds by itself on the computer (DAWs, folders, devices) is a suggestion, never the whole list: the found ones come first and everything else can still be chosen (24.12.2026, Plugins Center: only REAPER was found, so Logic Pro could not be picked).
- Something Liran asked to take off the screen is checked with EVERY preset, not with the one that was open: the test loads the whole bank and looks for the word. What a preset really holds and the screen no longer shows still plays, is named in one short line, and one key takes it out whole (30.12.2026, an unreleased synth: the bus views came back with a few presets).
- A lock holds the STATE of a switch, on or off, through every preset, and the switch still shows how it stands. Test it over every value of the switch and over presets of every kind; the lock mark by itself proves nothing (Liran 30.12.2026, an unreleased synth).
- One voice with GLIDE: a key played over a held one slides and strikes nothing again, neither the envelopes nor its own velocity. Measure the hit of the second key against the first, and against a synth he names (30.12.2026: the slide was there and the hit too).
- A fix in an engine is behind the engine's revision number, and lines played by every older revision are kept as hashes from the engine of before: a saved project sounds the same to the bit (30.12.2026, found by the second reader, not by our tests).

## Defaults
- A fresh instance opens ready to use: sensible defaults chosen with Liran, not the maths' neutral (11.11.2026, Delay: FEEDBACK 50, SEND 100, WET 100, DUCK 30).
- Oversampling defaults to the lowest (x1); the user raises it (04.11.2026, Clipper).
- Changing a default never changes saved projects (hidden flags / state versioning) (03.12.2026, Delay; 04.11.2026, Clipper).

## Presets
- Ship plenty of good presets, sorted by category, opened from the preset name as a list - not only arrow-stepping (01.11.2026, Delay; 11.11.2026, Iron).
- Presets are made "smart" and in his musical world - e.g. Phrygian / Hijaz ARPs, 1/32 ratchets for psytrance (12.11.2026, Iron).
- An effect with drawn LFOs ships many presets that move by themselves (wet, feedback, pitch, cuts), marked in the list by a small wave, so going through the presets already sounds special (24.12.2026, an unreleased effect).
- New presets wait for his ears before release.
- A sound he hears for the first time is already a FINISHED sound, in a mockup page too: the plug-in's real engine (it runs in a page, compiled to WebAssembly) with body, dirt, width and space, never a dry test engine. Before he listens, measure the whole preset bank beside many presets of the instruments he named (level, bottom, body, bite, width, what sounds between the notes) and close the gaps (Liran 24.12.2026, an unreleased synth: "raw and dry, I need it really fat").
- A new way of playing (glide, slides) comes with presets made for it, in bass, acid and lead, and a group of its own in the browser: he looks for it by browsing (Liran 30.12.2026).

## Light (Liran 22.12.2026: "always the fastest and the lightest, like Serum, not like Omnisphere")
- A page draws only when the picture changes. Before drawing, compare what the drawing reads (data + settings) with the last one; a tail below what the picture can show is not a change. Nothing new = no draw, no message, no wake.
- A window whose picture stands still without sound gets `<html data-rone-rest="still">` (Shared/RoneFramePace.h: 4 frames a second after 4 s of quiet) and calls `window.__ronePace.wake()` when something starts to move. A page not built through `RoneUpdatePrompt::addTo` adds `RoneFramePace::script()` itself (HOOK had missed it).
- No CSS `transition` / `animation` on anything a meter moves: it repaints at the monitor's own rate (144 a second here). Glide inside the page's own frame loop.
- A big buffer that is rarely used (a recording take) is `HeapBlock::calloc`, never `vector::assign`: a copy nobody records in must not hold it in RAM (DMT: 40 -> 7 MB a copy).
- Numbers of a window: `_daw-lab/perf-audit` (wincpu, null-test, same-picture), old and new at the same moment, never from two different hours.

## Process
- Every fix is checked on the built plug-in (read back the value, render, test in a host) before it's called done.
- A choice he makes in a mockup page must reach us: the page saves it where we can read it, or says plainly to write the name in the chat (24.12.2026: he marked his pick and it was lost).
- Released means released on Windows AND Mac; say clearly when one side is untested.
- The engine tests run on the Mac too, and check that every wave / mode gives a finite, audible sound. `std::polar` with a negative radius is fine on Windows and NaN on the Mac: write r*cos, r*sin (21.12.2026, an unreleased synth).
- Never only tell the user to close / open / restart something: give the key that does it, beside the message. Closing another program = its own polite close (it asks "save?"), never by force (Center, 21.12.2026).
- A plug-in's own thread is stopped with `stopThread (-1)` and a loop that looks at `threadShouldExit()`, never with a time limit: when the time is up JUCE kills the thread, and one killed while it starts (a scan on a busy computer) hangs the whole DAW (22.12.2026, Vocoder).
- Anything that listens for hits, notes or tempo is measured on real dense loops against their MIDI before it is shown. Made-up test sounds with gaps between the notes passed every check while 56 % of the kicks in real kick + bass loops were missed (22.12.2026, RONE EQ).
- What stands still in a window is drawn once and copied, and the window of a stopped song draws nothing: an open EQ on a stopped project took a whole core before that (22.12.2026, RONE EQ).
- Two windows of one program: the logo AND a key with a word, readable all the time, go to the other window and take along what he is looking at; the same key in the same way brings him back (24.12.2026, an unreleased program: he opened the small window and did not know how to reach the big one).
- No `juce::ThreadPool` or `TimeSliceThread` in a plug-in: their destructors kill a thread too (after 500 ms / 2 s), and a search for `stopThread` does not find it. One own thread, `Priority::normal`. Before `stopThread (-1)` end what can block: a web read, a socket, a child process that says nothing (RONE Hook `Stoppable.h`), and start nothing new once closing. Test = close it in the middle of its work, on a busy PC (22.12.2026, DMT, Hook, Wide, Timer).
- A page's own letter or Ctrl shortcut always calls `preventDefault()`: a key the page leaves alone now goes on to the DAW (`Shared/RoneHostKeys.h`), so a shortcut without it would do two things at once (01.01.2027, every plug-in, a customer in Cubase).
