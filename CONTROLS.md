# (Re)FACE OFF · Controls

[Installer](https://bubbahewitt.github.io/refaceoff-fm1/) · [Pick an instrument](#pick-an-instrument) · [CP](#cp-keys) · [YC](#yc-organ) · [DX](#dx-synth) · [CS](#cs-synth) · [OM](#om-chord-harp) · [Wheels and sustain](#performance-controls)

## Punch-ins in 0.5.2

**Double-tap FX** to leave the punch-in page open. Look for **LOCK** in the corner. Hold a white key for an effect and let go to fade back to the clean mix. Tap **FX** or **HOME** once to unlock and return to your previous page. PLAY and REC still work with the page locked.

For a quick accent, hold FX and a white key together. Release either to finish. You can also hold FX and tap HOME to lock. The effects process the whole mix. The keys used for punch-ins stay out of your recorded notes.

**Bank selection** works while holding FX or with the page locked. Turn **ALGORITHM left** for the original **PUNCH** effects and **right** for **TAPE**. The instrument stays selected. TAPE is the startup bank. The choice and its four knobs last until power-off.

A single FX tap outside the lock opens your instrument's normal effects immediately. For a double-tap, make two short taps within a third of a second. Turn SELECT to move through instrument effects pages, or space out your taps. A knob turn, another button or a new key press between taps cancels the pair.

![TAPE locked with Freeze active](docs/images/tape.png)

### TAPE

[Hear all 16 effects](https://github.com/Bubbahewitt/refaceoff-fm1/releases/download/v0.5.2/Tape-Classic-EP.wav) or [compare the dry take](https://github.com/Bubbahewitt/refaceoff-fm1/releases/download/v0.5.2/Tape-Dry.wav). Each bar starts clean. The effect comes in after the attack for 1.8 seconds. The last bars are clean again. Times below mark when to listen for the effect, in seconds.

| White key | Display | Listen at | What it does |
| --- | --- | --- | --- |
| 1 | Warble | 2.85 | Slow, uneven tape pitch drift with softened peaks |
| 2 | Drive | 5.25 | Stereo saturation with level compensation |
| 3 | Flutter | 7.65 | Fast pitch flutter and brief dips in level |
| 4 | Drift | 10.05 | Wide, opposing pitch bends around the dry note |
| 5 | Freeze | 12.45 | Loops the sound just before the press. Catch a chord after its attack |
| 6 | Scatter | 14.85 | Reorders short slices of the last beat or so in stereo |
| 7 | Mirror | 17.25 | Overlapping reverse swells that follow the live mix |
| 8 | **Fifth** | 19.65 | A fifth above the live notes. Motion spreads alternating taps |
| 9 | **Sway** | 22.05 | Two tempo-synced echoes trade sides. Motion sets pan speed |
| 10 | Prism | 24.45 | Pitched repeats an octave up, alternating across the speakers |
| 11 | **Chime** | 26.85 | Stereo ring modulation. Motion tunes the metallic overtones |
| 12 | Duck | 29.25 | Stereo echoes tuck under louder notes and come forward in the gaps |
| 13 | Ghost | 31.65 | A short response to new attacks followed by a softer echo |
| 14 | Bloom | 34.05 | Slow and octave-up layers swell together |
| 15 | Memory | 36.45 | Revisits recent beat divisions with occasional changes of speed and direction |
| 16 | Chaos | 38.85 | Randomizes direction, speed and stereo placement on short slices |

| Knob | Starting value | What to try |
| --- | --- | --- |
| 1 · Mix | 100 | Turn down to blend the effect under the original notes. Zero is dry |
| 2 · Motion | 50 | Changes the character of the 16 effects. Try higher settings for more tape movement, drive or variation. For Freeze, choose a long, medium or short loop before pressing the key |
| 3 · Tone | 100 | Turn down to soften the highs on the effect |
| 4 · Fade | 0 | Turn up for a slower return to dry, up to about 0.68 seconds. Moving directly to another key stays quick |

Half, Low and Phone remain on PUNCH keys 8, 9 and 11. For the demo, Fade was set to 32. The TAPE designs draw on [CHOMPI TAPE](https://github.com/CHOMPI-Club/CHOMPI/blob/main/firmware/chompi-tape/code/src/DSPEngine.h#L270-L349) and [TEMPO](https://github.com/CHOMPI-Club/CHOMPI/blob/main/firmware/chompi-tempo/code/src/granularDelay.h#L546-L586). They use the FM-1's existing 0.74 seconds of mono history to create short effects with stereo movement. Freeze can repeat its captured slice for as long as you hold it. Rhythmic effects take the tempo at key-down and use shorter subdivisions at slow tempos.

### Original PUNCH bank

The four knobs control the master filter, dust, ducking and track filter.

| White keys | First | Second | Third | Fourth |
| --- | --- | --- | --- | --- |
| 1–4 | Quarter loop | Eighth loop | Sixteenth loop | Thirty-second loop |
| 5–8 | Stutter | Reverse | Tape stop | Half speed |
| 9–12 | Low pass | High pass | Telephone | Crush |
| 13–16 | Alias | Gate | Echo | Wobble |

![Punch controls](docs/images/punch.png)

## Live performance

**Piano release** — Factory CP voices start with HAMR at zero. DAMP now changes how quickly the note fades after release, without adding noise. The first 2.9 milliseconds of each strike are smoothed independently of Attack. The factory release times and attack settings are unchanged. For an older saved patch, tap EDIT twice and set HAMR to zero.

**OM recording** — In Chord Harp, Moon Bells or Soft Wire, arm REC and hold a black key to start a take. Play the chord changes and close the loop with REC on the downbeat. For another pass, record white-key strums over the changes. [Hear chords alone followed by the strum overdub](https://github.com/Bubbahewitt/refaceoff-fm1/releases/download/v0.5.2/OM-loop.wav). The chord pad has its own step lane, so all four pitch slots remain available for strums. Black keys replace the harmony on the steps you hold them through. Clear the pattern to clear both lanes. The other instruments’ HARP switch maps strum pitches only. The drum rhythm runs independently of recording.

**Overdub limits** — Each polyphonic step can store four distinct pitches. An additional live note will sound but will not displace a recorded fourth note. Held keys take priority when the loop returns to the same pitch. Save a copy before changing firmware. Older versions cannot play the backing lane.

## Pick an instrument

Turn **ALGORITHM** on HOME to cycle CP → YC → DX → CS → OM. The picker remembers the last factory selection in each group for this session. Turn **PRESETS** to browse the full list. Save edits before switching. These are original sounds built on Clipper and Felucca, inspired by the Reface family and chord harps.

| Mode | MIDI programs (zero-based) | Sounds | HOME knobs from left to right |
| --- | --- | --- | --- |
| CP | 0–6 | 7 | Bell, tone, tremolo, reverb |
| YC | 7–11 | 5 | Rotary, percussion, drive, reverb |
| DX | 12–43 | 32 | Algorithm, modulation, feedback, reverb |
| CS | 44–55 | 12 | Cutoff, resonance, attack, release |
| OM | 56–58 | 3 | Tone, chord volume, release, reverb |

[Listen to DX, CS and OM](https://github.com/Bubbahewitt/refaceoff-fm1/releases/download/v0.5.2/DX-CS-OM.wav) in order. Glass EP opens the demo, Warm Pad enters at 2.8 seconds, Chord Harp at 5.7 seconds and the Bossa rhythm at 7.7 seconds.

## OM chord harp

Tap a black key to select a chord. Hold it to add the backing chord. Sweep the 16 white keys to pluck individual strings. The last selection stays active when you lift your finger. C is the starting chord. From left to right the black keys select **F · G · C · Am · Dm · Em · A · D · E · G7 · A7**. The two seventh chords add their seventh to the pad. Strings follow root, third and fifth. The octave buttons move the strum range. Incoming MIDI notes stay chromatic.

Tap **EDIT** for Beat, BPM, Drums and Bass. Turn Beat from OFF to start a pattern with automatic bass. Turn it back to OFF to stop. The ten original patterns share the song tempo and run independently of PLAY. A second EDIT opens Tone, Shine, Chord and Release. Try Chord Harp, Moon Bells and Soft Wire with PRESETS.

To strum another instrument, select a sound, tap **EDIT** and turn SELECT until **HARP** appears. Turn knob 1 to 1. Use a polyphonic patch with some release for a fuller sweep. Knob 1 at 0 restores normal keys. This live switch resets on a factory preset change. The backing chord and rhythm section are exclusive to OM.

## DX synth

Turn HOME knob 1 through twelve four-operator routings. The diagram shows modulators in gold and audible carriers in mint. PAT uses the patch’s own routing. The four active operators run on Clipper’s FMX engine. DX presets have their own ratios, dynamics, feedback and envelopes.

Tap **EDIT** and use SELECT to reach OP. Choose an operator with knob 1 and its ratio with knob 4. OP 2 includes fine tuning, level and velocity response. OP ENV edits attack, decay, sustain and release. On ROUTE set TO and FROM to the same operator to adjust individual feedback with knob 3. Editing the matrix switches to PAT. The FMX page includes fixed frequency mode. To keep operator edits, stop playback, use STORE with an available B slot, then save a USER copy referencing that slot. In FM1-EMU, storage depends on the session.

## CS synth

Try SYN BRASS, WARM PAD, RING DUST, SYNC RISE and FM PEARL. Tap **EDIT** for waveform, detune, mix and noise. In ring, sync and FM modes the detune knob steps through oscillator ratios. Mix blends the second signal. The next page sets cutoff, resonance, drive and key tracking. VOICE includes glide. Tap ENV again after WHEELS for the amplitude envelope. Use the existing Clipper sequencer for looping. The control layout and oscillator models differ from Yamaha’s.

## YC organ

[Hear middle C on each model](https://github.com/Bubbahewitt/refaceoff-fm1/releases/download/v0.5.2/YC.wav) in program order. These are original voicings inspired by the reface YC.

| Program | Sound | Starting drawbars |
| --- | --- | --- |
| 7 | H Tonewheel | 888000000 |
| 8 | V British | 608605204 |
| 9 | F Italian | 008765432 |
| 10 | A Combo | 838400000 |
| 11 | Y Vintage | 758625325 |

Hold a chord on H Tonewheel. Turn knob 1 from SLOW to FAST to hear the stereo rotary effect. Turn percussion off to hear the 1′ bar. Each digit on HOME shows one drawbar from 0 (silent) to 8 (full). Use SELECT to move through pages.

| Page | Knob 1 | Knob 2 | Knob 3 | Knob 4 |
| --- | --- | --- | --- | --- |
| HOME or FX Cab | Rotary off/stop/slow/fast | Percussion | Drive | Reverb |
| EDIT 1 | 16′ | 5⅓′ | 8′ | 4′ |
| EDIT 2 | 2⅔′ | 2′ | 1⅗′ | 1⅓′ |
| EDIT 3 | 1′ | Wave | Percussion | Rotary |
| FX Motion | Vibrato | Rate | Chorus | Speed |
| ENV Wheels | Mod | Pitch | Rotary | Percussion |

## Performance controls

**Hold ENV for sustain.** Press it before releasing a key, then lift it to let the note decay. A connected MIDI pedal and the button work together. Both must be up to release sustained notes. The button starts working immediately. A press under 220 ms with no played panel key or caught note acts as a page tap.

**Tap ENV from HOME for WHEELS.** Turn knob 1 for modulation and knob 2 for pitch bend. These are rotary encoders. Pitch stays where you leave it until you turn it back or tap HOME to center it. The default bend range is two semitones each way. MOD stays where you set it and shares its value with MIDI CC1. On Classic EP, start with low tremolo depth for the widest change. On CP, knob 3 controls panel strike, and knob 4 sets the base motion depth. Tap ENV again for the envelope pages.

**Tap FX from HOME** and turn SELECT or tap FX again to move through the pages. ALGORITHM selects the instrument on HOME. The usual volume and octave controls remain available.

| Page | Knob 1 | Knob 2 | Knob 3 | Knob 4 |
| --- | --- | --- | --- | --- |
| CP DRIVE | Drive | Tremolo or wah | Depth | Rate |
| CP MOD | Chorus or phaser | Depth | Speed | Reverb |
| CP DELAY | Digital, ping-pong or tape | Delay send | Beat division | Feedback |
| FX | Drive | Chorus | Delay | Reverb |

## CP keys

| Sound | Character |
| --- | --- |
| Classic EP | Warm soft strikes and a strong second harmonic when played hard |
| Tines I | Darker pickup, mild drive and wide stereo movement |
| Tines II | Bright bell and chorus |
| Reed | Reedy attack with volume tremolo |
| Clavi | Short, percussive struck strings |
| Toy Piano | Ringing metal bars and a noisy hammer |
| CP Grand | Electric grand with slightly stretched partials and chorus |

HOME knobs adjust **Bell, Tone, Tremolo and Reverb**. Tremolo pans on the tine and grand voices. The fourth FX page controls drive, chorus, delay and reverb. EDIT opens Model, Bell, Tone and Touch. Changing Model here retains the current settings. The second page adjusts Bark, Hammer, Damper and Strike.

A velocity-sensitive MIDI keyboard gives the full response. Touch 64 is neutral. Higher values make soft playing louder. CC64 sustains, and the mod wheel adds tremolo. The panel keys have one selectable strike velocity, initially 88.

SAVE opens USER. Select a free slot with knob 1, then click knob 4 clockwise twice to save a copy. Knob 2 twice loads it. Hold HOME on USER to revert edits to the playing source. Emulator persistence depends on the session.
