# RONE Reverse Reverb — work notes

## Open
- [ ] 24.12.2026 — seen while filming (not from Liran): while a file is dragged over the plugin, "Drop Audio File Here" is drawn on top of "Drag & drop an audio file to begin", two lines over each other. `nativeDragEnter` shows `#drop-overlay` and leaves `#no-sample-msg` on; hide it while the overlay is up
- [ ] 04.11.2026 — "פתחתי אותו עכשיו, הוא ממש תקוע. לפעמים הוא יפתח עם מסך לבן" → RR opens very stuck, sometimes on a white screen. See also Shared.md (same date). White and black part fixed there. "Stuck" NOT reproduced: DEV 1.3.0 outside FL opens like Clipper, Stutter and Stucker (editor 450-494 ms), one 154 ms stall in 2 runs; WebView2 profile 135 MB. Needs a look inside FL.

## Done
