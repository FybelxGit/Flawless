# Flawless

Flawless starts empty and works with your own samples. Drag in a loop: it is cut into slices, each slice stands on a belt and is built anew
out of grains. One click on **Build all
slices** is another loop, the next click another one. A granular instrument as VST3, CLAP and Audio Unit (macOS).

![Slice](docs/slice.jpg)
![One Shot](docs/one-shot.jpg)
![Empty](docs/empty.jpg)

## How to use it
1. Drag your samples into the window (WAV, AIFF, FLAC, OGG, MP3). **One** file is cut into up to 16 slices. **Several** files, or a folder,
   become one slice each, and the loop sets them on eighths.
2. Click **Play loop**, or play the slices on the keyboard: from C2 (MIDI 36) upwards, and once more from middle C (MIDI 60).
3. Click **Build all slices** until you like it. **Back** brings the build before it.
4. Click **Drag the loop out** and pull it into your song as a WAV.

Double-click a slice to go inside. There it is a **One Shot**, played over the whole keyboard and in tune, with every part to itself.

## The machine
Each part of the machine is one control. It moves with its value, and while the loop runs it changes from slice to slice.

| Part | What it does |
|---|---|
| **Size** | how long each grain is, 8 to 400 ms |
| **Density** | how many grains fall per second, 2 to 120 |
| **Spray** | how far they scatter, in time and across the stereo field |
| **Flaw** | mistakes: grains out of time, out of tune, backwards |
| **Pitch** | tuning, -24 to +24 semitones |
| **Shape** | the edge of a grain: sharp, plucked, even or soft |
| **Space** | the room around it |
| **Attack, Release** | how a note comes and goes (One Shot) |
| **Drift** | how fast the grains walk through the slice. At the far left they stand still (One Shot) |
| **Filter** | left keeps the dark part, right the bright part (One Shot) |

- In the hall a control belongs to **all** slices. Inside it belongs to **that slice alone**; the thin mark shows the common value.
- **A click on a name locks the part.** Build then leaves it alone.
- Double-click brings a control back, Shift makes the mouse finer. Inside, the parts themselves can be dragged too.
- **Tone** (One Shot): the grains follow the key so fast that they become a tone of their own. Good for leads and basses.
- **Cut**: by hits, or 4, 8, 16 equal parts, or by sample. The lines in the waveform can be dragged. **Order**: straight, backward, shuffled.
- **Hold**: notes stay until the next one.

The loop runs with the tempo of the song. 18 presets are included. They are settings of the machine and never touch your sample, so you can try all of them
on one loop. Flawless keeps a copy of each sample for the song. A click on its name brings other samples or clears the belt. Samples, presets and WAVs are in *Documents/Flawless*.

## Install
| System | File |
|---|---|
| Windows 10/11 (64-bit) | `Flawless-x.y.z-Windows-Setup.exe` |
| macOS (Apple and Intel) | `Flawless-x.y.z-macOS.pkg` |
| Linux | `Flawless-x.y.z-Linux.tar.gz`, then `./install.sh` |

The installers come out of the *Actions* tab of this repository (open the latest run, *Artifacts*). They are not signed. Windows shows
"Windows protected your PC": *More info*, then *Run anyway*. macOS: *System Settings, Privacy & Security, Open Anyway*.

FL Studio: *Options, Manage plugins, Find installed plugins*. Flawless is then listed with the generators.

## Build
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target Flawless_VST3 Flawless_CLAP
```
| Tool | Use |
|---|---|
| `flawless_sound_test` | measures cutting, tuning, every part and every preset |
| `flawless_host_test`, `flawless_clap_test` | load the plug-ins like a DAW |
| `flawless_film` | `test`: uses the window like a person; `film`: the preview |
| `installer/windows/build_on_linux.sh` | cross-builds the Windows installer on Linux |

The hall and the machine are one 3D scene, rendered with Blender's Cycles in every position a part can take (`Source/assets/hall.pack`).

Licence: AGPL-3.0, see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
