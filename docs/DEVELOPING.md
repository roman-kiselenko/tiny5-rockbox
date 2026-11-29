# Working on the code

Build and install step by step: [README](README) — this file is about the
build types, testing changes, and releases.

## Build types

The MIPS cross-compiler is built once with `tools/rockboxdev.sh`
(`RBDEV_TARGET=i`) and lives in `~/rockbox-toolchain`. Configure outside the
source tree, one directory per build:

```bash
../tools/configure --target=erosqnative --type=n   # firmware
../tools/configure --target=erosqnative --type=s   # simulator (libsdl2-dev)
../tools/configure --target=erosqnative --type=w   # warble, the codec test tool
```

`--type=a<opts>` builds advanced variants: `l` logf, `i` logf to serial,
`d` debug, `u` USB serial, `m` small C library, `x` LTO. Profiling (`p`) does
not build on MIPS, and it is broken upstream too.

## Testing a change in the simulator

The simulator runs the same code with the same screens, and can be driven from
a key script: point `RB_SCRIPT` at a script and `RB_SHOTDIR` at a directory,
run it headless, and it writes a PNG per step.

```bash
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
  RB_SCRIPT=../ci/smoke.script RB_SHOTDIR=./shots timeout 60 ./rockboxui
```

Commands are `wait`, `press`, `hold`, `wheel`, `usb`, `headset`, `shot` and
`quit` (`uisimulator/common/sim_script.c`). Its virtual SD card is the
`simdisk/` directory in the build directory — put test music there. Create the
shot directory first: the script writes with host `fopen`, and the simulator
just prints "cannot write" if it is missing.

Simulator keys: arrows = scroll wheel / previous / next, Enter = centre,
Backspace = back, Insert = menu, PgUp/PgDn = volume, Esc = power.

### The screenshots in docs/screens

`ci/screens.sh` regenerates them. From the simulator build directory:

```bash
../ci/screens.sh                # dark and light
THEMES="nord gotham" ../ci/screens.sh   # a one-off look
```

It shoots the two screens the README shows — Home, then Now Playing after the
script plays a track through the file browser — for every palette in `THEMES`,
then `ci/scaleimg.py` upscales the 320×240 shots 4× to 1280×960 — the UI font is
9 px, and at native size the text is unreadable in the docs — writing
`docs/screens/<palette>/home.png` and `now-playing.png`. `SCALE=2 ../ci/screens.sh`
keeps the raw double. The palette is set in `simdisk/.rockbox/config.cfg`, so
trying another needs no change to the script.

The test library decides how good the shots look. Now Playing needs a cover the
decoders can read: an embedded JPEG in the MP3, or `cover.jpg` / `cover.jpeg` /
`cover.bmp` next to the track. Rockbox has no PNG decoder, so an album whose ID3
`APIC` is a PNG gets the clef placeholder instead of art — useful for testing the
placeholder, useless for a screenshot. `ci/screens.sh` refuses to run with no
music in `simdisk/music`.

Nothing else is shot on purpose: the remaining screens are the same rows drawn
by the same widget. The lock screen can be caught, but only deliberately —
Power locks the keys, and the next key press brings the lock screen up and keeps
it there until Power is pressed again, which is the moment to shoot:

```text
wait 12000
press power     # lock
press play      # any key shows the lock screen and waits
wait 1000
shot lock
quit
```

With nothing playing it shows the clef square; with a track it shows that track's
cover, so the same script through the file browser gives the art version.

Settings in `simdisk/.rockbox/config.cfg` are read exactly as on the player, by
their config names: `theme: nord`, `selection style: minimal`, `font: kodemono`.

## Fonts

`tools/convbdf` turns a `.bdf` into a Rockbox `.fnt`; it reproduces the
committed Tiny5 face byte for byte:

```bash
cc -O2 -o /tmp/convbdf tools/convbdf.c
/tmp/convbdf -f fonts/newui/08-Tiny5Mono.bdf     # writes 08-Tiny5Mono.fnt
```

`tools/convttf` reads a TrueType font with FreeType (needs libfreetype-dev) and
makes the other faces: Kode Mono from `fonts/KodeMono-Regular.ttf`, and the CJK
faces `fonts/newui/mkfonts.sh` generates when a Chinese/Japanese/Korean build is
wanted. Check the result's height with the header — the size field is at offset
6 of the `.fnt`:

```bash
od -A n -t u1 -j 6 -N 2 fonts/newui/14-KodeMono-Regular.fnt | tr -d ' '   # 14
```

Every face in `fonts/newui/` is installed on the card, and the one the UI draws
with is picked by the `newui_font` setting (`font: tiny5|kodemono` in
`config.cfg`). Names follow the glyph height in pixels, per the rules in
[fonts/README](../fonts/README). A codepoint the selected face does not have
falls back to the font's default glyph, which is why Tiny5 Mono — the face that
carries the transport and status symbols — is the default.

## Marks from the logo

The clef that stands for an album with no cover and the boot splash are drawn,
not blitted. `tools/svg2poly.py` (stdlib only) flattens the
SVG paths in `docs/logo` into polygons, normalises them into a 1024 box and
prints the geometry the tree ships:

```bash
python3 tools/svg2poly.py docs/logo/rockbox-clef.svg --paths path24 \
    > apps/newui/clef_geometry.h
python3 tools/svg2poly.py docs/logo/rockbox-icon.svg \
    > apps/newui/logo_geometry.h
python3 tools/svg2poly.py docs/logo/rockbox-icon.svg --preview 80   # check it
```

`apps/newui/ui_mark.c` fills each path even-odd (a ring inside another is a
hole), paths in the order the drawing has them, sampling every pixel row on
four sub-scanlines for anti-aliasing. Regenerating a header is a one-command
change; no screen code is touched.

## The commit gate

A change is good when the fresh builds pass — firmware, simulator and warble —
with no new warnings. For pure cleanups, `mipsel-elf-size rockbox.elf` and the
`.codec` sizes must be unchanged; only the version string may differ. Every
screen is checked in the simulator screenshots before it goes on the device;
that is how `docs/screens/` is produced.

## Releases and CI

Pushing a tag `vX.Y.Z` (or running it from the Actions tab with a tag input)
runs `.github/workflows/release.yml`: it builds `--type=n`, renames
`rockbox.zip` to `rockbox-vX.Y.Z.zip` and uploads it to the tag's release,
creating the release if the tag has none (the `rockbox-h2-` prefix was dropped
from v0.0.3). The description comes from
**`docs/releases/<tag>.md`** — one notes file per tag, listed in
[RELEASE_NOTES.md](RELEASE_NOTES.md). A description typed by hand is left alone;
the workflow only rewrites a body that is empty or that it wrote itself. Write
the notes before tagging, since the workflow checks out the tag. The build keeps
its plain revision string (`rNNNNNNNNNN-YYMMDD`): the tag is carried separately as
`RBRELEASE` and appears on the splash as `Tiny5 UI: vX.Y.Z`.

`.github/workflows/ci.yml` builds firmware, simulator and warble on every push
to `master`; the simulator smoke test is `ci/smoke.script`, and its screenshots
are uploaded as the `sim-screenshots` artifact.
