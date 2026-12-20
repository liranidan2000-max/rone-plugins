---
name: sound-variants
description: When Liran says a RONE plugin's sound isn't what he imagined ("זה לא זה", "לא נשמע טוב", "לא מה שהיה לי בראש"), build 3-4 real alternatives behind one switch so he picks by ear in one round, instead of guessing and asking again.
---

# Sound variants - pick by ear, not by explaining

## 1. Pin down what's off (one short question round, Hebrew)
Ask which direction is wrong, with options: character/colour, too much / too little, movement/time,
space/width, attack/transient, low end, top end. Translate his words with `docs/SOUND-DICTIONARY.md`.

## 2. Build 3-4 variants that are really different
- Different algorithms or topologies, not the same one with a nudged number
  (e.g. tape-style vs tube-style saturation; allpass-diffused vs comb reverb; hard vs soft knee).
- Each variant is a full, finished-sounding version - gain-matched to the others (match RMS on the
  test loop) so louder never wins by accident.
- Behind one hidden choice parameter `variant` (A/B/C/D), plus a temporary VARIANT key on the page
  (kit `.rone-seg`) so he switches in his DAW while the loop plays. Name them by what they sound like,
  not A/B/C.
- Render each through the plugin (the preview renderer / engine tests) and check level, clicks and
  CPU before he hears them.

## 3. Hand over
In Hebrew: what each variant is in one line, what to listen for, and the loop you'd suggest.

## 4. After he picks
- Keep the winner, delete the others and the VARIANT key, keep saved projects working.
- Write down WHY it won: the sound word -> what it turned out to mean goes into
  `docs/SOUND-DICTIONARY.md` (marked confirmed, with date and plugin). If it's a general taste rule,
  also one line in `docs/LESSONS.md`.
- If he likes parts of two variants, the next round is 2-3 blends of those two - still one switch.
