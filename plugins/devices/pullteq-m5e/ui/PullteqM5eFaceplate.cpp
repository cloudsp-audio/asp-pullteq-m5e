#include "PullteqM5eFaceplate.h"

#include "ParameterLayout.h"

#include <algorithm>
#include <utility>

namespace {

constexpr float knobHitRadius = 36.0f;
constexpr float ledHitRadius = 24.0f;
constexpr float powerOffDegrees = 45.0f;
constexpr float switchOutDegrees = -180.0f;
constexpr int readoutHeight = 20;
} // namespace

juce::Rectangle<int> PullteqM5eFaceplate::readoutBoundsFor(const PullteqM5eControl &anchor) {
  const int width = juce::roundToInt(anchor.radius() * 2.0f);
  const int centreY = anchor.getBounds().getCentreY();
  const int radius = juce::roundToInt(anchor.radius());
  const int belowY = centreY + radius;
  const int aboveY = centreY - radius - readoutHeight;
  const int y = std::clamp(anchor.readoutAbove ? aboveY : belowY, 0,
                           PullteqM5eFaceplate::height - readoutHeight);
  const int x = std::clamp(anchor.getBounds().getCentreX() - width / 2, 0,
                           PullteqM5eFaceplate::width - width);
  return {x, y, width, readoutHeight};
}

PullteqM5eFaceplate::PullteqM5eFaceplate(juce::AudioProcessorValueTreeState &state,
                                 const analog::topbar::Theme &themeToUse)
    : apvts(state), theme(themeToUse), plate(*art), readout(theme) {
  setOpaque(true);
  setSize(width, height);

  // Centres and selector angles are measured from the approved mockup.
  addSelector({187, 138}, "low_peak_freq", {-60, -30, 0, 30, 60});
  addDial({310, 138}, "low_peak_boost");
  addSelector({440, 138}, "dip_freq",
              {-150, -120, -90, -60, -30, 0, 30, 60, 90, 120, 150});
  addDial({563, 138}, "dip_atten");
  addSelector({686, 138}, "high_peak_freq", {-60, -30, 0, 30, 60});
  addDial({810, 138}, "high_peak_boost");
  addToggles();
  addChildComponent(readout);
}

void PullteqM5eFaceplate::paint(juce::Graphics &g) {
  const double physicalScale = static_cast<double>(g.getInternalContext().getPhysicalPixelScaleFactor());
  plate.useScale(physicalScale);
  const auto &current = plate.plate();
  g.fillAll(current.edgeColour);
  // Drawn 1:1 in device pixels: no resampling of the cached plate.
  const juce::Graphics::ScopedSaveState state(g);
  g.addTransform(
      juce::AffineTransform::scale(static_cast<float>(1.0 / physicalScale)));
  g.drawImageAt(current.image, 0, 0);
}

void PullteqM5eFaceplate::addControl(std::unique_ptr<PullteqM5eControl> control) {
  control->setReadoutCallback(
      [this](const PullteqM5eControl &anchor, const juce::String &text) {
        if (typeInBox != nullptr)
          return;
        if (text.isEmpty())
          readout.hide();
        else
          readout.show(readoutBoundsFor(anchor), text);
      });
  control->setTypeInCallback([this](PullteqM5eControl &anchor) { openTypeIn(anchor); });
  addAndMakeVisible(*control);
  controls.push_back(std::move(control));
}

void PullteqM5eFaceplate::addDial(juce::Point<int> centre, const char *parameterId) {
  addControl(std::make_unique<DialKnob>(*art, centre,
                                        apvts.getParameter(parameterId)));
}

void PullteqM5eFaceplate::addSelector(juce::Point<int> centre, const char *parameterId,
                                      std::vector<float> angles) {
  addControl(std::make_unique<SelectorKnob>(
      *art, centre, apvts.getParameter(parameterId), std::move(angles)));
}

void PullteqM5eFaceplate::addToggles() {
  // x_bypass true means bypassed, which is Power OFF: dragging Power up sets
  // it true (OFF, knob turns right), down false (ON, knob turns left).
  // eq_in is the In/Out switch: up
  // sets IN (0 degrees), down sets OUT (-180 degrees).
  power = std::make_unique<ToggleState>(apvts.getParameter(analog::pullteq_m5e::shell::bypassId), false);
  eqIn = std::make_unique<ToggleState>(apvts.getParameter("eq_in"), true);
  const PullteqM5eArt &images = *art;
  const auto onOff = [](bool bypassed) {
    return juce::String(bypassed ? "OFF" : "ON");
  };

  addControl(std::make_unique<ToggleControl>(
      images, juce::Point<int>{893, 193}, knobHitRadius, *power,
      [](const ToggleControl &self, juce::Graphics &g, float bypassed) {
        self.drawPart(g, PullteqM5eArt::Part::knobPower, bypassed * powerOffDegrees);
      },
      onOff, true, ToggleControl::Motion::Rotate));
  controls.back()->readoutAbove = true;

  // At rest exactly one LED image is drawn, as before; mid-fade the lit
  // image is laid over the dark one.
  addControl(std::make_unique<ToggleControl>(
      images, juce::Point<int>{893, 83}, ledHitRadius, *power,
      [](const ToggleControl &self, juce::Graphics &g, float bypassed) {
        const float lit = 1.0f - bypassed;
        if (lit < 1.0f)
          self.drawPart(g, PullteqM5eArt::Part::ledOff, 0.0f);
        if (lit > 0.0f)
          self.drawPart(g, PullteqM5eArt::Part::ledOn, 0.0f, lit);
      },
      onOff, false, ToggleControl::Motion::Fade));

  addControl(std::make_unique<ToggleControl>(
      images, juce::Point<int>{92, 138}, knobHitRadius, *eqIn,
      [](const ToggleControl &self, juce::Graphics &g, float in) {
        self.drawPart(g, PullteqM5eArt::Part::switchLever,
                      in >= 0.5f ? 0.0f : switchOutDegrees);
      },
      [](bool in) { return juce::String(in ? "IN" : "OUT"); },
      true));
}

void PullteqM5eFaceplate::openTypeIn(PullteqM5eControl &control) {
  auto *parameter = control.typeInParameter();
  if (parameter == nullptr || typeInBox != nullptr)
    return;
  readout.hide();
  typeInAnchor = &control;
  const juce::Component::SafePointer<PullteqM5eFaceplate> self(this);
  typeInBox = std::make_unique<analog::topbar::ValueEntryBox>(
      theme, analog::topbar::displayText(*parameter),
      [self, parameter](bool accepted, const juce::String &text) {
        if (self == nullptr)
          return;
        if (accepted)
          analog::topbar::applyTypedText(*parameter, text);
        self->closeTypeInLater();
      });
  typeInBox->setBounds(readoutBoundsFor(control));
  addAndMakeVisible(*typeInBox);
  typeInBox->toFront(true);
  typeInBox->focusAndSelectAll();
}

void PullteqM5eFaceplate::closeTypeInLater() {
  const juce::Component::SafePointer<PullteqM5eFaceplate> self(this);
  juce::MessageManager::callAsync([self] {
    if (self == nullptr)
      return;
    self->typeInBox.reset();
    if (self->typeInAnchor != nullptr)
      self->typeInAnchor->refreshReadout();
  });
}
