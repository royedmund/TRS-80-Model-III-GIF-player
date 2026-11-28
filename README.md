# TRS-80 Model III GIF Player

> [!IMPORTANT]
> **Original application by George Phillips — all credit for the original GIF/CMD viewer, native Z80 GIF decoder and innovative TRS-80 graphics techniques belongs to George.**
>
> First released on 28 May 2016. Thank you, George, for developing this remarkable application, sharing the source code and continuing to push the capabilities of the TRS-80.
>
> **Original project and download:** [George Phillips — GIF Viewer for TRS-80](https://www.48k.ca/gif.html)

## About this project

This independent project focuses on the 48 KB TRS-80 Model III. It aims to preserve the original viewer as a reference and investigate extensions for LDOS/TRSDOS, FreHD storage and animation. It is not an official release by George Phillips.

## Original capabilities

- Native Z80 GIF decoding and monochrome rendering.
- Standard 128 × 48 semigraphics and a special 128 × 192 software graphics mode.
- Optional compatible graphics cards.
- Arrow-key panning where supported (not in the 128 × 192 mode); BREAK returns to DOS.
- Experimental direct FreHD SD access in the original development build.

The original viewer also supports other TRS-80 models; this project's development and testing focus is the Model III.

## Getting started

1. Download the original `gif.zip` from [George's website](https://www.48k.ca/gif.html).
2. Clone this repository and place the ZIP in its root.
3. With Python 3 installed, run:

```sh
python tools/import_upstream.py gif.zip
```

This verifies the archive against the supplied 2016 reference and extracts the unmodified source and original executable into `upstream/`. The original archive and extracted files are excluded from Git.

Copy `upstream/gif.cmd` and a test GIF to your Model III DOS disk. At the DOS prompt, use a compatible file specification, for example:

```text
GIF -1 ROBOT/GIF
GIF -3 ROBOT/GIF
```

The first command forces standard graphics; the second selects the software high-resolution mode.

## Building from source

Install [zmac](https://48k.ca/zmac.html), then run:

```sh
cd upstream/src/gif
zmac --zmac gif.z
```

The default source targets a TRS-80 DOS. The original developer's FreHD test configuration uses `dos equ 0` in `gif.z` and a fixed filename in `os_dev.inc`; it is not yet a general SD card browser.

See [trs80gp](https://48k.ca/trs80gp.html) for emulator testing. Verify the DOS build and both display modes on a real Model III, including 50 Hz timing.

## Roadmap

- [ ] Establish a reproducible baseline build and verify it in trs80gp and on real hardware.
- [ ] Add a Model III file-selection interface and FreHD SD browsing.
- [ ] Investigate image scaling, slideshow support and native animated GIF playback.
- [ ] Evaluate a preprocessed animation format for faster playback.
- [ ] Optimise Z80 decode/display timing and document memory usage.

These are proposed enhancements, not features implemented by this repository yet.

## Attribution and licensing

George Phillips is the original author of GIF/CMD. His original source and executable are available from his website. No explicit redistribution licence was found in the supplied archive or original project page; therefore this repository does not redistribute those files or claim to relicense them. The repository's MIT licence applies only to new project-authored material. Permission to redistribute modified upstream code should be established before publishing it.

Related original work: [Breakthrough in TRS-80 Graphics](https://48k.ca/breakthrough.html).

Project maintained by Roy Antaw.
