# CG100+

A pixel-exact rebuild of the CASIO fx-CG100 OS (02.20) as an add-in, with A-level maths tools added inside the apps
(exact answers, Working, A-level setups in Equation, Graph&Table, Statistics, Distribution, Recursion ...).
Off with the + toggle in SETTINGS, it behaves like the stock calculator. For revision and homework; add-ins don't run
in Exam Mode.

Runs on a jailbroken fx-CG100 / Graph Math+ (MPM add-in menu). The easy way to install it is the Casio Unlocked app:
https://casio-unlocked.pages.dev

Licence: LGPL-3.0-or-later, with exceptions listed in NOTICE.md.

---

# fx-CG100 add-ins

For the fx-CG100: OS 02.20, MPM 1.1 (`mpm.bin` built from `~/dev/mpm-0220`).
Hardware background: `~/dev/cgdoom-cg100/docs/PLATFORM.md` and `DEVELOPMENT.md`.

    lib/           the shared base every add-in is built on (lib/cg.h is the manual)
    lib/tlb/       code-page protection, copied from CGDoom by lib/tlb/port.py (GPL-2.0)
    lib/fonts/     four fonts as PNG grids, made by tools/mkfont.py
    hello/         the smallest add-in
    demo/          BaseTest: one screen per piece of the base
    tools/         mkfont.py (TTF -> font), mkassets.py (placeholder icons and sprites)

## Build (Threadripper)

    ./build.sh demo                 # -> demo/BaseTest.g3a
    ./new-addin.sh chess Chess      # new add-in from hello/

Toolchain: `~/dev/cgdoom-cg100/toolchain` (sh-elf-gcc 16.2, fxSDK, the CG100 gint fork).

## Put it on the calculator (HP laptop)

    cg100-push desktop:dev/cg100-addins/demo/BaseTest.g3a
    cg100-rm Old.g3a

Calculator plugged in, USB flash drive mode. Both copy/delete, sync and eject.
Then HOME, TOOLS, pick the add-in, EXE.

## Drive a running add-in from the laptop

    cg100-remote shot                    # screenshot of the calculator -> PNG path
    cg100-remote DOWN DOWN OK shot=x.png # press keys in turn, then a screenshot
    cg100-remote hold=RIGHT:800 wait=500 # hold a key, pause
    cg100-remote keys                    # the key names

Works in every add-in built on the base while it runs with the cable in (cg_init() opens
the link; DEL at launch or `cg_remote = false` skips it). It cannot start an add-in or copy
a new build: launching (HOME, TOOLS, EXE) and USB flash drive mode are still done by hand.

## What the base gives an add-in (lib/cg.h)

- `cg_init()` / `cg_quit()`: calculator check, code-page protection, a millisecond clock.
- Keys: `keys_update()` once a frame, then `key_down`, `key_pressed`, `key_released`,
  `key_repeat`; `key_wait()` for menus.
- Text: `font_s`, `font_m`, `font_l`, `font_mono` with Greek and maths symbols;
  `text`, `text_center`, `text_right`, `text_wrap`.
- Screens: `ui_frame`, `ui_hint`, `ui_menu`, `ui_message`, `ui_confirm`.
- Files: `file_read`, `file_write`, `file_size`, `file_delete`; `save_read` / `save_write`
  with a checksum.
- Images: put a PNG in the add-in's `assets/`, list it under `ASSETS` in `CMakeLists.txt`,
  declare `extern bopti_image_t img_<name>;`, draw with `dimage` / `dsubimage` (gint).
  `assets/fxconv-metadata.txt` in demo/ is the pattern to copy. 1-bit transparency.
- Emergency exit from any add-in: hold SHIFT + 7 + 3 + AC for 2 s.
- Safe start: hold DEL while launching (no page pinning).

## Rules that differ from fx-CG50 guides

- Old fx-CG50 `.g3a` files do not run. Only add-ins built with this gint fork do.
- Quit by returning from `main()`. Never `gint_osmenu()`, `gint_poweroff()`,
  `gint_set_quit_handler()`, and never gint's `getkey()` / `keydown()`.
- Screen 396 x 224, colours RGB565: `C_RGB(r, g, b)`, each 0-31.
- Keep big arrays out of globals: static data shares 512 KiB with gint. `malloc` them
  (about 6 MiB free).
- File calls hand control to the OS: never per frame. Redraw the whole screen afterwards.
- 16/32-bit reads from odd addresses crash (address error).
- Binary limit 2 MiB. File names 8.3.

## Licence note

`lib/tlb/` comes from CGDoom (GPL-2.0), so an add-in that links this base is GPL-2.0 if it
is ever given to someone else. For add-ins that stay on your own calculator it changes nothing.
