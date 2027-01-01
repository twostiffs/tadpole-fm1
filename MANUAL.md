# Tadpole manual

A fun and playful looper-style groovebox for your FM-1. Pick a beat, record two loops and jam over them, on the keys or with an Otamatone or another monophonic instrument. Edit your recorded loops afterwards in the web-based editor.

For firmware **v0.1.2** (the version stands at the bottom of the GLO page). To print: [quickstart guide](docs/quickstart.pdf) and [cheatsheet](docs/cheatsheet.pdf).

> Tadpole has been played on a real FM-1, also with an Otamatone Techno through a USB sound card. Not tried on a real one yet: what SPLIT sends to the Otamatone, a MIDI keyboard, a MIDI clock, the web pages on a phone, and the newer FM-1 with a logo under its screen. Back up your FM-1 before you install it.

## Start here

1. Switch on. The tadpole wakes up; any key or button skips that.
2. Turn **PRESET** and play the keys.
3. Turn **K1** to **K4** and hear what happens.
4. Press **PLAY** for a beat, and play along. For another beat, press **SEQ** and turn **K1**.
5. Press **HOME**, then **REC**, wait for the four clicks and play: that is your first loop.
6. Press **EDIT** on the SEQ page and make a [beat of your own](#drum-machine).

Got an Otamatone or something else to play it with? [Connect it](#connect-an-otamatone-or-something-else).

## Buttons and knobs

![The FM-1 seen from above, with its knobs, buttons, screen and keys named](docs/manual/fm1.png)

K1 to K4 are the knobs marked KNOB 1 to KNOB 4, PRESET is the one marked PRESETS, and PLAY is PLAY/STOP.

| | |
|---|---|
| **ALGORITHM** | choose the instrument |
| **K1, K2** | the instrument's own settings |
| **K3, K4** | the filter, CUTOFF and RESONANCE, or an effect's setting that you choose (hold FX) |
| **SELECT** | how much of all the effects you hear (below) |
| **PRESET** | choose a preset |
| **SAVE** | save or delete a preset; on the SEQ page: save or load your loops |
| **FX** | effects; again: the slicer, which chops the sound into a rhythm |
| **LFO** | two LFOs that move settings for you |
| **ENV** | envelope: how notes begin and end; again: how the filter opens and shuts; once more, with ACID: its accents |
| **ARP** | arpeggio: one note becomes a pattern |
| **SEL** | hold the note that sounds; again: let go |
| **SEQ** | sequencer: drums, two loops and LONG; again: the mixer |
| **PLAY** | start and stop the drums and the loops |
| **REC** | record a loop |
| **GLO** | settings |
| **EDIT** | main screen: snap to a scale (below). At DRUMS on the SEQ page: the drum machine. On the FX and LFO pages: SYNCED or FREE time. On the slicer's page: slice before or after the effects. On a loop: with or without its effects. In the mixer, held: PUMP |
| **OCT- / OCT+** | lower / higher |
| **HOME** | main screen; keep holding to undo changes to the preset |
| **MASTER** | volume |

The small dots at the top of a page tell how many there are: press the same button again for the next, and after the last one you are home.

**The buttons' lights** tell what you can do:

| | |
|---|---|
| dark | does nothing here |
| glows | can be pressed |
| half lit | in use, such as FX when the slicer is on |
| lit | the page you are on, or something that is on |
| blinks | waits for you, or counts in |

PLAY is green while it plays, glows when it is stopped, and is red while it counts in or records. OCT+ is half lit one octave up and lit two octaves up, and OCT- the same way down.

While you turn a knob, its value stands at the top. A setting moves one step a click, and faster when you turn fast. Long lists, such as the presets, stop at both ends; a quick turn takes you there.

**SELECT** works like a volume knob for the effects. It stays where you put it when you change preset, and the screen reminds you if it is below 100 %. It is at 100 % each time you switch on, and it is not saved in a preset.

## Main screen

![The main screen, with everything on it named](docs/manual/main.png)

The pictures show what is on. A **small wave** means that an LFO is moving something: on an effect, that effect; after the instrument's name, one of the
instrument's settings or the filter.

![What the pictures on the main screen mean: thirteen effects, arpeggio, slicer, held note, and the battery](docs/manual/icons.png)

The battery shows no bars when it is almost empty: charge it. While it charges you still see the bars; the FM-1's own light shows the charging.

## Tap or hold

**Tap** a button to open or switch something. **Hold** it and a box on the screen shows what else it does; turn the knobs while you hold.

![The boxes on the screen while FX, PLAY, REC, SEL, OCT or EDIT is held, and the knobs that change them](docs/manual/hold.png)

| Hold | K1 | K2 | |
|---|---|---|---|
| **FX** | | | K3 and K4: what they turn on the main screen (below) |
| **PLAY** | tempo | SWING | tap REC in time: the tempo |
| **REC** | | | SELECT: LOOP 1, LOOP 2 or LONG; EDIT: empty it |
| **SEL** | volume of the held notes | their octave | |
| **OCT- or OCT+** | FINE TUNE, 50 cent up or down | TRANSPOSE, 12 semitones up or down | |
| **EDIT** (main screen) | scale | how hard it snaps | a key: root note |
| **EDIT** (mixer) | PUMP | its ATTACK | K3: its RELEASE; K4: what it pushes |
| **EDIT** (drum machine) | copy the bar | length of the drum | |
| **a step** (drum machine) | HITS | SHAPE | K3: CHANCE; K4: WHEN; SELECT: NUDGE |

**LFO, ENV, ARP and GLO** can be held too: you see the page only while you hold the button, and turn what you need. Let go and you are
back where you were.

**On and off:** hold **FX, LFO, ENV** or **ARP** for a second, without turning a knob, and let go, to switch all of it off. Hold again and it is back just as it was. On the
slicer's page, holding FX switches the slicer. FX off gives you the dry sound, LFO off puts the knobs back where you set them, ENV switches the envelope you see. If there is nothing to switch, the
screen says so, for example NO EFFECTS YET.

## What K3 and K4 turn

On the main screen K3 and K4 turn the filter. They can turn an effect's setting instead, say the SIZE of GALAXY:

1. Hold **FX**. A box shows what each of them turns.
2. Still holding, turn **K3** to choose for K3, and **K4** for K4: the filter, or any setting of the effects you use.
3. Let go.

As you turn them, a name by each knob says what it belongs to, such as GALAXY or FILTER.

The choice is saved in the preset. The filter stays where it was. Take the effect away and the knob is the filter's again.

## Instruments

| | K1 | K2 |
|---|---|---|
| SAX | BREATH | GROWL: comes and goes; higher is rougher and more often |
| BRASS | BLOW: warm to blaring | MUTE |
| STRINGS | BOW: light to hard | VIBRATO: none to wide |
| PAN FLUTE | BREATH: tone to air | OVERBLOW |
| VOICE | VOWEL (at 0: la lo le) | SIZE |
| ORGAN | DRAWBARS: mellow to all pulled out | ROTOR: still, slow, fast |
| PIANO | HAMMER: soft to hard | RING |
| TOY PIANO | HAMMER: soft to hard | BATTERY: 100 is fresh; lower, it runs out of tune and gets gritty |
| PLUCK | TOUCH: soft to sharp | RING |
| BELL | METAL: wood to metal | RING |
| GROWLER (a bass, one octave down) | BITE: calm to angry | MOUTH: shut, oo, ah, ee (an LFO makes it talk) |
| ACID (a bass) | SHAPE: saw to square | ACCENT: how much louder and brighter some steps of the bar are ([which ones](#accents-for-acid)) |
| SINE | FOLD: bends the wave, pure to sharp | FM: soft to metallic |
| SQUARE | WIDTH | SUB (adds an octave below) |
| SAW | SPREAD: one to five saws | SYNC (bites, great with an LFO) |
| CHIP | BITS: 1 to 8, fewer is rougher | RATE: 2 to 22 kHz, lower is grittier |

**ACID** plays one note at a time. Hold a key and press another: it slides there, and back when you let go.

The VIBRATO of STRINGS starts a moment after the note. It is for the keys and MIDI; your Otamatone's own is followed instead.

You can hold up to eight keys at once while no loop plays, and four when one does. With heavy effects it can be fewer. Then the **three falling bars**, red in TADPOLE, show at the top right: the chip has too much to do, and leaves out the least important notes for a while. Use fewer effects, or shorter notes.

PIANO, TOY PIANO, PLUCK and BELL are struck and die away. Slide with a scale on, and every note of the scale is struck as you pass it.

## Scales

Slides can land on the notes of a scale. On the main screen:

- **Tap EDIT**: snap on or off (EDIT is lit when it is on)
- **Hold EDIT + K1**: choose the scale
- **Hold EDIT + a key**: choose the root note; the scale's keys light up
- **Hold EDIT + K2**: how hard it snaps. Full: only exact notes. Less: you are pulled towards them, and slides and vibrato come through

![EDIT held: knob 1 chooses the scale, knob 2 how hard it snaps, a key the root note. C minor is lit on the keys](docs/manual/scale.png)

The picture shows C minor, with the root notes in red. On the FM-1 the root keys light up like the rest.

| Scale | From C | |
|---|---|---|
| ALL NOTES | all 12 | |
| MAJOR | C D E F G A B | |
| MINOR | C D Eb F G Ab Bb | |
| SWEDEN | C D Eb F G A Bb | dorian |
| IRELAND | C D E F G A Bb | mixolydian |
| SPAIN | C Db E F G Ab Bb | flamenco |
| HUNGARY | C D Eb F# G Ab B | Hungarian minor |
| UKRAINE | C D Eb F# G A Bb | Ukrainian dorian |
| EGYPT | C D E- F G A B- | maqam rast; - is a quarter tone lower |
| IRAN | C Db E F Gb Ab B | the "Persian" scale |
| INDIA | C Db E F G Ab B | bhairav |
| ETHIOPIA | C Db F Gb A | anchihoye |
| GUINEA | 7 equal steps | balafon |
| CHINA | C D E G A | pentatonic |
| JAPAN | C D Eb G Ab | hirajoshi |
| OKINAWA | C E F G B | ryukyu |
| JAVA | 5 equal steps | slendro |
| ANDES | C Eb F G Bb | minor pentatonic |
| MISSISSIPPI | C Eb F Gb G Bb | blues |

Each name stands for one sound from a place, made simple, not for its whole music. The FM-1's keys snap too, always exactly.

## Envelopes, hold and arpeggio

![The two envelope pages and their knobs](docs/manual/env.png)

**ENV** shapes every note, all of it from 0 to 100. K1 ATTACK: slow start. K2 DECAY: how fast it then falls to K3 SUSTAIN. K4 RELEASE: how long it rings on. As it
comes (ATTACK 0, SUSTAIN full, RELEASE 0) each instrument has its own natural envelope.

**ENV again** is the filter's envelope. Each note opens the filter, up to where CUTOFF stands. K1 ATTACK: how slowly it opens. K2 DECAY: how fast it then shuts to K3 SUSTAIN. K4 AMOUNT: how far it shuts. At 0 it does nothing. All notes share one filter, so a new note opens it for all.

### Accents for ACID

![The accents page: three presses on ENV, and the white keys are the steps](docs/manual/acc.png)

With ACID, press **ENV** a third time. The 16 white keys are the steps of a bar: lit keys have an accent. Tap one to switch it on or off. The knobs do what they do on the main screen, and K2 ACCENT is how strong the accents are. They are saved in the preset.

A loop keeps the accents of its sound. On a MIDI keyboard, hit a key hard and that note gets an accent wherever it falls; a loop remembers that too.

**SEL** holds what sounds now, a note or a chord. Play over it; press SEL again to let go. They sound at full volume each time you switch on; hold SEL and turn K1 for less. After you hold an Otamatone note, let it go before you play the next.

![The arpeggio page](docs/manual/arp.png)

**ARP** turns one note into a pattern, in time with the tempo. Turn K1 and it is on; all the way left is OFF.

- **K1 CHORD:** OFF, OCTAVE, FIFTH, MAJOR, MINOR, SUS 4, DIM, DOM 7, MAJOR 7, MINOR 7, DOM 9, MAJOR 9, MINOR 9, DREAMY, or SCALE (a chord from the chosen scale)
- **K2 PATTERN** (below)
- **K3 SPEED**
- **K4 OCTAVES:** 1 to 3

| Pattern | |
|---|---|
| UP, DOWN, UP AND DOWN | as they say |
| INSIDE OUT | from the middle, then outwards |
| PEDAL | back to the lowest note between all the others |
| TWICE | upwards, each note two times |
| ROLL | three notes upwards, again and again, each time one step higher |
| RANDOM | any note |

Holding ARP for a second switches it off or on too. With SEL it goes on by itself. Hold several keys and it plays those instead of the chord. With snap on, the chord's notes
are moved into the scale.

## Effects

Press **FX**. You can use up to three; the sound goes from the top one down. SELECT chooses one of the three places. K1 chooses among them in the order of this table: echoes, reverbs, movement, dirt, and the odd ones. The four names at the bottom of a page are always the four knobs.

![The effects page](docs/manual/fx.png)

**K3** and **K4** are the effect's own settings:

| | K3 | K4 |
|---|---|---|
| DELAY | TIME | REPEATS |
| TAPE DELAY | TIME | WOBBLE |
| REVERB | SIZE | TONE |
| GALAXY (reverb) | SIZE | LENGTH: 2 seconds to half a minute |
| BACKWARDS (reverb) | LENGTH | SPACE |
| LO-FI REVERB | CRUNCH | SIZE |
| CHORUS | SPEED | DEPTH |
| TREMOLO | SPEED | SHAPE |
| OVERDRIVE | TONE | GAIN: how hard it is driven |
| FUZZ | FILTER: up is darker | GAIN: rough to very rough |
| CASSETTE | WOBBLE | SPEAKER: a good one to a tiny one |
| GRAINS | SIZE | PITCH |
| RESONATOR | RING | TONE |

All effects share one memory, also with your loops. On the right of the page tall marks are the loops', flat ones yours, and dots are free. If there is no room for an effect
it says NO ROOM, and what you had plays on.

**LO-FI REVERB** is a worn old room: soft grains over the reverb, and AMOUNT is how much of it you hear. Your own playing stays clear. More CRUNCH: rougher grains.

**CASSETTE** plays everything from a worn tape. More AMOUNT: duller, rougher, and now and then the sound dips. More WOBBLE: the pitch wavers more. **GALAXY** is a reverb as big as space, and largest with SIZE above 75: turn LENGTH down if it gets too much. **FUZZ** is a much harder distortion than OVERDRIVE; AMOUNT mixes it with the clean sound. The noise fades away with the note.

**Tuning the resonator:** while it is the chosen effect, press up to four keys. They light up. Press one again to remove it.

## LFOs

An LFO turns a knob for you, over and over. Press **LFO**; there are two.

![The LFO page](docs/manual/lfo.png)

- **K1**: TARGET, what it moves: a setting of the instrument, the filter, or any setting of the effects you use
- **K2**: AMOUNT. It moves up and down around where the knob stands
- **K3**: SPEED
- **K4**: SHAPE: sine, triangle, up, down, square, random, HUMAN (a small new value for each note, so there is no speed to set) or DRIFT (it wanders slowly, with no jumps)
- **EDIT**: SYNCED (one turn takes 1/16 up to 4 bars, on the beat) or FREE (0.05 to 20 Hz)

On the main screen a small wave shows what an LFO is moving. On the FX page a wave with the LFO's number shows which effect, and which of its settings.

Turn TARGET all the way back to switch one off. The LFOs are saved in the preset.

## Slicer

The slicer opens and shuts the sound in up to 16 steps, in time with the tempo. Hold a long note and it becomes a rhythm. Press **FX**, and **FX** again.

![The slicer page, and the keys: the white ones are the steps, the black ones ready patterns](docs/manual/slicer.png)

- **White keys**: press one to switch its step on or off
- **Black keys** and **K1**: the 11 ready patterns. K1 all the way left is **OFF**; turn it right and your pattern is back
- **K2**: AMOUNT, how deep it cuts
- **K3**: SPEED, how long a step is: 1/8 to 1/32, triplets too
- **K4**: EDGE, from soft swells to a hard chop
- **SELECT**: how many steps, 1 to 16
- **EDIT**: BEFORE FX (echoes and reverb ring on through the gaps) or AFTER FX (everything is chopped)

Steps that are on side by side become one longer note. On this page the keys don't sing, but the Otamatone does. The slicer is
saved in the preset, and an LFO can move its AMOUNT and EDGE while it is on.

## Sequencer

A beat, two loops, and you on top. Press **SEQ**.

![The drums, a loop and the mixer, and what the four knobs do on each](docs/manual/seq.png)

**Record two loops over a beat:**

1. Press **SEQ** and choose a beat with **K1**. **PLAY** starts it.
2. Press **REC**, on any page. Four clicks count you in, then it records one round and plays it back.
3. Choose another preset or instrument, and press **REC** again. That is the second loop. The first keeps its own sound.
4. Choose a third sound and jam on top.

**REC** while it counts or records stops it. Press REC later with the loop's own instrument and it adds a round to that loop. A key you hold as the recording begins is recorded from the first step, and one you hold through the whole round goes on and on, without a new start. Both loops used, and it says FULL? Hold REC to choose which one to replace.

**Hold REC** to choose: SELECT which loop the next recording goes into, EDIT to empty it. Let go, and nothing has begun; press REC when you are ready. If that loop has another sound, it is replaced as the new recording begins.

**REC stays with the loop or LONG you chose**, here or with SELECT on the SEQ page, until you choose another. If that loop has another sound, it says LOOP 1 TAKEN and nothing is lost. Hold REC and press EDIT to empty it, or hold REC, let go and press REC again to replace it. If you have not chosen any, Tadpole takes the next empty loop. The main screen shows at the top where REC goes: LOOP 1, LOOP 2 or LONG. LOOPS FULL means that both loops have other sounds: hold REC and choose one.

**To change a loop you have recorded:** you can't change single notes on the FM-1. Record the loop again, or change it in the [editor on a computer](#the-editor-on-a-computer). What you can do on the FM-1: press REC with the same sound to add more notes on top, and change the loop's volume, speed, length and effects.

**PLAY** always starts at the first step.

**The page.** SELECT chooses DRUMS, LOOP 1, LOOP 2 or LONG:

| | K1 | K2 | K3 | K4 | EDIT |
|---|---|---|---|---|---|
| DRUMS | beat, or NO DRUMS | VOLUME | TEMPO | REVERB | drum machine (below) |
| A loop | STEPS: 16, 32 or 64 | VOLUME | SPEED: 1/8 to double | TIMING: SYNCED to the steps, or FREE, as you played it | with or without its effects |
| LONG | ON or OFF | VOLUME | | | |

Choose STEPS and TIMING before you record. The beats are MOTORIK, ROCK, POP, SYNTHWAVE, TECHNO, DRUM N BASS, JUNGLE, AMBIENT, DUB and METRONOME, and MY BEAT once you have made one.

If the loop is about to begin again when you press REC, it waits one more round, so that you always get your four clicks.

**The mixer.** Press **SEQ** again. SELECT chooses DRUMS, LOOP 1, LOOP 2 or YOU; K1 PAN, K2 VOLUME, K3 the SIZE of the reverb they share, K4 how much goes into it. Press SEQ once more to go home.

**PUMP.** Hold **EDIT** in the mixer: each kick pushes the rest down for a moment, as in dance music.

- **K1 AMOUNT:** how far down. 0 is off.
- **K2 ATTACK:** how fast it goes down. 0 is at once.
- **K3 RELEASE:** how slowly it comes back.
- **K4 PUSHES:** what goes down: ALL, LOOP 1, LOOP 2 or YOU (LONG too).

### LONG: keep a whole solo

LONG is a third recording, under the two loops. It is as long as you like, up to about 5 minutes. An Otamatone's vibrato takes more room: with a lot of it, about 2 minutes.

![LONG while it records, on the main screen, and when it is done](docs/manual/long.png)

1. Press **SEQ** and turn **SELECT** to LONG, the last row.
2. Press **REC**. Four clicks, and you are on. The bar shows how much room is left; it goes faster the more notes you play, and turns red when it is almost full.
3. Press **REC** to stop. LONG comes in by itself as the longest loop begins again, with the beat and the loops.

- While LONG plays, the keys and the Otamatone are off, and the screen says so if you try. Press **PLAY** to stop. Or turn **K1** to OFF, and the beat and loops go on while you play yourself.
- It keeps the sound you recorded it with.
- To record a new one, empty it first: hold **REC**, turn SELECT to LONG and press **EDIT**.
- It is saved in the slot with the loops.

**Good to know**

- A loop keeps the instrument, filter, scale, arpeggio, slicer, LFOs and effects it was recorded with. Change your own sound as you like.
- **Slides from an Otamatone** are recorded as you played them, vibrato too, and saved in the slots. There is one line of them in each loop: where you record a second one on top, the first keeps its notes. An arpeggio plays the notes only.
- Turning the instrument's two knobs or the filter while you record is recorded too. Turning an effect's knobs is heard, but not recorded.
- The loops share six notes at once, at most five in one.
- Loops that stand leave the effects' memory to you. Press PLAY and they take it back: if one of your effects no longer fits, it pauses (PAUSED) until you stop.

### Drum machine

Press **SEQ**, choose DRUMS and press **EDIT**. You see the beat: six drums, 16 steps. EDIT again takes you back.

![The drum machine: the knobs, the white keys as steps, the first six black keys as drums, and the two boxes](docs/manual/drums.png)

- **White keys**: the 16 steps of the chosen drum. Tap: loud, soft, off.
- **The first six black keys**: play a drum, and choose it. SELECT chooses too.
- **K1** BAR: which of the beat's four bars you see
- **K2** VOLUME, **K3** SOUND (that drum from any of the beats), **K4** TUNE: for the chosen drum

**Hold a step** and turn:

| | |
|---|---|
| **K1** HITS | a roll: up to four hits in that one step. After 4 come 3 SLOW and 4 SLOW, spread over two steps |
| **K2** SHAPE | which way the roll goes: EVEN, RISING or FALLING |
| **K3** CHANCE | how often it comes: 100, 75, 50 or 25 % |
| **K4** WHEN | in which rounds: ALWAYS, only the FIRST, 1 OF 2, 3 OF 4 and so on |
| **SELECT** NUDGE | early or late, up to nearly a whole step |

While the beat stands you hear what you set. A step with a CHANCE is paler, one with a WHEN has a dot, and a nudged one stands a little to the side.

**Hold EDIT** for more:

- **K1 COPY**: the bar you see to the other three, when you let go: THIS DRUM or ALL DRUMS.
- **K2 LENGTH**, or a white key: the chosen drum gets a length of its own, 1 to 16 steps, and wanders against the others. SAME: as long as the rest.

Each beat has drums of its own, and K3 SOUND mixes them as you like.

**MY BEAT.** The built-in beats never change. Your first change makes a copy, MY BEAT, first in the list of beats. There is one at a time: change another beat and it asks if MY BEAT may go. Do the same again for yes. For an empty beat, begin at NO DRUMS. It is gone when you switch off, unless you save it in a slot.

### Save your loops

Loops, LONG and MY BEAT are gone when you switch off, unless you save them. On the SEQ page SAVE is lit while there is something you have not saved. There are 16 slots, each with a whole jam: both loops, LONG, the beat, the tempo and the mix.

![The slots: SELECT chooses save, load or delete, knob 1 which slot](docs/manual/slots.png)

Slot 1 has a loop to try, SMACK M SAX UP: press **SEQ**, **SAVE**, choose LOAD and press **SAVE**. You can save over it. Delete your own there, and it is back.

LOAD while it plays, and the new loops come in when the old ones are over. The screen counts the beats. You can name, move and share the loops [on a computer](#the-editor-on-a-computer).

## Tempo

One tempo for the whole box, 40 to 240 BPM. Set it in one of these ways, on any page:

- hold **PLAY** and turn **K1** (K2 is swing)
- hold **PLAY** and tap **REC** in time
- turn **K3** at DRUMS on the SEQ page

A beat brings its own tempo, until you have set one or recorded a loop. Or let a MIDI clock set it (see MIDI SYNC below).

Delay TIME and tremolo SPEED step through notes: 1/16, 1/8 triplet, 1/8, 1/4 triplet, 1/8 dotted, 1/4. At slow tempos the
longest notes don't fit and you get the next shorter one: 1/4 needs 82 BPM or more, 1/8 dotted 62.

That is **SYNCED**. For a time that ignores the tempo, choose the delay, tape delay or tremolo on the FX page and press **EDIT**
for **FREE** (EDIT lights up). K3 now sets any time from 92 to 732 ms. EDIT again goes back. Each effect has its own choice.

## Presets

![Saving, saving as new and deleting a preset](docs/manual/save.png)

**Presets 1 to 17 are built in.** You can turn everything in them, but not save over, delete or rename them. What you save becomes a preset of your own, from 18 on. There is room for 47 of those.

- **Save:** press SAVE twice. On a built-in preset you get a new one of your own; on one of your own you save over it. After the first press you can choose another number with K1, or NEW with SELECT. HOME cancels, and so does waiting 10 seconds. Then you are back on the page you came from.
- **Save as new:** hold SAVE, then press it again.
- **Delete one of yours:** press SAVE, turn SELECT to DELETE, choose a number with K1, press SAVE. The presets after it move up one number.
- SAVE is lit when you have unsaved changes. If you change preset they wait: come back to it and they are there (for the
  last four presets, until you switch off).
- **Before you switch off:** what you save with SAVE is kept at once. Everything else, such as the theme, the tempo and what you have turned, is kept by itself about 4 seconds after it is quiet. If drums, a loop or a note play on, it takes 20 to 40 seconds, and never happens while you record.
- A preset keeps the instrument, filter, octave, scale, envelopes, arpeggio, all effects, the LFOs, the slicer and what K3 and K4 turn. It does not keep the tempo, swing, tuning, volume, SELECT, the loops or where the sound plays.
- The built-in presets have names. You name your own on a computer (below); without a name it says, for example, PRESET 18. Saving over a different preset removes its name.

The built-in ones begin with sounds to play at once. 13 to 16 play by themselves, with the arpeggio or the slicer: hold one note. In each of the first 16, an LFO moves something. Number 17 is a blank slate for making a sound of your own. None of them snaps to a scale; tap EDIT if you want one.

| | Name | | |
|---|---|---|---|
| 1 | KITCHEN RADIO | SAX | a sax from a very small radio |
| 2 | WET CARPET | BRASS | a dub horn that opens and closes slowly |
| 3 | BEAR UPSTAIRS | GROWLER | a bass that mumbles through the ceiling, almost dry |
| 4 | SOCK ORCHESTRA | STRINGS | soft strings with an echo behind them |
| 5 | HOLIDAY TAPE 3 | ORGAN | a home organ on an old cassette |
| 6 | TOYS ARE LOST | TOY PIANO | a toy piano whose battery is getting tired |
| 7 | PLUMBER DREAMS | PLUCK | a muffled string, long slow echoes |
| 8 | LOST AMBULANCE | SINE | a far-off siren that drifts |
| 9 | WHALE DENTIST | SAX | a sax that rises like something large |
| 10 | CLOUD PARKING | VOICE | a choir in small pieces, high up |
| 11 | SNOW ELEVATOR | PIANO | a soft piano, and a lot of nothing after it |
| 12 | OWL RECEPTION | PAN FLUTE | a flute at night, with ringing strings |
| 13 | NIGHT BUS RAVE | SAW | rolling techno bass: hold one note |
| 14 | ANGRY MODEM | ACID | an acid line: hold one note |
| 15 | ESCALATOR RIOT | CHIP | an old TV game in a good mood: hold one note |
| 16 | PIGEON AIRPORT | BELL | small metal bells in a hurry: hold one note |
| 17 | TABULA RASA | SINE | a plain sine wave, with nothing on it |

## The editor on a computer

![The editor: a loop's notes, and MY BEAT with one step open](docs/manual/page.png)

Open the [editor](https://twostiffs.github.io/tadpole-fm1/editor.html), or the file `tadpole-v0.1.2-editor.html`, in Chrome or Edge on a computer (not Safari or an iPad). See and change everything your FM-1 has saved: sounds, loops and MY BEAT. The file needs no internet, and you hear it all on the computer.

1. Connect the FM-1 straight to the computer, then switch it on, holding HOME.
2. Press **Connect FM-1**, top right, and allow MIDI. The editor reads what is there.
3. Change what you like. Nothing changes on the FM-1 yet, and **Undo** takes back a step.
4. Press **Send**, bottom right. The arrow beside it lists what is new. The FM-1 asks: press **SAVE** for yes, or **HOME** to keep what it has.

**Undo**, **Play** and **Stop** follow you as you scroll.

**Loops** shows a slot at a time. Click on a box, DRUMS, LOOP 1, LOOP 2 or LONG, and what is in it shows below.

- Click an empty place to add a note, and a note to take it away (a right click does that too). Drag a note to move it, or its right end to make it longer.
- A thin line shows how an Otamatone slid. It goes along when you move the note.
- In a loop with ACID, a click on a note switches its accent on or off: coloured notes have one. There only a right click takes a note away.
- In MY BEAT, click a step to add a hit, or a hit to change it: loud or soft, HITS, SHAPE, CHANCE, WHEN and NUDGE, as on the FM-1.
- Click a drum's name for its sound, tune, volume and length.
- The arrows above the notes go an octave up or down. At LONG they go four bars back or on.
- LONG shows its notes, to look at but not to change. It has its volume, on or off and Delete.
- **Mute** silences a part while the rest plays on. It is only for listening: nothing in the slot changes. **Stop** stops where it is and **Play** goes on from there. Press Stop twice to go back to the beginning.
- An empty slot 1 has SMACK M SAX UP. Click it to change it.

**Sounds** has the presets: all their settings, drawn as you turn them. The 17 built-in ones stay as they are; a copy of one is yours to change. ACID has its 16 accents there too. Drag to sort your own.

**Export** makes files for your DAW from a slot, as Tadpole plays it: a WAV of all of it, a WAV of each part (LONG, LOOP 1, LOOP 2, DRUMS), the same without effects, and a MIDI file with the notes, the arpeggio's too. They all begin at the same place. With LONG on they are as long as LONG, else you choose how many rounds. Several files come as one ZIP. Turns of the knobs are heard in the WAVs but are not in the MIDI file.

**Files:** back it all up in one file, or save a single sound or loop to share. No FM-1 at hand? Open a backup, change it and save it again; send it later.

Save your changes on the FM-1 first: what you have not saved there is lost when you send. Turning a knob in the editor does not change the FM-1 while you play; it has to be sent.

## Settings

Press **GLO**.

![The settings page](docs/manual/settings.png)

| | |
|---|---|
| SOUND OUT | FM-1, OTAMATONE or SPLIT ([what they do](#connect-an-otamatone-or-something-else)). While the Otamatone is used and a sound card is in, a line below tells how it goes: SENT, seconds of sound sent to the card; DRY, times it ran out; MUTE and VOL, OK if the card let Tadpole turn its sound on and up |
| THEME | TADPOLE: the tadpole in a comic book. METER: the needle of an old amplifier. SUMI: brush and ink, the ring gets thicker the louder it plays |
| MIDI SYNC | AUTO follows a MIDI clock while one runs; YES also holds its tempo after it stops; NO ignores it |
| BUTTON LIGHT | OFF, LOW, MEDIUM, HIGH, MAX |
| DISPLAY OFF | NEVER, 1, 5, 15 or 30 minutes |
| RESET | everything as it came (below) |

![The three themes: TADPOLE, METER and SUMI](docs/manual/themes.png)

BUTTON LIGHT is how bright the buttons you can press glow, OFF to MAX. DISPLAY OFF makes the screen black when nobody has played or touched
the box for that long (NEVER, or 1 to 30 minutes). Its light stays on, very low, so in a dark room it may glow a little; the buttons keep glowing too. Any button or knob wakes it and does nothing else; keys wake it and play. At the bottom are the version, and LOAD: how hard the chip works. If it says 1 CORE there, only one of the chip's two cores is running: everything works, but with less room.

**RESET** brings back the default settings. **It erases the presets and the loops you have saved.** The 17 built-in presets stay, and SMACK M SAX UP is in slot 1 again. Turn K1 on that row, then hold SAVE until the bar is
full. HOME cancels. The defaults: SOUND OUT FM-1, THEME TADPOLE, MIDI SYNC AUTO, BUTTON LIGHT MEDIUM, DISPLAY OFF 15 minutes, 120 BPM, no swing, tuning and
transpose at 0, held notes at normal volume and octave.

The clock can come in at the MIDI IN jack, or over USB from a computer. With the Otamatone connected, use the jack.

## Connect an Otamatone or something else

![How to connect with a sound card that has one 4-pole jack: Otamatone, USB sound card, powered USB-C splitter, FM-1](docs/manual/connect.png)

1. The Otamatone's **OTM Link** jack → 4-pole cable → USB sound card.
2. Sound card → powered USB-C splitter → FM-1.
3. Leave the headphone jacks of the FM-1 and the Otamatone empty.
4. Switch on. When the screen says HELLO!, play. Tadpole follows your slides and sings them in the voice you have chosen.

**Two jacks on your sound card?** Put a headset splitter between: mic plug in the mic jack, headphone plug in the headphone jack.

![The same with a headset splitter, for a sound card with a mic jack and a headphone jack](docs/manual/connect-splitter.png)

**Where the sound comes out:** GLO, SOUND OUT.

- **FM-1**: its own speaker.
- **OTAMATONE**: the Otamatone's.
- **SPLIT**: what you play comes from the Otamatone, the drums and the loops from the FM-1. MASTER turns both, and headphones in the FM-1 hear only the drums and loops. Without a sound card all of it comes from the FM-1.

**What can be connected?** Only the Otamatone Techno has been tried.

- **Otamatone Techno and Neo**: as above.
- **Otamatone Deluxe**: a 3.5 mm cable from its headphone jack to the sound card's mic jack, and no headset splitter. Begin with its volume low. The sound comes from the FM-1, and its own speaker goes on sounding.
- **The regular Otamatone** has no sound out.
- **Anything that plays one note at a time** should work, such as a synth, a flute or a voice in a microphone. Not chords or drums.

## If something is wrong

| | |
|---|---|
| PLUG IN SOUND CARD | no sound card found: check the cables and the splitter's power |
| TRY ANOTHER CARD | the card does not work with the FM-1 |
| NO MIC: 4-POLE PLUG? | the sound card shows no microphone. Some do that while an ordinary 3-pole plug is in them, such as headphones': use a 4-pole cable |
| CARD HAS NO SPEAKER | the card cannot play to the Otamatone: use FM-1 as output |
| No sound from the FM-1 | unplug its headphone jack; check SOUND OUT and MASTER |
| Otamatone stays silent | GLO, SOUND OUT: OTAMATONE, and turn MASTER up. Still silent, with a headset splitter: put its headphone plug in the FM-1's headphone jack and choose FM-1 |
| Three falling bars | too much at once: some notes are left out for a while. Use fewer effects |
| KEYS ARE OFF WHILE LONG PLAYS | LONG plays in your place: press PLAY, or turn K1 at LONG to OFF |
| LOOP 1 TAKEN | it has another sound: hold REC and press EDIT to empty it, or hold REC and SELECT the other one |
| LONG TAKEN | hold REC and press EDIT to empty it |
| Loops that are gone | they are kept only in the slots: SEQ, then SAVE |
| NO ROOM | the effects' memory is full: use fewer effects, or EDIT on a loop |
| PAUSED | the loops need the memory of that effect of yours while they play: stop them and it is back |
| A click as you switch on | it comes from the FM-1 before Tadpole has started |
| Sound breaks up | see LOAD at the bottom of the GLO page: OVER means the chip had too much to do. Use fewer effects or keys |

## Install or update

With [M-Flasher](https://jvitkauskas.github.io/m-apps/flasher/) (free, unofficial, at your own risk):

1. Connect the FM-1 straight to the computer, then switch it on.
2. Click DOWNLOAD MODE. A frozen FM-1 screen is normal.
3. The first time: BACKUP FULL FLASH, then SAVE FULL BACKUP. Keep both files.
4. FLASH FIRMWARE → choose `tadpole-v0.1.2.fwsc` → REVIEW & FLASH → WRITE. Don't unplug until it is done.
5. Switch the FM-1 off and on.

Your own presets, their names, your slots and your settings are kept when you update. The built-in presets, 1 to 17, are always this version's.

Going back to an older version loses your presets, unless you restore your full backup. To go back to the original firmware: RESTORE FULL FLASH with
that backup.
