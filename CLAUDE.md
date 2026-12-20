# RONE PLUGINS monorepo - how we work here

Liran's goal: a new plugin lands close to right on the first build, and every
correction he makes is made once - never again in the next plugin.
Talk to Liran in Hebrew (Hebrew and English never on the same line).

## Read before any plugin work
- `docs/LESSONS.md` - Liran's standing rules (taste, UI, sound, defaults). They win over your own defaults.
- `docs/SOUND-DICTIONARY.md` - what his sound words mean in DSP terms ("warm", "wide", "aggressive"...).
- `Shared/ui/README.md` - the RONE UI kit. Build every page from the kit; never hand-roll a knob, key, menu or preset bar.
- `docs/work-notes/<PluginFolder>.md` - the open notes of the plugin you touch.

## New plugin = interview first
Never start a new plugin (or a big new feature) from a one-line prompt.
Run the `/plugin-interview` skill: interview -> `docs/specs/<PluginFolder>.md` -> Liran approves -> build.

## Sound he doesn't like = variants, not guesses
When the sound is "not it", do not tweak and ask again. Run `/sound-variants`:
3-4 real alternatives behind one switch, he picks by ear in one round.

## Every correction becomes a rule
When Liran corrects something that would also be true for another plugin
(a look, a default, a knob curve, too much text, how a control should behave),
fix it AND append one line to `docs/LESSONS.md` in the same session, with the date and the plugin it came from.
A sound word he defines or confirms goes into `docs/SOUND-DICTIONARY.md`.
Plugin-specific notes keep going to `docs/work-notes/` as before.

## Check before you show
- UI: render the page headless and look at the screenshot yourself before telling him it's ready.
- Sound: render audio through the plugin (`tools/preview-render`, engine tests in `<Plugin>/tests`) and
  check level, clicks and the measurable targets of the spec before he listens.
- His ears are the last check, not the first.

## Never commit
`.claude/settings*.json` and anything under `.claude/` except `.claude/skills/` (crash-report token).
