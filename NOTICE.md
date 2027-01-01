# What Tadpole is made of

For firmware **v0.1.2**.

Copyright (C) 2026 twostiffs, for Tadpole's own code. Tadpole as a whole is GPL-3.0-only ([LICENSE](LICENSE)). It contains or builds on the work below. The other licences' full texts are in [LICENSES](LICENSES).

| Part | By | Licence | Where in Tadpole |
|---|---|---|---|
| [fm1-base](https://github.com/charlesvestal/fm1-base) at `0a31f39` | Charles Vestal and the contributors in its CREDITS.md | MPL-2.0 | the platform, in the firmware; the editor's link to the FM-1, and what its sound runs on in the browser (`web/emu`), and the web emulator with it; the screen's brightness, from its later `a40f9e8` (`patches/fm1-base/0003`) |
| [felucca-bsp](https://github.com/hugelton/felucca-bsp) at `7a9d4da` | Leo Kuroshita, Hügelton Instruments; USB host by Adrien Tibi and Kerem Kilic; the second core by Kerem Kilic, with Charles Vestal; others in its NOTICE | MPL-2.0 | the chip's drivers, in the firmware |
| [KOI](https://github.com/ephemeralwaves/koi-fm1) | ephemeralwaves | GPL-3.0-only | `app/shapes.c`, `app/dsp/dsp_util.h`, the USB start-up in `app/app.c`, the build scripts |
| [murmur](https://github.com/substatica/murmur-fm1) | murmur contributors | GPL-3.0-only | the USB sound card input: `patches/bsp/0001`, `patches/fm1-base/0001`, the start-up in `app/app.c` |
| [JIANT FM](https://github.com/juanjiant-bit/JIANT) | Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant), on Leo Kuroshita's Felucca | GPL-3.0-only | what murmur's sound card input was ported from |
| [JieLi AC79 SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK) at `d179b44` | Zhuhai Jieli Technology Co., Ltd. | Apache-2.0 | three unmodified files in every `.fwsc`: `uboot.boot`, `cfg_tool.bin`, `eq_cfg_hw.bin` |
| [Emscripten](https://github.com/emscripten-core/emscripten) and [musl](https://musl.libc.org) | the Emscripten authors; Rich Felker and others | MIT | the C library in the `app.wasm` of the editor and the web emulator; not in the firmware. The licence is in both pages too |
| Barlow Semi Condensed | The Barlow Project Authors | SIL OFL 1.1 | the text on the screen, in the editor and the web emulator (with its licence) and in the manual's pictures and the printed sheets |
| [VSCO 2 CE](https://github.com/sgossner/VSCO-2-CE), [VCSL](https://github.com/sgossner/VCSL) | Versilian Studios | CC0 1.0 | what SAX, STRINGS and BRASS were measured from, and what PAN FLUTE was set to sound like (none of it is in Tadpole) |
| [Salamander Grand Piano](https://github.com/sfzinstruments/SalamanderGrandPiano) | Alexander Holm | [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/) | what PIANO's settings were measured from; no recording is included |

The source of the MPL-2.0 parts is at the links above, at those commits; `tools/fetch_platform.sh` fetches it, and the changes to it are in `patches/`. Tadpole's own changes to those files are offered under MPL-2.0 as well as GPL-3.0-only. murmur's patches, which contain code from JIANT FM, are GPL-3.0-only.

Not made or endorsed by M-VAVE, Maywa Denki, CUBE or any of the above.
