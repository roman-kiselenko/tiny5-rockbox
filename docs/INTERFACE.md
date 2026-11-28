# The interface

A summary of what is on screen and how it is driven. The design in full — the
grid, colours, fonts, rows, motion and every screen — is in
[newui/PLAN.md](newui/PLAN.md).

Everything on screen is drawn by hand in C (`apps/newui/`): Home, Now Playing,
Cover Flow, the file and database browsers, playlists, the settings menus, the
System screens, the lock screen, pop-ups, the on-screen keyboard, the USB
screen, the status bar and the boot animation. It is a text-first layout in one
monospace face at a time — Tiny5 Mono at 9 px by default, Kode Mono at 14 px —
with 16 px rows, a 22 px status bar in the page's own colour, nothing but the
covers as graphics, and no rules or borders: bands are separated by colour only,
the way a terminal does it.

## Screens

- **Boot**: the Rockbox icon, cut from the logo's outline, fades in over 2 s in
  the bottom-left corner at half the screen height; the two rows above it read
  `Rockbox: <build revision>` and, in grey, `Tiny5 UI: <release tag>` — the tag
  the tree is on (see `docs/RELEASE_NOTES.md`). It holds a second before the
  first screen.
- **Home** is the root screen: Now Playing (or resume), Music (the tag
  database), Cover Flow, Files, Playlists, Bluetooth, Settings, System. Along
  the bottom edge, in grey, the music database: its number of tracks and their
  total playing time, or a note that it is not built yet.
- **Cover Flow**: albums as covers in a row, the centre one facing you and the
  others turned towards it with a reflection, animated by the wheel. Centre
  opens the album; a song starts the album from it. Music keeps playing while
  you browse.
- **Album art in lists**: rows with covers are two lines (name plus artist or
  album). Covers are decoded once and kept as pre-scaled thumbnails in
  `.rockbox/newui/thumbs`, with a small RAM cache — JPEG decoding on the fly is
  too slow on the X1000. Where an album has no cover, the row and Cover Flow
  show the Rockbox clef on a recessed square.
- **Now Playing**: the cover centred at the top, the track as text (title,
  artist, album, "3 of 12 · shuffle", codec + bitrate + sample rate), and one
  progress line at the bottom. An album with no cover keeps that square and
  shows the clef in it. Changing the volume shows a volume band in place of the
  progress for a moment. Press Centre twice (or hold it) to scrub with the
  wheel.
- **Scrolling**: the wheel speeds up as you spin it, and a large letter shows
  while fast-scrolling a list.
- **Looks**: Dark, Light, Nord, Gotham, Rose Pine, Tokyo Night, One Light or
  GitHub Light theme (the same layout, `Settings › General › Display`), Classic
  or Minimal selection, the UI font, and an optional status bar clock. The
  accent is part of the theme, not a separate choice. The status bar shows
  the play state, clock, Bluetooth and the battery as a number (red under 20%,
  with a `+` while charging — no `+` once the charge limit is reached, because
  charging has stopped).

## Controls

| Key | Lists and menus | Now Playing |
|---|---|---|
| Wheel | Move the selection (faster the harder you spin) | Volume |
| Centre (PLAY) | Open the selection | Play/pause; a second press, or a hold, scrubs with the wheel |
| Prev / Next | One item | Previous / next track; held, seek |
| Back | Up one level; held, jump to Now Playing | Back to where you came from |
| Menu | The menu | The on-play menu |
| Vol+ / Vol− | Volume | Volume |
| Power | Locks the keys and turns the display off, from any screen; one press wakes it | the same |

## Fonts and languages

**Settings › General › Display › Font** picks the face for the whole interface:

- **Tiny5 Mono** (9 px tall, SIL OFL 1.1) —
  [Gissio/font_Tiny5Mono](https://github.com/Gissio/font_Tiny5Mono) — the
  default. It is the only face with the transport and status glyphs the status
  bar and the menus use (⏵ ⏸ ⏹ ⏩ ⏪ ⏺ 🔒, `BT`, the `>` chevron), so it is the
  safe choice.
- **Kode Mono** (14 px) — [Kanek/KodeMono](https://github.com/Kanek/KodeMono) —
  taller and more even. It has no glyphs for those symbols, and no Cyrillic: with
  it selected, the status-bar and row marks fall back to the font's default glyph
  and Cyrillic text does not read.

Tiny5 Mono covers Latin, Greek, Cyrillic and IPA, so Russian and other Cyrillic
text displays, using Rockbox's normal language files and codepages; Kode Mono is
Latin plus a few Greek and math symbols. Rows stay 16 px either way; only the
glyph height changes, so switching a face reflows nothing. (The v1.1 build of the
base repo still draws everything in Noto Sans CJK, the UI font before the switch
to Tiny5.)

The faces are committed as `.fnt` — `fonts/newui/08-Tiny5Mono.fnt`, converted
from `08-Tiny5Mono.bdf` with `convbdf`, and `fonts/newui/14-KodeMono-Regular.fnt`,
converted from `fonts/KodeMono-Regular.ttf` with `convttf` — so a normal build
needs no FreeType.

**CJK is not supported yet.** The Noto Sans CJK JP faces (14/18/20/22/40 px,
SIL OFL 1.1) from an earlier iteration of the UI are no longer in the tree —
they were 27 MB on the card and nothing used them. `fonts/newui/mkfonts.sh`
still generates them from Noto Sans CJK with `tools/convttf` (needs
libfreetype-dev) as the starting point for a Chinese/Japanese/Korean build.
Fonts accepted in this tree follow the rules in [fonts/README](../fonts/README).
