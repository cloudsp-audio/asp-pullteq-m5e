# Architecture

This repository holds one plugin. Everything the ASP plugins share comes from
[asp-framework](https://github.com/cloudsp-audio/asp-framework), a git submodule in `framework/`.

```
core/devices/pullteq-m5e/        the sound model (plain C++20, no JUCE)
plugins/devices/pullteq-m5e/     the plugin a DAW loads
  PluginProcessor.*                wrapper: parameters, state, oversampling, A/B, presets
  parameters/                      parameter list and factory preset order
  presets/                         factory presets (embedded in the plugin)
  ui/                              front panel
  artwork/                         front panel graphics (SVG)
  manual/                          user manual
tests/                           device tests (optional, ASP_BUILD_TESTS=ON)
framework/                       asp-framework (submodule)
```

## The sound model

`core/devices/pullteq-m5e/` follows the signal path of the circuit:

1. `InputSource` - the source impedance in front of the equalizer.
2. `PassiveNetwork` - the passive equalizer network (coils, capacitors and potentiometers), solved
   as a small circuit each sample. `SecondaryReferenceEqValues.h` holds the fitted part values and
   `DialLaw.h` the knob curves.
3. `MatchedAmplifier` - the tube make-up amplifier and the input transformer as one compact fitted
   model.
4. `OutputStage` - the high end of the amplifier and the transformers.

`TubeAmplifier`, `AmplifierCircuit` and `AmplifierTables` are an older circuit-level amplifier. The
plugin does not use it; a setting in `PullteqM5eConfig.h` selects it.

`PullteqM5e` joins the stages, smooths control changes and implements the framework's
`DeviceProcessor` interface. `PullteqM5eParameters.h` lists the parameters.

## The plugin

`PluginProcessor` turns the model into a JUCE plugin. The framework adds trims, dry/wet mix,
oversampling (1x, 2x, 4x), A/B compare, presets and the top bar. Parameter IDs and the plugin
identity (codes, bundle and CLAP IDs) never change between versions, so saved sessions keep
working.

## Build

The top-level `CMakeLists.txt` points `ANALOG_FRAMEWORK_DIR` at `framework/`, gets JUCE and
clap-juce-extensions through `framework/cmake/AspDependencies.cmake`, adds the framework's core
library plus this repository's model sources, and then adds `plugins/devices/pullteq-m5e/`.
