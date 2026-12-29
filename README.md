# ASP Pullteq M-5E

![ASP Pullteq M-5E plugin window](plugins/devices/pullteq-m5e/manual/images/plugin.png)

**[Download](https://cloudsp.gumroad.com/l/asp-pullteq-m5e)** · VST3 and CLAP · Windows, macOS, Linux

A passive midrange equalizer with a tube make-up stage, as a free audio plugin (VST3 and CLAP).
**Inspired by the Pultec MEQ-5.**

- **ASP** stands for **Analog Simulation Project**: a series of plugins by ClouDSP that model
  classic analog studio equipment.
- **Pullteq M-5E** is our model of a classic passive tube equalizer made only for the midrange,
  where voices, guitars, snares and pianos have their body and their bite.
- The name is our own. The plugin is an independent model and is not made or endorsed by any
  hardware maker.

## What it does

- **Low Peak** boosts the low mids at 200, 300, 500, 700 or 1000 Hz.
- **Dip** cuts at one of 11 frequencies from 200 Hz to 7 kHz.
- **High Peak** boosts the high mids at 1.5, 2, 3, 4 or 5 kHz.
- All three work at the same time and pull on each other, as in the original circuit.
- A tube stage that adds gentle warmth when you push it.
- Input and output trims, dry/wet mix, A/B compare and 46 factory presets.
- Optional oversampling (1x, 2x or 4x), with separate settings for playback and rendering.

## How it was made

- The equalizer part is solved as the published circuit: its coils, capacitors and potentiometers.
- The exact part values, the knob curves and the tube stage were then fitted to
  UADx Pultec MEQ-5 1.2.16, our main reference. The tube stage is a compact model of that sound,
  not a simulation of every tube.
- We measured no hardware unit, so we do not claim how close it is to one. Old units also differ
  from each other.

## How it measures

We measured ASP Pullteq M-5E and two other plugins of the same kind at identical settings (48 kHz).
Each graph lists the exact settings under its title, so you can check them on your own copy.

**1. What does turning up the Low Peak do?**

![Low Peak at 500 Hz, four amounts](plugins/devices/pullteq-m5e/manual/images/comparison-1-low-peak-amounts.png)

**2. What does the Dip cut at different frequency settings?**

![Dip at four frequencies](plugins/devices/pullteq-m5e/manual/images/comparison-2-dip-frequencies.png)

**3. What does a single High Peak do?**

![High Peak at 1.5 kHz](plugins/devices/pullteq-m5e/manual/images/comparison-3-single-high-peak.png)

**4. What happens when a Low Peak and a Dip sit side by side?**

![Low Peak and Dip together](plugins/devices/pullteq-m5e/manual/images/comparison-4-low-peak-and-dip.png)

**5. What do all three sections do together?**

![All three sections together](plugins/devices/pullteq-m5e/manual/images/comparison-5-all-three-sections.png)

**6. How much distortion does it add as you push the level?**

![Distortion against input level](plugins/devices/pullteq-m5e/manual/images/comparison-6-distortion.png)

**7. Which overtones does it add, and how loud are they?**

![Added harmonics at 0 dBFS](plugins/devices/pullteq-m5e/manual/images/comparison-7-harmonics.png)

How to read these honestly:

- The other plugins in the graphs are UADx Pultec MEQ-5 1.2.16 and RF-MQ-5 0.5.5. The graphs show plugins only, so they show how the plugins differ, not which one is closest to any real unit.
- We fitted ASP to UADx Pultec MEQ-5, so those two lying close is by design.
- UADx Pultec MEQ-5 and RF-MQ-5 are trademarks of their respective owners. They are named only to say what was measured; their owners have not endorsed or reviewed this plugin.
- Dials run from 0 to 10.

Each graph is explained in the [user manual](plugins/devices/pullteq-m5e/manual/manual.md#10-how-it-measures).

Version: 1.0.0. User manual: [manual.md](plugins/devices/pullteq-m5e/manual/manual.md).

## Formats and platforms

| | Windows 10/11 (x64) | macOS 12+ | Linux (x64) |
|---|---|---|---|
| VST3 | yes | yes | yes |
| CLAP | yes | yes | yes |

## Download

Download the plugin from [Gumroad](https://cloudsp.gumroad.com/l/asp-pullteq-m5e). It is free: enter 0,
or pay what you like.

The [Releases](https://github.com/cloudsp-audio/asp-pullteq-m5e/releases) page has the list of
changes and the PDF manual for each version.

### macOS: first start

The Mac builds are signed, but not yet with a paid Apple developer certificate, so macOS marks a
downloaded copy as "from an unidentified developer". After copying the plugin into your plugin
folder, clear that mark once in Terminal:

```
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"ASP Pullteq M-5E.vst3"
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/CLAP/"ASP Pullteq M-5E.clap"
```

A plugin you build yourself on your own Mac does not need this.

<details>
<summary><b>Build from source</b> (for developers)</summary>

You need:

- CMake 3.25 or newer and Git.
- A C++20 compiler: Visual Studio 2022 or newer (Windows), Xcode 14 or newer (macOS), GCC 11+ or
  Clang 14+ (Linux).
- Python 3 (optional, for `scripts/build.py`).

JUCE is downloaded automatically (version 9.0.5). If you already have JUCE, set the `JUCE_DIR`
environment variable to its folder to skip the download.

The shared code lives in a second repository,
[asp-framework](https://github.com/cloudsp-audio/asp-framework), included here as a git submodule
in `framework/`. Clone with `--recursive` so it comes along. If you cloned without it, run
`git submodule update --init --recursive`.

### Windows

Open "Developer PowerShell for VS" (or any terminal where `cmake` and `git` work), then:

```
git clone --recursive https://github.com/cloudsp-audio/asp-pullteq-m5e.git
cd asp-pullteq-m5e
cmake -B build
cmake --build build --config Release --parallel 4
```

### macOS

```
git clone --recursive https://github.com/cloudsp-audio/asp-pullteq-m5e.git
cd asp-pullteq-m5e
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
```

### Linux

Install the packages JUCE needs first (Ubuntu/Debian):

```
sudo apt-get update
sudo apt-get install -y build-essential cmake git libasound2-dev libjack-jackd2-dev \
  libcurl4-openssl-dev libfreetype-dev libfontconfig1-dev libx11-dev libxcomposite-dev \
  libxcursor-dev libxext-dev libxi-dev libxinerama-dev libxrandr-dev libxrender-dev \
  libglu1-mesa-dev mesa-common-dev
```

Then:

```
git clone --recursive https://github.com/cloudsp-audio/asp-pullteq-m5e.git
cd asp-pullteq-m5e
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
```

### Where the plugins end up

```
build/plugins/devices/pullteq-m5e/pullteq_m5e_plugin_artefacts/Release/VST3/ASP Pullteq M-5E.vst3
build/plugins/devices/pullteq-m5e/pullteq_m5e_plugin_artefacts/Release/CLAP/ASP Pullteq M-5E.clap
```

Copy them into your plugin folder:

| | VST3 | CLAP |
|---|---|---|
| Windows | `C:\Program Files\Common Files\VST3` | `C:\Program Files\Common Files\CLAP` |
| macOS | `~/Library/Audio/Plug-Ins/VST3` | `~/Library/Audio/Plug-Ins/CLAP` |
| Linux | `~/.vst3` | `~/.clap` |

### Options

| Option | Default | Meaning |
|---|---|---|
| `ASP_BUILD_TESTS` | `OFF` | Also build the device tests (downloads Catch2). Run them with `ctest --test-dir build -C Release`. |
| `JUCE_DIR` | empty | Path to a JUCE checkout. Empty means "download JUCE 9.0.5". |

Or use the script, which runs the same commands: `python scripts/build.py` (add `--tests` for the
tests).

</details>

## Contributing

Issues and pull requests are welcome. Please read [CONTRIBUTING.md](CONTRIBUTING.md) first.
`main` holds the released versions; `develop` holds the next one.

## Licence

GNU Affero General Public License version 3 (AGPL-3.0), see [LICENSE](LICENSE). Third-party code
and its licences are listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Independence and trademarks

ASP Pullteq M-5E is an independent work by ClouDSP. "Inspired by" means only this: we studied
publicly available information about how the original hardware works, measured the output of
existing software, and wrote our own model.

- It is not made, licensed, sponsored or endorsed by the maker of the original hardware or by any
  other company, and ClouDSP has no connection to them.
- It contains no code, artwork or other material from any hardware or plugin maker. The code, the
  graphics and the name are our own.
- It does not claim to be the original hardware or an official version of it.

Pultec and MEQ-5 are trademarks of their owner, named here only to say which hardware inspired this plugin.
VST is a registered trademark of Steinberg Media Technologies GmbH.
