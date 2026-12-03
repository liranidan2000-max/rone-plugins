# RONE Delay — work notes

## Open
- [ ] 03.12.2026 — "שברגע שאנחנו באינפיניטי, בפידבק, עד הסוף ... יהיה אותו ווליום אחיד. לא יהיה דעיכה" → FEEDBACK 100 % (HOLD) must loop at a constant level forever: no loss from the loop filter / SAFE knee / any gain < 1 in HOLD, and no run-away either. HOLD loop = unity, filter/SAFE once on the way in; old projects keep the old decay (hidden `hold_flat`, off when the saved state lacks it). **DEV 1.5.0.1 (RoneDelay 764b277, local), waits for his FL check.**
- [ ] 03.12.2026 — "להיפטר מכל הסקשן הזה (ONE HIT → WHAT YOU HEAR) ... ה-width צריך למצוא לו מקום אחר ... להרחיב את הפילטר ... לראות את התדרים שמתנגנים, כמו בפרוקיו" → remove the echo map, move WIDTH elsewhere, the HP/LP strip takes the space, a live spectrum of the signal drawn faintly behind the filter curve. WIDTH = small knob after DUCK; strip 44 -> 104 px; input spectrum (grey) + echo spectrum (champagne line). **DEV 1.5.0.1 (RoneDelay 764b277, local), waits for his FL check.**
- [ ] 03.12.2026 — "זה נראה כמו כפתור. חבר ... בא ללחוץ עליהם וזה לא עובד ... זה אמור להיות כמו מנורה" → the DUCKING status (and any other read-only status) must look like a lamp, not a toggle switch; real switches stay switches. REST ON STOP, SAFE, DUCKING were all read-only -> all three are lamps now; KILL / HOLD / 100% WET stay keys. **DEV 1.5.0.1 (RoneDelay 764b277, local), waits for his FL check.**
- [ ] 03.12.2026 — "שיהיה לפחות אפשרות של מנעול רק על ה-wet ... לעבור בין פריסטים שונים ... שזה תמיד יהיה נעול" → a lock on WET: preset changes leave WET untouched while locked; padlock like Iron's MIX lock; saved with the project. lock in the state (`wetLock`), presets AND MACRO recall skip WET. **DEV 1.5.0.1 (RoneDelay 764b277, local), waits for his FL check.**

## Done

- [x] 11.11.2026 — "פידבק צריך להיות טיפה יותר חזק... ב-50 הוא יהיה יותר ארוך" → FEEDBACK knob = curve 1-(1-k)^2 (50 % -> 0.75 a repeat, was 0.5; 100 = HOLD), presets re-mapped to keep their sound → 1.2.2
- [x] 11.11.2026 — defaults on open: FEEDBACK 50, SEND 100, WET 100, DUCK 30 → 1.2.2
- [x] 11.11.2026 — "נכנסתי על המקרו, שמירות, אבל לא נשמר לי כשפתחתי פרויקט חדש" → MACRO 1-4 are global now (%APPDATA%\RONE\RoneDelay\macros.json), the same in every project and instance → 1.2.2
- [x] 01.11.2026 — "כאן בפילטר יש יותר מידי טקסט משהו לא מסודר בעין" → the HP/LP strip stacked HP 200 / 12 dB/oct, LP 8.0k / 12 dB/oct, the "DRAG HP/LP · WHEEL = SLOPE" hint and the 100 / 1k grid on the curve → one label per handle, slopes only while pointing at the strip, hint → tooltip → 1.1.1 / RoneDelay e4a0571
- [x] 01.11.2026 — "במצב DUAL אני מעדיף שזה יראה שתי עיגולים זה יותר נוח לכוון מאשר לעבור בין דף לדף" → DUAL shows two TIME dials (LEFT / RIGHT) side by side instead of the L|R page switch → 1.1.1 / e4a0571
- [x] 01.11.2026 — "השורת פריסטים לא נפתחת היא רק מעבירה פריסט שלוחצים עליה, ובכללי צריך להיות שם פריסטים טובים מסודרים לפי קטגורות" → the name opens a list by category (VOCAL / RHYTHM / SLAP / DUB / SPACE / DUAL / FX), 30 presets, arrows still step → 1.1.1 / e4a0571 (the new presets still need Liran's ears)
- [x] 01.11.2026 — "כאן במקום הנתון הזה אולי לעשות תמספרי MACRO שלנו לשמירה שם" → MACRO 1-4 snapshot keys replace the LENGTH · REPEATS chip, saved with the project (click empty = save, click full = recall, hold = save over, right-click = clear) → 1.1.1 / e4a0571
