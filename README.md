# (Re)FACE OFF · M-VAVE FM-1

**[Install 0.4.0 in Chrome](https://bubbahewitt.github.io/refaceoff-fm1/)** · [Controls](CONTROLS.md) · [Downloads and demos](https://github.com/Bubbahewitt/refaceoff-fm1/releases/tag/v0.4.0) · [Credits](CREDITS.md)

![Four reface keyboards plus an Omnichord plus CHOMPI and Chase Bliss effects](docs/images/mashup.webp)

Our FM-1 mashup takes inspiration from the [Yamaha reface series](https://usa.yamaha.com/musical-instruments/keyboards/products/synthesizers/reface/), Suzuki Omnichord, [CHOMPI](https://www.chompiclub.com/opensource) and Chase Bliss pedals.

Five instruments, 59 sounds and two banks of live punch-in effects. Start on Classic EP, loop a chord progression, then catch the last chord with Freeze and play over it.

![The boot logo, Classic EP, Tonewheel, Glass EP, Synth Brass and Chord Harp on the FM-1 display](docs/images/station.png)

## Install on the FM-1

1. Back up important patterns and sounds. Switching firmware can overwrite saved data. BGK uses a different save format and overlapping storage.
2. Open the [installer](https://bubbahewitt.github.io/refaceoff-fm1/) in desktop Chrome. Close other MIDI apps and connect one powered FM-1 with a USB data cable.
3. Choose **Connect FM-1** and allow MIDI access. Check the detected ID, then choose **Install 0.4.0**. Keep USB and power connected and the tab open through both restarts.

The page checks the hardware package and looks for `FM-1_940` after reboot. The port can appear as Clipper or Felucca Update. If a transfer stops, wait for the error, then reconnect to check for **Resume**. Update and recovery were tested with simulated hardware. This release still needs a physical installation test.

| File | Use |
| --- | --- |
| [Hardware 0.4.0](https://github.com/Bubbahewitt/refaceoff-fm1/releases/download/v0.4.0/ReFACE-OFF-0.4.0-HARDWARE.fwsc) | M-VAVE FM-1 only. The Chrome installer already includes this file. |
| [Emulator 0.4.0](https://github.com/Bubbahewitt/refaceoff-fm1/releases/download/v0.4.0/ReFACE-OFF-0.4.0-EMU-ONLY.fwsc) | In [FM1-EMU](https://joakimeriksson.github.io/fm1-emu/) choose **Open .fwsc**. Never flash this file to hardware. |
| [SHA256SUMS](https://github.com/Bubbahewitt/refaceoff-fm1/releases/download/v0.4.0/SHA256SUMS) | Checksums for both builds and all five audio demos. |

## Play

Turn **ALGORITHM** on HOME to switch instruments and **PRESETS** to pick a sound. Hold **ENV** for sustain or tap it for modulation and pitch bend. Tap **HOME** to center the pitch.

| Instrument | Sounds | Try this |
| --- | ---: | --- |
| CP · Electric keys | 7 | Start on Classic EP. Turn up tremolo or the mod wheel to pan in stereo. |
| YC · Organ | 5 | Hold a chord and take the rotary speaker from slow to fast. |
| DX · FM | 32 | Try Glass EP and change the four-operator routing with knob 1. |
| CS · Synth | 12 | Open the filter on Warm Pad. |
| OM · Chord harp | 3 | Hold a black key for a chord and sweep the white keys. Record the chords and overdub the strums. |

**Double-tap FX** to lock the punch-in page. Hold a white key to apply an effect to the mix. Release to return to the dry sound. Tap FX or HOME to leave. For a quick accent, hold FX and a white key together.

On the punch-in page turn **ALGORITHM** left for PUNCH or right for TAPE. TAPE starts with 13 new effects plus Half, Low and Phone in their original positions. The four knobs control Mix, Motion, Tone and Fade.

[Hear TAPE on Classic EP](https://github.com/Bubbahewitt/refaceoff-fm1/releases/download/v0.4.0/Tape-Classic-EP.wav) · [Compare the dry take](https://github.com/Bubbahewitt/refaceoff-fm1/releases/download/v0.4.0/Tape-Dry.wav) · [Follow the effects by timestamp](CONTROLS.md#tape)

## Thanks

Built on [Clipper](https://github.com/isod89/clipper-fm1), [SLOOP](https://github.com/isod89/sloop-fm1) and [Felucca](https://github.com/hugelton/Felucca). [CHOMPI](https://github.com/CHOMPI-Club/CHOMPI) inspired the TAPE effects and [FoMni](https://github.com/charlesvestal/fm1-fomni) helped shape the chord harp. Thanks to [FM1-EMU](https://github.com/joakimeriksson/fm1-emu) for making it possible to try builds in the browser.

[Full credits and asset notes](CREDITS.md) · [Build and test](BUILDING.md) · [GPL-3.0-only code license](LICENSE)

Independent community firmware. The instrument and product names belong to their respective owners.
