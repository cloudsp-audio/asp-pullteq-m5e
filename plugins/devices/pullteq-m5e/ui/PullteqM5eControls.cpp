#include "PullteqM5eControls.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr float dialWheelStep = 0.1f;
constexpr float selectorPixelsPerStep = 30.0f;
constexpr int toggleDragThresholdPx = 6;
constexpr float dialMinDegrees = -150.0f;
constexpr float dialSpanDegrees = 300.0f;

bool isResetGesture(const juce::MouseEvent &e) { return e.mods.isAltDown(); }

// A double-click arrives as a second mouseDown with a click count of 2.
bool isTypeInGesture(const juce::MouseEvent &e) {
  return e.getNumberOfClicks() > 1;
}

} // namespace

PullteqM5eControl::PullteqM5eControl(const PullteqM5eArt &artToUse, juce::Point<int> centre,
                             float radius)
    : art(artToUse), hitRadius(radius) {
  const int half = PullteqM5eArt::canvasLogicalPx / 2;
  setBounds(centre.x - half, centre.y - half, PullteqM5eArt::canvasLogicalPx,
            PullteqM5eArt::canvasLogicalPx);
}

bool PullteqM5eControl::hitTest(int x, int y) {
  const float half = PullteqM5eArt::canvasLogicalPx / 2.0f;
  return std::hypot(x - half, y - half) <= hitRadius;
}

void PullteqM5eControl::drawPart(juce::Graphics &g, PullteqM5eArt::Part part,
                             float degrees, float opacity) const {
  art.drawPart(g, part, degrees, opacity);
}

void PullteqM5eControl::showReadout() {
  if (readout)
    readout(*this, readoutText());
}

void PullteqM5eControl::requestTypeIn() {
  if (typeIn && typeInParameter() != nullptr)
    typeIn(*this);
}

void PullteqM5eControl::hideReadoutUnlessDragging() {
  if (readout && !dragging)
    readout(*this, {});
}

DialKnob::DialKnob(const PullteqM5eArt &artToUse, juce::Point<int> centre,
                   juce::RangedAudioParameter *parameter)
    : PullteqM5eControl(artToUse, centre, 36.0f),
      link(parameter, 0.0f, [this] { valueArrived(); }) {}

// Only a live drag or the wheel is the user's hand; an Alt reset (click or
// held during a drag) glides like any other jump.
void DialKnob::valueArrived() {
  const bool handDrag =
      gestureStarted && gesture != nullptr && !gesture->holdsDefault();
  motion.followContinuous(link.value(), link.maximum() - link.minimum(),
                          handDrag || wheeling);
  repaint();
}

void DialKnob::paint(juce::Graphics &g) {
  const auto shown = static_cast<float>(motion.drawn(link.value()));
  drawPart(g, PullteqM5eArt::Part::knobPrimary,
           dialMinDegrees + (shown - link.minimum()) /
                                (link.maximum() - link.minimum()) *
                                dialSpanDegrees);
}

juce::String DialKnob::readoutText() const {
  return juce::String(link.value(), 1);
}

void DialKnob::mouseDown(const juce::MouseEvent &e) {
  if (e.mods.isPopupMenu()) return;
  if (isTypeInGesture(e)) {
    ignoreDrag = true;
    requestTypeIn();
    return;
  }
  ignoreDrag = false;
  gestureStarted = false;
  dragging = true;
  gesture = std::make_unique<analog::topbar::KnobGesture>(
      analog::topbar::KnobGesture::Config{link.minimum(), link.maximum(),
                                          link.defaultValue(), 1.0},
      e.mods);
}

void DialKnob::mouseDrag(const juce::MouseEvent &e) {
  if (ignoreDrag || gesture == nullptr)
    return;
  if (!gestureStarted) {
    if (e.getDistanceFromDragStart() < dragStartDistancePx)
      return;
    gestureStarted = true;
    link.beginGesture();
    link.setDuringGesture(static_cast<float>(
        gesture->begin(link.value(), e.getMouseDownPosition().y,
                       analog::topbar::KnobGesture::liveModifiers())));
  }
  link.setDuringGesture(static_cast<float>(gesture->drag(
      e.position.y, analog::topbar::KnobGesture::liveModifiers())));
  showReadout();
}

void DialKnob::modifierKeysChanged(const juce::ModifierKeys &mods) {
  if (gesture != nullptr && gestureStarted)
    link.setDuringGesture(static_cast<float>(gesture->refresh(mods)));
}

void DialKnob::mouseUp(const juce::MouseEvent &e) {
  if (gestureStarted) {
    link.endGesture();
  } else if (!ignoreDrag && gesture != nullptr && gesture->isResetClick(e.mods)) {
    link.setAsCompleteGesture(link.defaultValue());
  }
  gestureStarted = false;
  dragging = false;
  gesture.reset();
  if (!isMouseOver())
    hideReadoutUnlessDragging();
}

void DialKnob::mouseWheelMove(const juce::MouseEvent &,
                              const juce::MouseWheelDetails &w) {
  if (w.deltaY == 0.0f)
    return;
  const float direction = (w.deltaY > 0.0f) != w.isReversed ? 1.0f : -1.0f;
  const juce::ScopedValueSetter<bool> byWheel(wheeling, true);
  link.setAsCompleteGesture(std::clamp(link.value() + direction * dialWheelStep,
                                       link.minimum(), link.maximum()));
  showReadout();
}

SelectorKnob::SelectorKnob(const PullteqM5eArt &artToUse, juce::Point<int> centre,
                           juce::RangedAudioParameter *parameter,
                           std::vector<float> anglesDegrees)
    : PullteqM5eControl(artToUse, centre, 36.0f),
      angles(std::move(anglesDegrees)),
      link(parameter, 0.0f, [this] {
        motion.followStepped(index());
        repaint();
      }) {}

int SelectorKnob::index() const {
  return std::clamp(static_cast<int>(std::lround(link.value())), 0,
                    static_cast<int>(angles.size()) - 1);
}

// Positions between two detents interpolate their angles.
float SelectorKnob::angleAt(double position) const {
  const double last = static_cast<double>(angles.size() - 1);
  const double clamped = std::clamp(position, 0.0, last);
  const auto lower = static_cast<size_t>(std::floor(clamped));
  const auto upper = std::min(lower + 1, angles.size() - 1);
  const auto fraction = static_cast<float>(clamped - static_cast<double>(lower));
  return angles[lower] + (angles[upper] - angles[lower]) * fraction;
}

void SelectorKnob::paint(juce::Graphics &g) {
  drawPart(g, PullteqM5eArt::Part::knobParam, angleAt(motion.drawn(index())));
}

juce::String SelectorKnob::readoutText() const {
  return link.textFor(static_cast<float>(index()));
}

void SelectorKnob::moveTo(int newIndex, bool inGesture) {
  const auto target = static_cast<float>(
      std::clamp(newIndex, 0, static_cast<int>(angles.size()) - 1));
  if (target == link.value())
    return;
  if (inGesture)
    link.setDuringGesture(target);
  else
    link.setAsCompleteGesture(target);
}

void SelectorKnob::mouseDown(const juce::MouseEvent &e) {
  if (e.mods.isPopupMenu()) { ignoreDrag = true; return; }
  ignoreDrag = isTypeInGesture(e);
  if (ignoreDrag) {
    requestTypeIn();
    return;
  }
  ignoreDrag = isResetGesture(e);
  if (ignoreDrag) {
    link.setAsCompleteGesture(link.defaultValue());
    showReadout();
    return;
  }
  gestureStarted = false;
  dragging = true;
  dragStartIndex = index();
  dragStartY = e.position.y;
}

void SelectorKnob::mouseDrag(const juce::MouseEvent &e) {
  if (ignoreDrag)
    return;
  if (!gestureStarted) {
    if (e.getDistanceFromDragStart() < dragStartDistancePx)
      return;
    gestureStarted = true;
    link.beginGesture();
  }
  const auto steps = static_cast<int>(
      std::lround((dragStartY - e.position.y) / selectorPixelsPerStep));
  moveTo(dragStartIndex + steps, true);
  showReadout();
}

void SelectorKnob::mouseUp(const juce::MouseEvent &) {
  if (gestureStarted) {
    link.endGesture();
  }
  gestureStarted = false;
  dragging = false;
  if (!isMouseOver())
    hideReadoutUnlessDragging();
}

void SelectorKnob::mouseWheelMove(const juce::MouseEvent &,
                                  const juce::MouseWheelDetails &w) {
  if (w.deltaY == 0.0f)
    return;
  const int direction = (w.deltaY > 0.0f) != w.isReversed ? 1 : -1;
  moveTo(index() + direction, false);
  showReadout();
}

ToggleState::ToggleState(juce::RangedAudioParameter *parameter,
                         bool fallbackDefault)
    : link(parameter, fallbackDefault ? 1.0f : 0.0f, [this] {
        for (auto &listener : listeners)
          listener();
      }) {}

ToggleControl::ToggleControl(const PullteqM5eArt &artToUse, juce::Point<int> centre,
                             float hitRadius, ToggleState &toggleState,
                             PaintState paint, TextForState text, bool canDrag,
                             Motion motionMode)
    : PullteqM5eControl(artToUse, centre, hitRadius), state(toggleState),
      paintState(std::move(paint)), textForState(std::move(text)),
      draggable(canDrag), motionKind(motionMode),
      motion(*this, toggleState.get() ? 1.0 : 0.0) {
  state.addListener([this] {
    const double towardTrue = state.get() ? 1.0 : 0.0;
    if (motionKind == Motion::Rotate)
      motion.followStepped(towardTrue);
    else if (motionKind == Motion::Fade)
      motion.fadeTo(towardTrue);
    repaint();
    if (isMouseOver() || dragging)
      showReadout();
  });
}

void ToggleControl::paint(juce::Graphics &g) {
  const double actual = state.get() ? 1.0 : 0.0;
  paintState(*this, g, static_cast<float>(motion.drawn(actual)));
}

void ToggleControl::mouseDown(const juce::MouseEvent &) {
  if (juce::ModifierKeys::currentModifiers.isPopupMenu()) { rightClickIgnored = true; return; }
  rightClickIgnored = false;
  dragging = true;
  dragged = false;
  dragStartUp = state.get();
  if (draggable)
    state.beginGesture();
}

void ToggleControl::mouseDrag(const juce::MouseEvent &e) {
  if (rightClickIgnored) return;
  if (!draggable)
    return;
  const int movedDown = e.getDistanceFromDragStartY();
  if (std::abs(movedDown) > toggleDragThresholdPx)
    dragged = true;
  if (!dragged)
    return;
  bool up = dragStartUp;
  if (movedDown < -toggleDragThresholdPx)
    up = true;
  else if (movedDown > toggleDragThresholdPx)
    up = false;
  state.set(up);
  showReadout();
}

void ToggleControl::mouseUp(const juce::MouseEvent &e) {
  if (rightClickIgnored) return;
  const bool click = !dragged && e.getDistanceFromDragStart() <= toggleDragThresholdPx;
  if (!draggable) {
    if (click)
      state.toggle();
  } else {
    if (click)
      state.set(!state.get());
    state.endGesture();
  }
  dragged = false;
  repaint();
  dragging = false;
  if (!isMouseOver())
    hideReadoutUnlessDragging();
}
