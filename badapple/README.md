# BadApple: the "Bad Apple!!" video on the fx-CG100

The whole 3:39 video, black and white, 30 fps, no sound (the calculator has none).
148 x 111 pixels shown at 2x (296 x 222, centred, black border).

**Not run on a calculator yet.** Checked on the host and in the SH4 simulator only.

## Make it

The video and `BADAPPLE.BIN` are not in git. From the repo root:

    # the video, into badapple/src-video/ (needs a current yt-dlp)
    yt-dlp -f "134/396/243" \
        -o badapple/src-video/badapple.mp4 "https://www.youtube.com/watch?v=FtutLA63Cp8"
    python3 -I badapple/tools/encode.py badapple/src-video/badapple.mp4 badapple/out/BADAPPLE.BIN
    ./build.sh badapple                      # -> badapple/BadApple.g3a

## Copy it

Both files go in the root of the calculator's storage (about 533 KB together):
`badapple/BadApple.g3a` and `badapple/out/BADAPPLE.BIN`. From the HP laptop, calculator
in USB flash drive mode:

    cg100-push desktop:dev/cg100-addins-badapple/badapple/BadApple.g3a
    cg100-push desktop:dev/cg100-addins-badapple/badapple/out/BADAPPLE.BIN

(If `cg100-push` only takes add-ins, copy `BADAPPLE.BIN` by hand.) Then HOME, TOOLS,
BadApple, EXE.

## Keys

| Key | |
|---|---|
| EXE / OK | pause, play on; at the end: play again |
| LEFT / RIGHT | back / on 5 s (to a 5 s mark) |
| BACK / HOME | quit |

The pause and end panel shows screens shown, frames skipped, the slowest file read and
how often the decoder had to wait for a read. After a full run these say how it really
performs. The remote link is off in this add-in (file calls drop an open USB link).

## How it works

**Codec** (`src/codec.h` has the format). XOR + run lengths came to about 2 MB, so each
pixel is instead coded with the LZMA binary range coder, its odds chosen by 12
neighbouring pixels in this frame and the last; one extra bit skips a row that has not
changed. Lossless against the thresholded 148 x 111 frames. 419,286 bytes. Every 150
frames (5 s) a new group starts that needs nothing before it: those are the seek points.

**Player.** The file is read in 32 KB chunks into two buffers, the next one loaded
before it is needed (about one OS file call every 15-20 s). The screen goes out by DMA
(`r61524_display`, as CGDoom does on this panel) while the next frame is decoded into
RAM. The picture follows a real-time clock (`cg_ms()` stops during file reads; the RTC
fills the gap), so a late frame is skipped, not delayed. Stock clock. The largest
allocation is the decoder, 43 KB.

## Tests

    python3 -I badapple/tools/verify.py badapple/src-video/badapple.mp4 \
        badapple/out/BADAPPLE.BIN badapple/out/check    # every frame against ffmpeg
    badapple/tools/hosttest/run.sh                      # the real main.c, simulated calculator
    badapple/tools/simbench/run.sh                      # SH4 instructions per frame

`simbench` needs the 64-bit simulator: `make -C ~/dev/cgdoom-cg100/src/sim sim-tool`, or
`SIM_RUN=<path to sh-elf-run64>`.

`verify.py` needs numpy and Pillow, and compiles the add-in's `codec.c` with gcc: all
6572 frames match pixel for pixel. `hosttest` runs `main.c` and `stream.c` with a fake
screen, keys, clocks and file: normal play, a slow CPU and screen, 400 ms reads, a CPU
too slow for 30 fps, the keys, and a missing, truncated or unreadable file. It checks
every screen's pixels, and that VRAM is never written, nor the file read, while a screen
transfer is running. Its timings are set by the test, not measured.

## Frame rate estimate

Measured in the GDB SH simulator (same `codec.c`, `-m4-nofpu -O2`; its output matches
the host decode):

| SH4 instructions per frame | mean | busiest second | worst frame |
|---|---|---|---|
| decode | 0.82 M | 1.22 M | 1.23 M |
| 2x blit | 0.15 M | | |

**Estimated, not measured:** the clock (118 MHz, the OS clock, itself a guess in
CGDoom's `docs/PLATFORM.md`), 1.3 cycles per instruction (the simulator has no caches),
about 13.5 cycles per uncached VRAM write, 11 ms per screen transfer. The transfer also
takes some memory bus time from the decoder.

| | decode | alongside it: transfer | then: blit | total of 33.3 ms |
|---|---|---|---|---|
| typical frame | 9 ms | 11 ms | 5 ms | 16 ms |
| busiest frames | 14 ms | 11 ms | 5 ms | 19 ms |

So 30 fps is expected: decoding could be twice as slow as estimated and still just fit. Each file
read stops everything for its duration, so expect a frame or two skipped every 15-20 s.
If decoding were slower than 33 ms a frame, the player could not stay in time (frames
depend on each other, so decoding cannot be skipped) and would turn jerky.
