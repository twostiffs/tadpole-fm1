# Tadpole

**Custom firmware that turns the M-VAVE FM-1 into a fun and playful looper-style groovebox and Otamatone companion.**

Pick a beat, record two loops on top and jam over them. No songs to program, just layers you record live, something that is more pick up and play than a mini DAW. Got an Otamatone or another monophonic instrument? Plug it in and it plays Tadpole's instruments too, slides and all. Afterwards you can open your loops in the web-based editor and change them note by note.

Tadpole is meant for playing around. The screens are simple but there is a fair amount to dig into: two LFOs that can move almost any setting, loops that remember your knob turns and a slicer.

The knobs are set up for playing live. Two of them shape the instrument. The other two turn the filter or any effect setting you pick, such as the size of a reverb or the repeats of a delay. A fifth one fades all the effects in and out. What you pick is saved with the preset.

This is a very vibe coded project, made with [Claude](https://claude.com/claude-code). Maybe it appeals to someone else, maybe it doesn't. Don't take it too seriously.

**[Try Tadpole in your browser](https://twostiffs.github.io/tadpole-fm1/)** · **[Open the editor](https://twostiffs.github.io/tadpole-fm1/editor.html)** · **[Install it on your FM-1](#install-it-on-your-fm-1)**

[![Tadpole's web emulator: an FM-1 to play in the browser](docs/emulator.png)](https://twostiffs.github.io/tadpole-fm1/)

No FM-1? The web emulator is the same firmware, running in your browser. Press PLAY, play the keys and turn the knobs.

![Tadpole's screens](docs/screens.png)

## What it does

- **Instruments:** 16, each with two settings of its own on the knobs. Sax, brass, strings, pan flute, voice, organ, piano, toy piano, pluck, bell, a growling bass, sine, square, saw, an old game chip and an acid bass that slides between notes, with accents where you want them.
- **Knobs:** K1 and K2 turn the instrument's own settings. K3 and K4 turn the filter or an effect setting of your choice. SELECT sets how much of all the effects you hear. Hold a button and the knobs do more: tempo, swing, tuning and scale.
- **Effects:** 13, up to three at a time. Delays, reverbs, chorus, tremolo, overdrive, fuzz, cassette, grains and a resonator.
- **Slicer:** 16 steps in time with the tempo, before or after the effects, with soft or hard edges. Draw your own pattern on the keys or start from one of eleven presets.
- **LFOs:** two with eight shapes, in time with the tempo or free running. They can move the instrument, the filter, the effects and the slicer.
- **Envelopes:** one for how notes begin and end and one that opens and closes the filter.
- **Arpeggio:** 14 chords and 8 patterns.
- **Looper:** two loops of up to 64 steps, each with its own sound and effects. Turns of the instrument's knobs and the filter are recorded too and so are an Otamatone's slides.
- **Long recording:** jam on top of the loops for up to about 5 minutes and keep all of it.
- **Drum machine:** ten beats, each with its own drums. Or make your own beat with rolls, chance and nudge for each step. PUMP makes the rest, or just one loop, duck for a moment at each kick.
- **Scales:** 19 that notes and slides can snap to.
- **[Editor](#open-the-editor):** a page for your computer's browser where you edit sounds, loops and beats and export a jam as WAV and MIDI for your DAW.
- **Otamatone:** connect it through a USB sound card and Tadpole follows your pitch and plays it with the chosen instrument. The sound can come from the FM-1, from the Otamatone or be split: you from the Otamatone, the drums and loops from the FM-1. Anything else that plays one note at a time should work too, such as a synth, a flute or a voice in a microphone.

## Saving your things

- **Presets** keep a sound: the instrument, effects, LFOs, slicer, arpeggio, scale and knobs. There are 17 built in and room for 47 of your own. Number 17, TABULA RASA, is a blank init for you to start from.
- **Loop slots** keep a whole jam: both loops, the long recording, the beat, the tempo and the mix. There are 16. The first one has a loop to try.
- **Backups:** the editor saves all of it to a file on your computer and puts it back.

## Install it on your FM-1

> [!WARNING]
> **Version v0.1.2. You install Tadpole at your own risk.** It is unofficial firmware and something can go wrong, in the worst case so that your FM-1 stops working. Nobody but you is responsible if it does. Make a full backup before you start.
>
> Tadpole has been played on a real FM-1, also with an Otamatone Techno through a USB sound card. Not tried yet: what the Otamatone plays in SPLIT, other Otamatones and instruments, a MIDI keyboard or clock, the web pages on a phone, and the newer FM-1 with a logo under its screen.

You need the [Tadpole file, `tadpole-v0.1.2.fwsc`](https://github.com/twostiffs/tadpole-fm1/releases/latest), a computer and [M-Flasher](https://jvitkauskas.github.io/m-apps/flasher/), a free and unofficial tool for Windows, macOS and Linux. You can also [build it yourself](docs/DETAILS.md#build).

1. Connect the FM-1 straight to the computer, then switch it on.
2. In M-Flasher, click DOWNLOAD MODE. The FM-1's screen may freeze. That is normal.
3. The first time: click BACKUP FULL FLASH, then SAVE FULL BACKUP. Keep both files. They are your way back to the original firmware.
4. Click FLASH FIRMWARE, choose the Tadpole file, then REVIEW & FLASH and WRITE. Don't unplug until it is done.
5. Switch the FM-1 off and on.

To go back, use RESTORE FULL FLASH with your backup.

For an Otamatone you need [a sound card and a splitter](#what-you-need-for-an-otamatone) too.

## Getting started

![The FM-1 seen from above, with its knobs and buttons named](docs/manual/fm1.png)

1. **Switch on.** The tadpole wakes up. In a hurry? Press any key.
2. **Pick a sound.** Turn PRESETS and play the keys.
3. **Bend it.** Turn KNOB 1 to KNOB 4 and hear what happens.
4. **Start a beat.** Press PLAY. For another beat, press SEQ and turn KNOB 1.
5. **Record a loop.** Press HOME, then REC, wait for four clicks and play. After one round you hear it again. To change notes later, record the loop again or use the [editor](https://twostiffs.github.io/tadpole-fm1/editor.html): you can't change single notes on the FM-1.
6. **Add another.** Choose a new sound with PRESETS and press REC again. Pick a third and play on top.
7. **Save the jam.** On the SEQ page, press SAVE, pick one of 16 slots with KNOB 1 and press SAVE again. Loops you have not saved are gone when you switch off.

Lost? HOME takes you to the main screen. Hold it there to undo what you turned.

To keep a sound, press SAVE twice on the main screen. It becomes a preset of your own.

The [quickstart guide](docs/quickstart.pdf) has this with pictures and the [cheatsheet](docs/cheatsheet.pdf) has every knob and button. Both are made to be printed on A4. For more in-depth instructions, read the [manual](MANUAL.md).

## What you need for an Otamatone

A USB sound card with a microphone input, a powered USB-C splitter with a USB charger and a 4-pole 3.5 mm cable. The cable goes from the Otamatone to the sound card, the sound card to the splitter and the splitter to the FM-1.

**Tested**

| | Model | Where to find it |
|---|---|---|
| **Sound card** | UGREEN USB-C to 3.5 mm adapter, model 80154 (AV161), one 4-pole jack | Amazon: [US](https://www.amazon.com/dp/B082WG5VTK) · [Sweden](https://www.amazon.se/dp/B082WG5VTK) · [Germany](https://www.amazon.de/dp/B082WG5VTK) · [UK](https://www.amazon.co.uk/dp/B082WG5VTK)<br>EU: [Hurtel](https://hurtel.com/en/products/ugreen-av161-adapter-for-headphones-mini-jack-3-5-mm-female-usb-c-male-10-cm-gray-164480) · [MobPartStore](https://www.mobpartstore.com/170005-audio-adapter-ugreen-av161-usb-c-to-35-mm-gray.html) · [Galador](https://www.galador.eu/1314-usb-adapters/26473923-ugreen-av161-adapter-usb-c-plug-3-5mm-stereo-socket) |
| **Splitter** | Seminer USB-C OTG adapter, 100 W charging and two USB-C ports (1in2-Dual-Typec-Gray) | Amazon: [US](https://www.amazon.com/dp/B0DCBNGXKG) · [Sweden](https://www.amazon.se/dp/B0DCBNGXKG) · [Germany](https://www.amazon.de/dp/B0DCBNGXKG) · [UK](https://www.amazon.co.uk/dp/B0DCBNGXKG) |

**Unverified.** These should work going by their specifications but nobody has tried them with Tadpole:

- [StarTech USBCAUDIO2](https://media.startech.com/cms/pdfs/usbcaudio2_datasheet.pdf): USB-C sound card with one 4-pole jack.
- [Sabrent AU-UCMA](https://sabrent.com/products/au-ucma): USB-C sound card with two jacks, one for a microphone and one for headphones. Needs a headset splitter between the cable and the sound card.
- Other USB-C splitters that charge and connect a USB device at the same time (OTG with power delivery).

A sound card needs a microphone input with 16-bit sound at 44.1 or 48 kHz. Many USB-C headphone adapters have no microphone input, so check before you buy. Have you tried one? [Tell me how it went](../../issues).

## Open the editor

**[Tadpole editor](https://twostiffs.github.io/tadpole-fm1/editor.html)**

Use Chrome or Edge on a computer. Connect the FM-1, switch it on while holding HOME and press CONNECT FM-1.

## Read more

[Quickstart guide](docs/quickstart.pdf) · [Cheatsheet](docs/cheatsheet.pdf) · [Manual, with pictures](MANUAL.md) · [Changelog](CHANGELOG.md) · [Details](docs/DETAILS.md) · [Tell me how it went](../../issues)

## Thanks and licence

Copyright (C) 2026 twostiffs. [GPL-3.0](LICENSE). Built on [fm1-base](https://github.com/charlesvestal/fm1-base) by Charles Vestal,
[felucca-bsp](https://github.com/hugelton/felucca-bsp) by Leo Kuroshita, [KOI](https://github.com/ephemeralwaves/koi-fm1) by ephemeralwaves and
[murmur](https://github.com/substatica/murmur-fm1), whose USB sound card input came after [JIANT FM](https://github.com/juanjiant-bit/JIANT) by Juan Ignacio Antonucci.
Acoustic instruments measured from CC0 recordings by Versilian Studios, the piano from the Salamander Grand Piano by Alexander Holm (CC BY 3.0).
Everything Tadpole is made of: [NOTICE.md](NOTICE.md).

Not made or endorsed by M-VAVE, Maywa Denki or CUBE.

**Enjoying the firmware? Optional coffee link below**

<a href="https://www.buymeacoffee.com/twostiffs" target="_blank">
  <img src="https://cdn.buymeacoffee.com/buttons/v2/default-yellow.png" alt="Buy Me A Coffee" style="height: 60px !important;width: 217px !important;" >
</a>
