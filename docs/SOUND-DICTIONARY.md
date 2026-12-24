# SOUND DICTIONARY - what Liran's sound words mean

The gap this closes: he hears a sound in his head and describes it in words; the build has to turn the
words into DSP. Every word he confirms in an interview or a variant round is written here, so the next
plugin starts from his meaning, not a guess.

## Confirmed (his meaning - use as-is)
| Word (as he says it) | Means in DSP terms | Confirmed (date, plugin, how) |
|---|---|---|
| צרימה / harsh (and "like soothe") | a narrow peak that stands above the envelope of the PEAKS around it, 0.7 kHz and up, turned down only while it rings. NOT: harmonics of a clean note, vocal presence, hats ("it should not take big things down, only what is truly harsh"). Test: a clean saw must pass at 0 dB. | 21.12.2026, RONE Max, he approved the new SMOOTH |
| ווקל יבש, ישר, מונוטוני, רציני (hook for the vocoder) | one voice on ONE low note (97 % of the time within 1.5 semitones), left = right, no harmony, no doubles, no room, real silence between the lines. NOT: a tune, a major feel, long held notes. Test: `RoneVocoder/tools/hooks/straight_check.py`. | 22.12.2026, RONE Vocoder, his own three example files |
| ווקל מלוכלך / נקי (hook for the vocoder) | dirty = sound between the harmonics: leftovers of a source split, hiss, room. Clean = a voice made alone, dry, mono, flattened to one C, 4 bars at 120, like Harmor's Tevlo / Eleanor packs. NOT: a voice cut out of a song. Test: `RoneVocoder/tools/hooks/clean_check.py` (14 dB or more). | 22.12.2026, RONE Vocoder |
| חשמלי, חשמול / electric (on a vocal, a synth, a lead) | the short metallic ring of ONE feedback comb tuned to a note of the song, ADDED on top of the untouched dry, wet 30-50 %; its own low and high cut decide which part gets it. NOT: distortion, buzz, bit-crush, or a comb that eats into the dry | 24.12.2026, an unreleased effect: he named the reference and approved the measured match ("זהה") |

## Starting guesses (NOT confirmed - always ask before relying on one)
Generic producer meanings. When he confirms or corrects one, move it to the table above with his version.

| Word | Usual meaning to propose |
|---|---|
| חם / warm | soft roll-off of the top (~8 kHz+), gentle low-order saturation (even harmonics), a little low-mid body |
| בהיר / bright, אוויר / air | high shelf / presence lift (8-16 kHz), faster attack, less top roll-off |
| עכור / muddy | too much 200-500 Hz, smeared low end; fix = cut low-mids, high-pass non-bass parts |
| רחב / wide | decorrelated L/R (short delays, mid/side boost of the side), mono-safe below ~120 Hz |
| עמוק / deep, גדול / big | longer pre-delay and tail, darker tail, more low-mid in the wet signal |
| אגרסיבי / aggressive | harder clipping / odd harmonics, fast attack, upper-mid presence (2-5 kHz) |
| נקי / clean | no added harmonics, linear response, transparent dynamics |
| דביק / glue | slow-attack, low-ratio bus compression, slight saturation |
| פאנצ'י / punchy | transient kept or enhanced (slower attack, fast release), controlled low end |
| חי / alive, תנועה / movement | modulation over time - LFO on filter/pitch/pan, tempo-synced |
| חלומי / dreamy | long diffuse reverb or delay, slow modulation, softened transients |
| עתידני / futuristic, דיגיטלי | bit/sample-rate artefacts, granular, formant / pitch tricks, metallic resonances |
| שמן / fat (a synth line) | the bottom held at one weight while the filter moves, and mono; warm harmonics at 75-520 Hz (body -4 to -7 dB of the whole, 2-5 kHz at -10 to -17); dirt that thickens the middle and rolls off the top, never fizz; dense inside the notes; the gaps are filled by delay / reverb (about -12 to -18 dB under the notes); sides about -15 dB. The opposite is בוסרי / יבש (raw, dry): silence between notes, thin body, sharp top (measured on ~400 presets he pointed to, 24.12.2026) |
