# Toll.

**Toll.** is a dark ritual, doom, and trip-hop percussion instrument from **Selene DSP**. It is a fully synthesized AU / VST3 plugin: five MIDI-playable physical voices, overlapping polyphony, and a natural room/hall `DISTANCE` stage. No static samples.

## Voices

| Voice | MIDI | Character |
| --- | --- | --- |
| KICK | C1 (36) | Sine-to-triangle ritual kick with two-stage pitch drop |
| SNARE | D1 (38) | Brushed snare: velvet noise, woody shell, wire sizzle |
| TOM | F1 (41) | Frame / floor tom membrane with 1.59× and 2.14× overtones |
| DUST | F#1 (42) | Vinyl hiss, scraped metal, or dark shaker texture |
| ANVIL | C2 (48) | Inharmonic struck iron / funeral bell, tunable with note readout |

Each voice has `LEVEL`, `TUNE`, `DECAY`, and `TONE`, plus a clickable audition pad.

## Master

- `DISTANCE` — close-miked at 0%, natural dark hall as the mics move back
- `GRIT` — cassette / tape saturation and bus glue
- `TUNE` — global kit pitch, −12 to +12 st
- `DECAY` — global decay multiplier, 0.3× to 2.5×
- `OUTPUT` — trim with a transparent safety clipper

## Build

Requires CMake 3.22+ and a C++20 compiler. JUCE 8 is fetched automatically.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Linux also needs the usual JUCE packages (`libasound2-dev`, X11/Freetype/GTK development headers, and so on). Run the headless smoke test with:

```bash
xvfb-run -a ./build/TollSmokeTest_artefacts/Release/TollSmokeTest
```

## Formats

- macOS: AU (`.component`) and VST3, universal `arm64;x86_64`
- Windows: VST3 x64
- Linux: VST3 x86_64

Plugin identity: manufacturer `Selene DSP`, bundle `com.selenedsp.toll`, codes `SlnD` / `Toll`, AU type `aumu`.
