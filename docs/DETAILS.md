# TADPOLE: the details

For firmware **v0.1.2**.

A fun and playful looper-style groovebox for the M-VAVE FM-1: sixteen voices, thirteen effects, drum beats, two loops and a long recording on top. Plug in an Otamatone Techno (or Neo) or another monophonic instrument through a USB sound card and a
tadpole sings what you play, slides and all, out of the FM-1, out of the Otamatone itself, or split between them.

**Status.** It has run on a real FM-1, also with a sound card and an Otamatone Techno: sound in the Otamatone's own speaker, slides in loops, LOAD at most 86 % with a beat, two loops and a pitch to follow, no crackles. Not tried: what the card plays in SPLIT, a MIDI keyboard or clock, the web pages on a phone. All tries were on one FM-1 without a logo under its screen (most likely P25Q80 flash); the newer kind, with the logo (UC25HQ80), has not been tried, though fm1-base supports it.
It builds with the chip's own compiler, and the sound engine, the screen and the USB logic pass their tests on a PC. Make a full flash backup before you install it.

[MANUAL.md](../MANUAL.md) is the short manual.

## Install

With [M-Flasher](https://jvitkauskas.github.io/m-apps/flasher/), a free, unofficial tool for Windows, macOS and Linux.
At your own risk; button names as in version 0.13.0.

1. Connect the FM-1 straight to the computer with a USB data cable, without the splitter, then switch it on.
2. Click DOWNLOAD MODE. The FM-1's screen may freeze: that is normal.
3. Click BACKUP FULL FLASH, then SAVE FULL BACKUP... Keep the two files it makes together.
4. Click FLASH FIRMWARE, CHOOSE FILE (tadpole-v0.1.2.fwsc, or the version you have), REVIEW & FLASH, then WRITE. Do not unplug or switch off until done.
5. Switch the FM-1 off and on.

To go back: RESTORE FULL FLASH and your backup. To update Tadpole later: plug the computer in first, then switch the
FM-1 on (or hold HOME while it starts), so the port stays the computer's.

## Play

| Control | What it does |
|---|---|
| **ALGORITHM** | the instrument |
| **K1, K2** | its two settings |
| **PRESET** | one of the presets (17 built-in ones, then up to 47 of your own) |
| **SAVE** | keep what you have as a preset of your own: on a built-in one a new one, else K1 or PRESET chooses which to replace, or a new one after the last; SAVE again does it (within 10 s), HOME cancels. Held: straight to a new one. Then back to the page it was pressed on. On the SEQ page: the 16 slots. SELECT there: REPLACE, NEW or DELETE (the built-in ones are never replaced or deleted) |
| **FX** | the effects' page (below); again: the slicer's; again: back. Held: what K3 and K4 turn |
| **K3, K4** | a low-pass filter: CUTOFF (full: open) and RESONANCE; or any setting of an effect there is, chosen with FX held |
| **SELECT** | how much of all the effects is heard: one for all presets, at 100 % at power-on, never saved. It scales what the LFOs do to the effects' AMOUNT too, so that 0 is dry |
| **GLO** | the settings (below); again: back |
| **REC** | records a loop (below). Held: which, and how |
| **PLAY** | starts and stops the drums and the loops. Held: K1 the tempo, a BPM a click, K2 swing; REC tapped meanwhile: the tempo |
| **LFO** | the two LFOs' page (below); again: back |
| **ENV** | the amp envelope's page (below); again: the filter envelope's; with ACID again: its accents; again: back |
| **ARP** | the arpeggio's page (below); again: back |
| **SEL** | holds what sounds; again: lets go |
| **SEQ** | the sequencer (below); again: the mixer; again: back |
| **EDIT** | on the main screen: snap to the scale, on or off; held: K1 the scale, K2 how hard, a key the root. On the FX and LFO pages: SYNCED or FREE; on the slicer's: before or after the effects; on the SEQ page: the drum machine, or a loop's effects; in the mixer, held: K1 PUMP |
| HOME | back to the face; held a second: the preset again, as it was saved |
| OCT- / OCT+ | lower, higher |
| Keys | sing too, with no Otamatone needed |
| MASTER | volume, in both places |

**Effects.** Up to three, one after another, the sound going from the top one down. On the FX page SELECT chooses a place, K1
picks its effect (or none; echoes, reverbs, movement, dirt, the odd ones: `FX_ORDER`), K2 is how much, K3 and K4 its own two settings. The same effect may be used twice. The filter comes before them.

**Tempo.** One for everything, 40 to 240 BPM. Hold PLAY and tap REC in time: from the second tap on it follows your last four. Or hold PLAY and
turn K1, on any page. A delay's TIME and a tremolo's SPEED are notes of it, a click for the next one: 1/16, 1/8 triplet,
1/8, 1/4 triplet, 1/8 dotted, 1/4. That is SYNCED. EDIT on the FX page makes the chosen effect's time FREE (EDIT lights): any time from 92 to 732 ms, from
the one it had; EDIT again: the nearest note. A note that does not fit an effect's memory (0.73 s) becomes the next shorter one: 1/4 needs
82 BPM or more, 1/8 dotted 62.

**LFOs.** Two, on the page LFO opens: SELECT chooses one, K1 its TARGET (the instrument's settings, CUTOFF, RESONANCE, and AMOUNT and both settings
of each effect there is), K2 AMOUNT (all the way: half the target's range to each side of where it stands), K3 SPEED, K4 SHAPE (sine, triangle, up, down,
square, random, HUMAN: another value for each note, mostly a small one; DRIFT: it wanders between random points on a smooth curve). EDIT: SYNCED, a turn is 1/16 to 4 bars of the tempo and starts on the beat (a tap's, or a MIDI clock's; Start is the first bar), or FREE,
0.05 to 20 Hz. A target that is not there any more waits (- - -) until something is in its place. On a delay's TIME it bends the pitch, up to a sixth of the
time; on a tremolo's SPEED it is an octave at most.

**Slicer.** Up to 16 steps that let the sound through or not, on the page FX, pressed twice, opens. There the 16 white keys are the steps (lit: on; the one it is at blinks) and
the 11 black ones patterns; a key past the last step makes it that long. K1: OFF, then those patterns; from OFF it comes back with the pattern it had. K2 AMOUNT: how deep (a key pressed switches it on). K3 SPEED: 1/8, 1/8 triplet, 1/16, 1/16 triplet, 1/32. K4 EDGE:
a change of step takes all of the step (soft) .. 1 ms (hard). SELECT: how many steps. It keeps to the
beat of the tempo; a MIDI Start is step 1, else the first step is where the tempo's count has it. AMOUNT and EDGE are targets for the LFOs while it is on.

**Sequencer.** On the page SEQ opens SELECT chooses DRUMS, LOOP 1, LOOP 2 or LONG. DRUMS: K1 one of ten beats of 64 steps or none, K2 VOLUME, K3 the tempo, K4 how much goes to the mixer's reverb (the lowest bass stays dry). A loop: K1 16, 32 or 64
steps, K2 VOLUME, K3 1/8 to 2 times the speed, K4 SYNCED or FREE (for the recording only), EDIT with or without its effects. REC counts in with four clicks (beside the mixer, so that the drums' volume does nothing to them) to the start of the loop, or one bar if nothing plays, and records one round. With less than a bar left it waits for the next one. REC held and SELECT chooses the loop for the next recording and starts nothing. REC stays with what was chosen there, or with SELECT on the page (`rec.mine`), until another is chosen or a slot is loaded, and takes no loop with another sound unless REC was held for it. Nothing chosen, it takes the loop chosen on the page if that is empty or has your
instrument, else the one with your instrument and the same kinds of effects, else an empty one. A loop has a copy of the whole preset it was recorded with (`kept` in `app/looper.c`), and turns of K1 and K2 and of the filter as they were made; an effect's setting on K3 or K4 is heard but not recorded.
Keys held as the recording begins start at its first step; let go within 0.12 s, they were meant for before. A note held from the first step past the last fills the loop and has no end (`TO_NEXT` in its last step): it is not begun again as the loop goes round, but the struck instruments are struck each time. The loops share six notes, at most five in one; one with an arpeggio takes three.
While a loop records the page says how many bars are left.
SAVE there: 16 slots (`app/jams.c`), each with both loops, LONG, the beat, tempo, swing and the mix of all but you. A slot is 3756 bytes at most (1936 with two loops alone), and its LONG a record of its own. Loaded while it plays, it begins as the longer loop has gone round.

**LONG.** The third recording (`app/long.c`): a list of what you played and turned, 940 things at most, one for each note, each turn of a knob and each bend of a slide, so it is full after about 5 minutes of three notes a second. Its length is a whole number of the longest loop's rounds (or bars),
so they go on together. REC on its row records from the loop's next beginning; REC again stops it, and it comes in with the longest loop's next round (`long_switch`), as it does with K1 ON; PLAY from the first step plays it too. It plays through your own voices with the preset it was recorded in (that is why the keys, MIDI notes and the Otamatone are silent meanwhile), and the mixer's YOU is called LONG. Recording a loop switches it off. It is
never written over: REC held, SELECT, EDIT empties it. Nothing is written to the flash while it records.

**PUMP.** 0 to 100, in the mixer with EDIT held: each kick, struck by hand too, pushes the rest down. ATTACK (K2) is how long it takes to go down, 0 to a quarter of a second; RELEASE (K3) how long it takes to come back, from a quarter of a beat to two beats, three quarters at 50. PUSHES (K4): ALL, LOOP 1, LOOP 2 or YOU, with LONG. ALL is pushed after the effects, one alone before them, as it may share them with another. Not the drums or the shared reverb. Saved in the slot.

**Slides in a loop.** Beside its notes a loop has one line with the Otamatone's pitch: four points a step, in 32nds of a semitone, each marked with the note it belongs to (`TOY_LINE` in `app/dsp/toy.h`). While it records, the pitch is written down as it was heard (`pen_draw` in `app/looper.c`); when a note is
over, its part goes to the loop with it, moved to its step as the note was; a note slid into from the one before begins where that ends, so SYNCED draws the slide out or in to fit. Played back (`loop_line` in `app/dsp/loop.c`) it goes straight from point to point, snaps as the loop does, and strikes the struck instruments
again as you do live. Another note follows once the pitch rests 0.7 semitones from the last; one that never rests is a note after 0.2 s.

**Drum machine.** EDIT at DRUMS (`app/beat.c`). The white keys: the 16 steps of one bar of the chosen drum, loud, soft or none; the first six black ones strike a drum and choose it. K1 BAR, K2 VOLUME (80 as in the beat), K3 SOUND (that drum of any beat), K4 TUNE (12 semitones up or down).
A step held: K1 HITS, 1 to 4 evenly in the step, then 3 SLOW and 4 SLOW over two steps (a hit on the second cuts them off), K2 SHAPE (from a third to full, or the other way), K3 CHANCE (100, 75, 50 or 25 %, thrown anew each round), K4 WHEN (always, the first round after PLAY, or one of two or four), SELECT NUDGE (sixteenths of a step, 15 either way). With both, both must
be so. A round is the drum's four bars, or its own LENGTH. In a roll each hit is damped a little before the next, and they differ a little in strength and tone. EDIT held: K1 COPY the bar to the other three, this drum's or all of them, K2 or a white key LENGTH (it goes round by itself from PLAY on). The first change copies the beat that plays to MY BEAT (`own_t` in `app/dsp/toy.h`, 796 bytes).
Each beat but MOTORIK and METRONOME has drums of its own (`app/dsp/drums.c`), all made by the chip, none recorded.

**Notes at once.** Eight on the keys while no loop has notes, in two pieces for the two cores; four, and those dying away, when one has. If a block takes too long, the quietest go first (`thin_out`).

**Mixer.** SEQ again: PAN, VOLUME and REVERB for the drums, both loops and you, after the effects, and SIZE of the one reverb they share. YOU is not saved in a slot.

**Room for effects.** A loop that stands has none of it, and PLAY gives it back: what of yours does not fit then pauses until you stop. All share one memory of nine parts (`app/ways.c`): DELAY, TAPE DELAY and GRAINS take 2, GALAXY, LO-FI REVERB and BACKWARDS 3, REVERB, CHORUS, RESONATOR and CASSETTE 1, the others none; the mixer's reverb 1 while used. A loop with the same effects, pan and reverb as you shares yours. What does not
fit is refused, or left out until there is room, and the screen says so.

**Two cores.** The drums, you, each loop and each set of effects are pieces that the chip's two cores share ("The work, in eight pieces" in `app/dsp/toy.c`); it sounds the same to the last bit whoever does what. If the second does not start, one does it all and GLO says 1 CORE. Above 88 % as a rule notes are left out, those dying away
first, and come back below 80 %; three falling bars show it.

**K3 and K4.** What they turn is a byte in the preset (`knobs` in `slicer_t`), four bits each: 0 the filter, else the LFOs' number for an effect's setting. A setting that is not there any more: the filter again.

**Scales.** `app/dsp/scales.h` has them, in semitones, some between a piano's keys; MANUAL.md lists them. SNAP full: the nearest note, and it stays until
another is clearly nearer; less: a slide goes on, drawn to the notes. The keys (and MIDI notes) take the nearest one always.

**Envelopes.** AMP: ATTACK, DECAY and RELEASE: 0 to 2 s (the time to two thirds of the way), ATTACK and RELEASE on top of the instrument's own. FILTER: one for all you play, as there is one filter. It opens from AMOUNT below CUTOFF up to it, falls to SUSTAIN and, with the keys let go, as fast as DECAY or the amp's RELEASE, whichever is slower.
Each new note begins it again. At AMOUNT 0 it does nothing. ENV held switches the one you see.

**Accents.** ACID's, and only its: 16 bits in the preset, a step of the bar each (`acid_get` in `app/settings.c`; as it comes 1, 4, 7, 11 and 14). On the page that ENV opens after the filter's, the white keys switch them; those keys are silent there, a MIDI keyboard and the Otamatone play on. A note begun on such a step is played harder, by K2.
While the tempo's clock stands your notes take the steps in turn. A MIDI note with a velocity of 110 or more has an accent on any step, and when it is slid to; one slid to softly has none of its own. A loop has the accents of its own preset, by the loop's own steps, also at another speed, and a note struck hard is marked there (`CELL_TURNED` in `app/dsp/toy.h`: the other way round than its step). LONG keeps hard notes too. An arpeggio's notes have theirs by the step.

**Hold.** SEL keeps up to eight notes; held ones are the last to be taken. The Otamatone's note is held where it is, and the
Otamatone is heard again when it was let go or has moved 1.5 semitones.

**Arpeggio.** 1/4 to 1/32 of the tempo, on its grid, the first note at once. One note: the CHORD on it, over 1 to 3 octaves: OFF, OCTAVE, FIFTH, MAJOR, MINOR, SUS 4 (0 5 7), DIM (0 3 6), DOM 7 (0 4 7 10), MAJOR 7 (0 4 7 11), MINOR 7 (0 3 7 10), DOM 9, MAJOR 9 and MINOR 9 (those three with 14, in its place among the next octave's notes), DREAMY (0 2 7 11), or SCALE,
the scale's note nearest a third above and the one nearest a fifth (with ALL NOTES a major chord). With snap on, each note goes to the nearest of the scale. Several: those, from the
lowest. Patterns: UP, DOWN, UP AND DOWN, INSIDE OUT (from the middle, one above, one below), PEDAL (back to the lowest between all others), TWICE, ROLL (three upwards, each three from a note higher; of two or three notes it goes around) and RANDOM.

**Held buttons.** 0.3 s and it is no tap: a box shows what K1 and K2 do. PLAY: the tempo, SWING (every other step of the drums, the loops, the slicer and the arpeggio up to half a step late; triplets
have none). REC: the loop to record. FX: what K3 and K4 turn. SEL: the held notes' volume and octave. OCT: FINE TUNE in cents and TRANSPOSE, of all that sounds, the scale's root and the
resonator with it (the main screen says so). A page's button held half a second, or while something is changed, shows the page only so long. HOME: 0.3 s a warning if there
are changes, 1.2 s and they are undone. All of these are one for all presets, but for what K3 and K4 turn.

**On, off, in use.** FX, LFO, ENV or ARP held for a second with no knob turned: all that the page is for, off or on, with its settings kept (FX as it is let go, and on the slicer's page the slicer). Picking an effect, an LFO's target or a pattern switches it on. A page's button is half lit while it does something.

**The buttons' lights.** Dark: does nothing here. Glowing: can be pressed (BUTTON LIGHT: how much). Half lit: on or playing, but not the page you are on. Lit: the page you are on, or something that is on. Blinking: waits for you, or counts. On the SAVE page, RESET and a question from the computer only SAVE and HOME show, HOME half lit. PLAY's button has two lights: green while it plays, a glow when it is stopped,
red while it counts in or records. With a button held, only it and what does something with it show. OCT+ and OCT-: half lit for one octave, lit for two. SAVE is lit for an unsaved preset, on the SEQ pages for loops or MY BEAT not in a slot as they are.

A preset left with changes keeps them (the last four, in memory only) until you are back; HOME held brings the saved one.

**Resonator.** Four strings that ring along with what is near them. While it is the chosen effect on the FX page the keys tune
it: press up to four, they light up, and their names stand at the top. A key again takes it away; a fifth takes the first
one's place. RING is how long they sound. A preset keeps its notes.

**Settings (GLO).** SELECT chooses a row, K1 changes it.

- SOUND OUT: the FM-1, the Otamatone, or SPLIT: you from the Otamatone, the drums, loops, LONG and the shared reverb from the FM-1. Without a card that can play all comes from the FM-1. In SPLIT you have effects of your own, never shared with a loop, which takes more of the chip and of the effects' memory. The card sounds about 6 to 12 ms after the FM-1,
  and its own delay comes on top (from reading the code, not measured; nothing delays the FM-1 to match).
- THEME: TADPOLE, the tadpole on a comic book's page; METER, the needle of an old amplifier; SUMI, brush and ink on paper, the ring thicker the
  louder it plays. The pages are the same in all three.
- The main screen shows the battery (below), the loop REC goes to (`rec_at`; where the sound plays is on GLO), a picture for each effect that is on (left, in order from the top), for the
  arpeggio, the slicer and held notes while they are on (right), and the tempo with a dot on the beat when one of them keeps time.
- MIDI SYNC: AUTO follows a MIDI clock as soon as one comes in; when it stops its tempo stays, to be tapped or turned from there.
  YES keeps to the clock's last tempo when it stops; NO never listens. The clock may come in at the MIDI IN jack or over
  USB from a computer (this row says which); with both, the first is followed until it stops. A sound card takes the USB port, so
  with the Otamatone connected use the jack.
- BUTTON LIGHT: how the buttons that are not on glow: OFF, LOW, MEDIUM, HIGH, or MAX, about an eighth of a lit one.
- DISPLAY OFF: NEVER, or after 1, 5, 15 or 30 minutes with nothing touched or played; a held note or an arpeggio that goes on alone does not count.
  Then it is black, its light at a quarter (`plat_backlight`, `patches/fm1-base/0003`), never off: the FM-1's backlight driver, off for more than about half a
  millisecond, stays off until the power has been. The buttons keep their glow. What wakes it does only that, but keys and MIDI notes play.
- RESET: K1 asks, SAVE held for 2 s does it: all settings at their defaults, your own presets and all slots gone; slot 1 has the first loop again.

**Battery.** Top left on the main screen: three bars, two, one; the outline alone when it is almost empty. On external power too: whether it charges is
not shown, the FM-1 has a light for that. A computer on the cable hides how full it is: then the bars stay as they were. It changes when the new state has lasted a second, and makes way for a long message in the pill at the top. The levels are
fm1-base's (`plat_battery`).

**LFO marks.** While an LFO moves a setting of an effect (it is on, and its AMOUNT is not 0), the effect's picture on the main screen has a small wave. While one moves a setting of the instrument, or CUTOFF or RESONANCE, the wave stands after the instrument's name (not for the slicer's AMOUNT and EDGE). On the FX page a wave
with the LFO's number, or both, stands on the effect and above the setting.

**The first loop.** SMACK M SAX UP (`app/first_loop.tadloop`, made into `app/first_loop.h` by `tools/first_loop.py`) is what slot 1 has as long as nothing is saved there (`jam_look`, `jam_get`): it can be loaded and saved over, not deleted, and is no record on the flash, so a backup does not have it. Its tempo is 165. Nothing plays it by itself: the loops are empty at power-on, in the web emulator too.

**Power-on.** The first half second of sound is silence, and then it fades in, so that Tadpole itself adds no click. One at the very moment of switching on is the FM-1's own: it comes before any of this runs.

**Updating.** The built-in presets are 1 to 17 and always this version's: `settle` in `app/names.c` puts them there at every start. With more than 47 of your own there is not room for all: the last ones are left out (`fewer`), and come back one by one as you delete.
Records of the test versions from v0.0.23 on are read (`app/upgrade.c`, `jam_was` in `app/jams.c`).

**Damage.** The record has a checksum. Should a number in a preset be out of range all the same, only that part of that preset (its instrument, one effect, one LFO, the slicer, the rest) is put as it starts; everything else stays (`preset_mend` in `app/settings.c`).

**Names and the computer.** A preset's name is up to 14 of the characters the screen's font has (capitals, digits, signs). The names are a record of their own (`app/names.c`), each with a mark of its preset, so
that they stay together if the power goes between the two saves. The editor (`tools/presets`) talks to the FM-1 over USB MIDI with fm1-base's backup protocol: it reads all presets and settings
and the slots' loops as one image and sends one back; the FM-1 checks it whole, asks, and changes everything or nothing. It keeps the settings as they are on the FM-1 and changes only presets and slots, unless a
backup was opened. What you hear in it is this firmware, built for the browser (`app.wasm`, with `tools/presets/web_edit.c`); you hear changes on the FM-1 only once they are sent. A slot you did not change goes back byte for byte. It opens files from v0.0.23 and later, and makes of them what the FM-1 does. The built-in ones can't be changed, moved or deleted there either, only copied and saved as files. `.tadpoles` is that image, `.tadpole` one preset as JSON, `.tadloop` one slot. An image from v0.0.29 has version 17, which older ones refuse; those from v0.0.28 (16) and before are read. In a loop with ACID a click on a note switches its accent.
EXPORT (`tools/presets/export.js`) plays the slot in a fresh copy of the firmware for each file, faster than it sounds, so that CHANCE and WHEN fall the same way in all of them; the parts added up are the whole. WAV: 44.1 kHz, 24 bits, stereo, from PLAY on, with or without what rings out at the end. DRY: no effects, slicer, shared reverb or PUMP; filter, LFOs and arpeggio stay. MIDI: 480 ticks to a quarter, drums on channel 10. It needs Web MIDI: Chrome or Edge on a computer.

**Presets.** SAVE is lit when what you hear differs from the preset. Turning PRESET leaves unsaved changes behind. What
you had when you switched off comes back, saved or not. A preset keeps the instrument, its settings, the octave, the
filter and the effects with all their settings (the pictures on the SAVE page), the scale, the envelope, the arpeggio, SYNCED or FREE, the LFOs, the slicer, what K3 and K4 turn and the resonator's keys; not the
tempo, where the sound plays, SELECT, nor the volume.

| Voice | K1 | K2 |
|---|---|---|
| SAX | BREATH: soft .. loud .. airy | GROWL: none .. rough and often (a hum an octave below; it swells in as a note begins, or is slid to, is gone within about a second, and comes back at uneven times) |
| BRASS | BLOW: warm .. blaring | MUTE: open .. a mute in the bell |
| STRINGS | BOW: light .. pressed, with more of the bow heard | VIBRATO: none .. about 40 cents each way, from 0.3 s into the note; keys, MIDI and the arpeggio only |
| PAN FLUTE | BREATH: tone .. mostly air | OVERBLOW: .. a twelfth higher |
| VOICE | VOWEL: at 0 a new one each note (la lo le loo); then oo, oh, ah, eh, ee | SIZE: small .. giant |
| ORGAN | DRAWBARS: 8' and a little more .. all nine pulled out, and a valve driven harder | ROTOR: still, then 0.8 .. 7 turns a second; it takes a second to get there |
| PIANO | HAMMER: soft felt .. hard | RING: short .. long |
| TOY PIANO | HAMMER: soft .. hard | BATTERY: 100 a fresh one; lower, a drained one: the pitch sags as notes are struck, more for chords, and creeps back, and it gets dull and gritty; near 0 it gives up now and then |
| PLUCK | TOUCH: a soft finger .. a plectrum | RING: short .. long |
| BELL | METAL: wooden bars .. bronze, two that beat | RING: short .. long |
| GROWLER, an octave below the others | BITE: calm .. angry | MOUTH: shut, oo, ah, ee; an LFO on it makes it talk |
| SINE | FOLD: pure .. the wave bent back on itself, again and again | FM: none .. a sine three times as fast shakes it |
| ACID, one voice: a key pressed while another is down slides there without a new strike, and back when it is let go | SHAPE: saw .. square | ACCENT: how much louder and brighter the steps with an accent are (1, 4, 7, 11 and 14 of the bar, or your own: ENV three times) |
| SQUARE | WIDTH: hollow .. thin and nasal | SUB: none .. a strong square an octave below |
| CHIP | BITS: how finely its loudness is stepped, 1 .. 8 bits | RATE: how often it is played a second, 1.5 .. 22 kHz; nothing is smoothed |
| SAW | SPREAD: one saw .. five apart | SYNC: plain .. it runs up to 3.6 times as fast, started anew each turn |

PIANO, TOY PIANO, PLUCK and BELL are struck again as a slide comes to the next note of the scale; with no scale, every 2.5 semitones.

| Effect | K3 | K4 |
|---|---|---|
| DELAY | TIME | REPEATS: one .. many |
| TAPE DELAY | TIME | WOBBLE |
| LO-FI REVERB: grains, soft ones and a few held in coarse steps, over a clear room; AMOUNT is the mix | CRUNCH: longer grains, more coarse ones | SIZE |
| REVERB | SIZE | TONE |
| GRAINS | SIZE of the pieces | PITCH: how many are moved |
| OVERDRIVE: AMOUNT is how much of it is heard | TONE | GAIN: how hard it is driven; it stays about as loud |
| FUZZ: a hard distortion, after the kind of pedal with an op-amp and two diodes; AMOUNT is the mix; it shuts when nothing plays | FILTER: up is darker, 32 kHz .. 475 Hz | GAIN |
| BACKWARDS | LENGTH | SPACE: how big the hall is |
| TREMOLO | SPEED | SHAPE: soft .. chopped |
| CHORUS | SPEED | DEPTH |
| RESONATOR | RING: how long | TONE |
| CASSETTE: all of the sound as on a worn tape; AMOUNT: duller, more squashed, rougher in the middle, with a soft dip now and then, and the player's own small noises | WOBBLE: the pitch wavers, a slow drift with an uneven flutter on it | SPEAKER: a good deck .. a toy's .. one as large as a coin |
| GALAXY: a reverb far larger than REVERB | SIZE: close .. enormous; from 75 up denser, slower to bloom, with more bass and less of the dry sound | LENGTH: about 2 s .. 30 s and more |

Only STRINGS has a vibrato of its own, and not for the Otamatone: its own is followed.

At the bottom of the settings LOAD is how hard the chip works (OVER: it had to pause the sound). A preset is kept at once when it is saved, everything else about 3 seconds after a change, once it is quiet. If it never is (drums, a loop, a held note): 20 seconds after the first change, as soon as nothing
has been touched for 0.7 seconds, and after 40 seconds in any case; never while a loop is recorded (`keep` in `app/input.c`). The sound is made one block ahead (`audio_ahead`, 5.8 ms), as the flash cannot be read while it is written.

The sax (a tenor), the strings (a violin, with new bow noise that never repeats) and the brass (a trombone) are measured from real ones: how strong each harmonic is, soft and loud, at 4
to 15 pitches, and the breath's own noise, from [VSCO 2 Community Edition](https://github.com/sgossner/VSCO-2-CE)
and the [VCSL](https://github.com/sgossner/VCSL) by Versilian Studios (both CC0). They are still played by the synth, so
slides are smooth. `tools/real/make_real.py` makes their data. PIANO is FM, its settings fitted to the [Salamander Grand Piano](https://github.com/sfzinstruments/SalamanderGrandPiano) by Alexander Holm
(CC BY 3.0) at eight pitches (`app/dsp/piano.h`); no recording is in it. PAN FLUTE is FM too, two sines set to have the overtones of VSCO 2's flute, with made air. The other voices use no recordings.

## Connect

    Otamatone OTM Link -- 4-pole cable -- headset splitter -- mic plug       -> USB sound card's mic jack
                                                           -- headphone plug -> USB sound card's headphone jack
    or, with a card that has one 4-pole (headset) jack: OTM Link -- 4-pole cable -> USB sound card
    USB sound card -> powered USB-C OTG splitter (with a USB power supply) -> FM-1

- **Leave the FM-1's own headphone jack empty** to hear its speaker: a plug there mutes the speaker in hardware.
- The sound card needs 16-bit input at 44.1 or 48 kHz. For OTAMATONE it also needs 16-bit stereo output at one of those.
- Leave the Otamatone's own headphone jack empty. Tried so far: a Ugreen adapter with one 4-pole jack and an Otamatone Techno, both ways.
- Otamatone Deluxe: a 3.5 mm cable from its headphone jack to the card's mic jack, no headset splitter, its volume low at first; heard from the FM-1. Anything else that plays one note at a time, from about 60 Hz up, should do. Not tried.
- For OTAMATONE the card's mutes are switched off and its volumes set to 0 dB, those the computer's sound passes (`uh_open_out` in the patched `usb_host.c`); a microphone's own are left alone. GLO, SOUND OUT tells: SENT (seconds), DRY (times it ran out), MUTE and VOL (OK, or NO: the card refused).
- If OTAMATONE stays silent with your card: put the splitter's headphone plug in the FM-1's own jack and choose FM-1.
  The sound then goes to the Otamatone that way.
- The FM-1 looks for the card 3 seconds after power-on, unless a computer is on the cable or HOME is held.

## Build

    sh tools/make_fwsc.sh       # everything, compiler included: app/build/tadpole.fwsc (Linux x86-64, or Windows with WSL)

    sh tests/run_tests.sh       # only the tests: the engine, and the USB sound card against a model of the controller
    sh tests/run_sim.sh         # the pages, the buttons, the presets, some sounds and updating from older versions, in the simulator
    sh tools/build.sh --host    # only the simulator (needs gcc, Python 3 and Pillow)

    sh tools/build.sh --web     # Tadpole for the browser, which the editor plays (needs Emscripten: emcc on the PATH)
    python3 tools/presets/make_page.py tadpole-editor.html     # the editor, one file
    python3 tools/emulator/build.py tadpole-emulator.html      # the web emulator, one file; beside editor.html it links to it
    node tests/preset_page_test.mjs     # the editor against the simulator, and in Chromium (needs Node with Playwright)

    sh tools/manual/make.sh     # the manual's pictures, into docs/manual (needs the simulator, and Node with Playwright)

The chip's memory is one budget (`ram_layout = "packed"` in `app/fm1.toml`). v0.1.2 uses nearly all of it, and 529 of 581 KB of flash.

The first run of any of them fetches fm1-base and felucca-bsp at pinned commits and applies `patches/`.

Where things are in `app/`: `app.c` starts it up and runs the sound and the screen's turns, `settings.c` what is kept, `presets.h` the 17 presets, `names.c` the presets' names, `upgrade.c` older versions'
records, `input.c` buttons, knobs and MIDI, `draw.c` the screen, `themes.c` its three looks, `looper.c` the sequencer and the mixer, `long.c` LONG, `beat.c` the drum machine, `jams.c` the slots, `ways.c` who has which effects, `expect.c` what the simulator's tests can ask. `dsp/` is the sound: `toy.c` the voices, `real.c` those
measured from real ones, `drums.c` the drums, `loop.c` the loops, `piano.c` the two pianos, `growler.c` the bass, `fx.c` the effects.

## Licence and credits

GPL-3.0-only. The USB sound card input is murmur's, after JIANT FM (Juan Ignacio Antonucci); the shape drawing, DSP
helpers, start-up of the USB port and build set-up come from KOI (ephemeralwaves). On fm1-base (Charles Vestal) and
felucca-bsp (Leo Kuroshita), MPL-2.0. Recordings: VSCO 2 CE and the VCSL, Versilian Studios, CC0;
the Salamander Grand Piano, Alexander Holm, CC BY 3.0. Text: Barlow Semi Condensed, The Barlow Project Authors, OFL 1.1. All of it, with links: [NOTICE.md](../NOTICE.md). Not made or endorsed by M-VAVE, Maywa Denki or CUBE.
