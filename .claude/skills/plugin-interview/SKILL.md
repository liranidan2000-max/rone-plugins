---
name: plugin-interview
description: Interview Liran before building a new RONE plugin or a big new feature, write an approved spec to docs/specs, then build from it. Use for "new plugin", "יש לי רעיון לפלאגין", "פלאגין חדש", or any new plugin idea given as a short prompt.
---

# Plugin interview -> spec -> build

Goal: remove the ping-pong. Everything Claude would otherwise guess is asked once, up front,
and written down. Liran approves the spec before a line of code is written.

## 0. Prepare (silent, before the first question)
1. Read `docs/LESSONS.md`, `docs/SOUND-DICTIONARY.md`, `Shared/ui/README.md`.
2. Find the 1-2 existing RONE plugins closest to the idea (same family: delay, reverb, clipper,
   sampler...). Skim their `docs/work-notes/<Plugin>.md` - their Done notes are Liran's past corrections.
3. Copy `docs/specs/TEMPLATE.md` to `docs/specs/<PluginFolder>.md` and pre-fill what you already know.

## 1. Interview (Hebrew, in rounds)
- Ask with the question tool (multiple choice + free text), at most 4 questions a round, 3-5 rounds.
  Offer concrete options built from LESSONS and the closest plugins - he answers faster by picking.
- Never ask what LESSONS or the dictionary already answer. State it as a default he can change.

Rounds, in order:
1. **Idea** - what it does in one sentence, who uses it (beginner / pro), on what (vocals, drums, bass,
   bus, master), the one moment it should make him smile. Reference plugins or tracks, if any.
2. **Sound** - ask him to describe the sound in his own words. Translate EVERY descriptive word into DSP
   terms using the dictionary (or your best guess, marked as a guess) and ask him to confirm or correct
   each one. Example: "'חם' = גלגול רך של הגבוהים מעל 8 קילוהרץ ועוד סטורציה עדינה - נכון?"
   Ask for a reference sound if he has one. Agree on measurable targets (tail length, max boost,
   latency, CPU, mono-safety) where they exist.
3. **Controls** - the hero control, then every knob/key: name, range, default, curve (what 50 % should
   feel like), what is a lamp vs a key, what locks across presets. Propose the list; he edits.
4. **Look** - layout from the kit pieces (hero XL knob? strip? display?), neon colour, what is visible
   vs tooltip. Offer to draw a quick mockup if the layout isn't obvious.
   Always ask for the SIGNATURE too: the one 3D character or object that reacts to the sound and that people
   remember online. The first mockup already has 3 different ones moving in it (Liran 24.12.2026: "beautiful but cold").
5. **Presets & edges** - preset categories, defaults on open, oversampling default, stereo/mono, what
   saves with the project vs globally.

## 2. Spec
Fill `docs/specs/<PluginFolder>.md` completely. Words he confirmed go into `docs/SOUND-DICTIONARY.md`.
Show him a short Hebrew summary of the spec (not the file) and ask for one explicit approval.
Open questions stay open in the spec - don't invent answers.

## 3. Build from the spec
1. Scaffold the plugin the way the closest existing plugin is built (CMake, Shared/, the UI kit,
   licence gate, crash reporter, versions.json entry) - copy the pattern, don't reinvent.
2. Where the spec's sound has more than one plausible reading, build it as variants from the start:
   follow `/sound-variants`.
3. Before showing him anything: build, run the engine tests, render audio through it, check the spec's
   measurable targets, render the UI headless and look at the screenshot. Fix what fails first.
4. Hand over with: what to listen for, which variant switch to try, and what is still open.

## 4. After his feedback
- Plugin-specific fixes -> `docs/work-notes/<PluginFolder>.md` (existing format).
- Anything that would also hold for the next plugin -> one line in `docs/LESSONS.md`.
- Update the spec so it always describes the plugin as it is.
