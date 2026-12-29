#pragma once

#include "PullteqM5eArt.h"
#include "PullteqM5eControls.h"
#include "ui/topbar/TopBarTheme.h"
#include "ui/topbar/ValueEntry.h"
#include "ui/topbar/ValueReadout.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <memory>
#include <vector>

// The 1000x276 hardware front: backplate, the six knobs, EQ In, Power and its
// lamp. Needs only the parameter tree.
class PullteqM5eFaceplate : public juce::Component {
public:
  static constexpr int width = PullteqM5eArt::backplateWidth;
  static constexpr int height = PullteqM5eArt::backplateHeight;

  PullteqM5eFaceplate(juce::AudioProcessorValueTreeState &state,
                      const analog::topbar::Theme &themeToUse);

  // Builds the backplate for a device scale ahead of the first paint
  // (message thread).
  void prepareForScale(double physicalScale) { plate.useScale(physicalScale); }
  juce::Colour edgeColour() const { return plate.plate().edgeColour; }

  void paint(juce::Graphics &g) override;

private:
  void addControl(std::unique_ptr<PullteqM5eControl> control);
  void addDial(juce::Point<int> centre, const char *parameterId);
  void addSelector(juce::Point<int> centre, const char *parameterId,
                   std::vector<float> angles);
  void addToggles();
  void openTypeIn(PullteqM5eControl &control);
  void closeTypeInLater();
  static juce::Rectangle<int> readoutBoundsFor(const PullteqM5eControl &anchor);

  juce::AudioProcessorValueTreeState &apvts;
  const analog::topbar::Theme theme;
  juce::SharedResourcePointer<PullteqM5eArt> art;
  std::unique_ptr<ToggleState> power;
  std::unique_ptr<ToggleState> eqIn;
  std::vector<std::unique_ptr<PullteqM5eControl>> controls;
  PlateHolder plate;
  analog::topbar::ValueReadout readout;
  std::unique_ptr<analog::topbar::ValueEntryBox> typeInBox;
  juce::Component::SafePointer<PullteqM5eControl> typeInAnchor;
};
