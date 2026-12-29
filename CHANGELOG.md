# Changelog

All notable changes to this project are listed here. Versions follow
[Semantic Versioning](https://semver.org/).

## [1.0.0] - 2026-12-30

First public version.

- Passive midrange equalizer model with a tube make-up stage: Low Peak (5 frequencies), Dip (11)
  and High Peak (5), usable together, and an In/Out switch for the equalizer.
- Input and output trims with Link, dry/wet mix, A/B compare.
- 46 factory presets in 6 folders, plus a flat Default that leaves the level unchanged.
- Oversampling 1x, 2x or 4x, linear-phase or zero-latency, with separate settings for playback
  (starts at 2x linear-phase) and rendering (starts at 4x zero-latency). The menu shows the
  plugin's real latency, and the host gets it rounded to whole samples.
- Rests when no sound comes in, so it needs very little CPU in silence.
- PDF manual with graphs and a preset table.
- VST3 and CLAP on Windows, macOS and Linux. No standalone app is shipped.
