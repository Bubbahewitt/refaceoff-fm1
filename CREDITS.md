# Credits

(Re)FACE OFF grew out of the FM-1 community. Thanks to the people who wrote the firmware, shared their instruments and documented this little machine.

## Firmware and installer

- [Clipper by isod89](https://github.com/isod89/clipper-fm1) is the starting point for this fork. It provided the instrument framework, FMX synthesis, interface, MIDI, storage and build tools.
- [SLOOP by isod89](https://github.com/isod89/sloop-fm1) provided the live sequencer and punch-in foundation through Clipper. The [SLOOP installer](https://isod89.github.io/sloop-fm1/webapp/installer/) and its [Web MIDI source](https://github.com/isod89/sloop-fm1/tree/main/web) are the basis for this site's updater.
- [Felucca by Leo Kuroshita and Hügelton Instruments](https://github.com/hugelton/Felucca) underpins the FM-1 hardware support, synthesis, USB MIDI, package format, loader and browser update protocol. The original copyright and license notices remain in the source.
- [FM1-EMU by Joakim Eriksson](https://github.com/joakimeriksson/fm1-emu) made the browser previews and emulator testing possible. [Run the emulator](https://joakimeriksson.github.io/fm1-emu/).

Changes for (Re)FACE OFF 0.4.0 include the five-instrument picker, voicing and controls, OM chord recording, the TAPE bank and FX lock, a separate emulator build, and an installer with a pinned hardware package and device checks.

## Instrument and effects references

- [CHOMPI Club](https://github.com/CHOMPI-Club/CHOMPI) shared the TAPE and TEMPO designs that inspired our short tape, reverse and granular effects. The FM-1 implementations use its existing audio history.
- [FoMni by Charles Vestal](https://github.com/charlesvestal/fm1-fomni) inspired the chord-and-strum layout. OM adds its own voices, backing chords, rhythm patterns and recording lane.
- [Nibbi](https://github.com/temeculadsp/nibbi) and [Masif](https://github.com/thecemeterygates/masif-fm1) were additional references during the earlier FM-1 sampler experiments.
- Yamaha's reface family, the Classic Electric Piano in GarageBand and Logic, and the Suzuki Omnichord inspired the instruments. The presets are original. No factory sound libraries are included.

## More work behind the scenes

- [X0X](https://github.com/charlesvestal/fm1-x0x), [Melodee](https://github.com/keremimo/melodee), [SLOOP Lab](https://github.com/andrerezemini/sloop-lab) and [Jangada](https://github.com/zednaked/jangada) contributed dual-core work, integration or hardware measurements documented in [the CPU support code](firmware/hal/fm1_cpu1.h).
- [JIANT](https://github.com/juanjiant-bit/JIANT) informed the encoder response and level smoothing.
- The upstream synthesis sources credit [CrispyZebra](https://github.com/hugelton/CrispyZebra), [klattsch](https://github.com/tgies/klattsch), [Dexed and msfa](https://github.com/asb2m10/dexed), [DaisySP](https://github.com/daisyaudio/DaisySP) and [Rings](https://github.com/pichenettes/eurorack). Some of the inherited engines are outside the five-instrument build.
- The package tools use the [LZ4](https://github.com/lz4/lz4) block format and components of the [JieLi AC79 SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK).

## Code and artwork

The firmware and browser code are distributed under [GPL-3.0-only](LICENSE). See the [upstream notices](LICENSING.md), [Apache notices](LICENSES/) and [Terminus font license](assets/fonts/Terminus-LICENSE.txt). The installer uses system fonts. This source distribution omits the upstream panel photo, icon atlas and Hügelton Sample Pack.

The title is a play on reface and the movie [Face/Off](https://en.wikipedia.org/wiki/Face/Off). The supplied film image on the boot screen remains the property of its respective rights holders and is separate from the code license. This independent project has no official affiliation with the brands, artists or film studio.
