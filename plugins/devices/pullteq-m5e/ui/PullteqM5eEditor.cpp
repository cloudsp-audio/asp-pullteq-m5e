#include "PullteqM5eEditor.h"

#include "PullteqM5eArtData.h"

#include <algorithm>
#include <cmath>

#include "settings/AnimationState.h"
#include "settings/GpuAccelerationState.h"
#include "settings/TrimLinkProperty.h"
#include "settings/UiScaleProperty.h"
#include "ui/topbar/ControlMotion.h"
#include "ui/topbar/InputLog.h"

namespace {

constexpr int designWidth = PullteqM5eFaceplate::width;
constexpr int designHeight = PullteqM5eFaceplate::height;
constexpr int barHeight = analog::topbar::metrics::barHeight;
constexpr int editorHeight = barHeight + designHeight;
constexpr int refreshHz = 4;
// Main plate fill of
// plugins/devices/pullteq-m5e/artwork/flat-minimal/svg/backplate.svg.
const juce::Colour backplateColour(32, 96, 145);

int sanitisedPercent(const juce::var &stored) {
  constexpr int choices[] = {75, 85, 100, 150, 200};
  if (!(stored.isInt() || stored.isInt64() || stored.isDouble()))
    return defaultUiScalePercent;
  const int percent = static_cast<int>(stored);
  int nearest = defaultUiScalePercent;
  for (const int choice : choices)
    if (std::abs(choice - percent) < std::abs(nearest - percent))
      nearest = choice;
  return nearest;
}

} // namespace

PullteqM5eEditor::PullteqM5eEditor(
    juce::AudioProcessor &processor, juce::AudioProcessorValueTreeState &state,
    OversamplingDiagnosticsProvider diagnostics,
    analog::presets::PresetManager *presets,
    analog::abcompare::AbCompare *abCompare,
    std::unique_ptr<PullteqM5eEditorResources> *resourceHolder)
    : juce::AudioProcessorEditor(processor), apvts(state),
      diagnostics(std::move(diagnostics)), presets(presets),
      uiScalePercent(sanitisedPercent(
          state.state.getProperty(uiScalePercentKey, defaultUiScalePercent))),
      gpuAcceleration(static_cast<bool>(
          state.state.getProperty(analog::settings::gpuAccelerationKey,
                                  analog::settings::defaultGpuAcceleration))),
      resources(resourceHolder != nullptr ? resourceHolder : &ownedResources) {
  if (abCompare != nullptr)
    abAdapter = std::make_unique<PullteqM5eAbAdapter>(*abCompare);
  setResizable(false, false);
  applyAnimations(storedAnimations());
  content.onPaint = [this](juce::Graphics &g) { paintContent(g); };
  content.setOpaque(true);
  content.setSize(designWidth, editorHeight);
  addAndMakeVisible(content);
  applyUiScale();

  const juce::Component::SafePointer<PullteqM5eEditor> self(this);
  placeholder = std::make_unique<LoadingPlaceholder>([self] {
    juce::MessageManager::callAsync([self] {
      if (self != nullptr)
        self->buildContent();
    });
  });
  addAndMakeVisible(*placeholder);
  placeholder->setBounds(getLocalBounds());
  // The CLAP wrapper leaves wrapperType undefined.
  const auto wrapper = processor.wrapperType;
  if (wrapper == juce::AudioProcessor::wrapperType_VST3 ||
      wrapper == juce::AudioProcessor::wrapperType_Undefined)
    earlyCover = std::make_unique<EarlyLoadingCover>(
        *this, PullteqM5eArtData::loading_placeholder_bmp,
        static_cast<std::size_t>(
            PullteqM5eArtData::loading_placeholder_bmpSize),
        wrapper == juce::AudioProcessor::wrapperType_VST3);
  analog::topbar::inputlog::attachGlobalMouseLog();
}

void PullteqM5eEditor::buildContent() {
  if (faceplate != nullptr)
    return;
  if (*resources == nullptr)
    *resources = std::make_unique<PullteqM5eEditorResources>();
  faceplate = std::make_unique<PullteqM5eFaceplate>(
      apvts, analog::topbar::Theme::forBackplate(backplateColour));
  faceplate->setTopLeftPosition(0, barHeight);
  content.addAndMakeVisible(*faceplate);

  topBar = std::make_unique<analog::topbar::TopBar>(makeBarConfig());
  topBar->setTopLeftPosition(0, 0);
  content.addAndMakeVisible(*topBar);
}

analog::topbar::TopBarConfig PullteqM5eEditor::makeBarConfig() {
  if (!diagnostics)
    diagnostics = [] { return OversamplingDiagnosticsView{}; };
  analog::topbar::TopBarConfig config{apvts};
  config.processor = getAudioProcessor();
  config.presets = presets;
  config.abSwitch = abAdapter.get();
  config.diagnostics = diagnostics;
  config.uiScalePercent = [this] { return uiScalePercent; };
  config.setUiScalePercent = [this](int percent) {
    setUiScalePercent(percent);
  };
  config.gpuAccelerationAvailable = [this] {
    return renderingEngineChoiceAvailable();
  };
  config.gpuAcceleration = [this] { return gpuAcceleration; };
  config.setGpuAcceleration = [this](bool on) { setGpuAcceleration(on); };
  config.animations = [this] { return animations; };
  config.setAnimations = [this](bool on) { setAnimations(on); };
  config.onSaveStartupDefaults = [this] {
    if (onSaveStartupDefaults)
      onSaveStartupDefaults();
  };
  config.theme = analog::topbar::Theme::forBackplate(backplateColour);
  config.manualFileName = "ASP Pullteq M-5E Manual.pdf";
  config.onlineManualUrl =
      "https://github.com/cloudsp-audio/asp-pullteq-m5e/blob/main/plugins/"
      "devices/pullteq-m5e/manual/manual.md";
  config.repositoryUrl = "https://github.com/cloudsp-audio/asp-pullteq-m5e";
  config.trimLinkKey = trimLinkKey;
  config.trimLinkDefault = defaultTrimLink;
  return config;
}

const juce::AudioProcessorParameter *
PullteqM5eEditor::hostParameterOf(juce::Component &component) {
  if (auto *toggle = dynamic_cast<ToggleControl *>(&component))
    return toggle->hostParameter();
  if (auto *control = dynamic_cast<PullteqM5eControl *>(&component))
    return control->typeInParameter();
  return nullptr;
}

PullteqM5eEditor::~PullteqM5eEditor() { stopTimer(); }

void PullteqM5eEditor::prepareForScale(double physicalScale) {
  buildContent();
  earlyCover.reset();
  placeholder.reset();
  faceplate->prepareForScale(physicalScale);
}

void PullteqM5eEditor::resized() {
  if (placeholder != nullptr)
    placeholder->setBounds(getLocalBounds());
}

void PullteqM5eEditor::Content::paint(juce::Graphics &g) {
  if (onPaint)
    onPaint(g);
}

void PullteqM5eEditor::setUiScalePercent(int percent) {
  percent = sanitisedPercent(percent);
  if (percent == uiScalePercent)
    return;
  uiScalePercent = percent;
  apvts.state.setProperty(uiScalePercentKey, percent, nullptr);
  applyUiScale();
}

void PullteqM5eEditor::setGpuAcceleration(bool enabled) {
  if (enabled == gpuAcceleration)
    return;
  gpuAcceleration = enabled;
  apvts.state.setProperty(analog::settings::gpuAccelerationKey, enabled,
                          nullptr);
  applyRenderingEngine();
}

void PullteqM5eEditor::setAnimations(bool on) {
  if (on == animations)
    return;
  apvts.state.setProperty(analog::settings::animationsKey, on, nullptr);
  applyAnimations(on);
}

bool PullteqM5eEditor::storedAnimations() const {
  return static_cast<bool>(apvts.state.getProperty(
      analog::settings::animationsKey, analog::settings::defaultAnimations));
}

// Marks this editor, so it covers every faceplate and top-bar control inside
// it.
void PullteqM5eEditor::applyAnimations(bool on) {
  animations = on;
  analog::topbar::ControlMotion::setAnimationsEnabled(*this, on);
}

bool PullteqM5eEditor::renderingEngineChoiceAvailable() const {
  auto *peer = getPeer();
  return peer != nullptr && peer->getAvailableRenderingEngines().size() > 1;
}

// The engine active when a peer is first seen is the platform default.
void PullteqM5eEditor::applyRenderingEngine() {
  auto *peer = getPeer();
  if (peer == nullptr) {
    enginePeer = nullptr;
    return;
  }
  const auto engines = peer->getAvailableRenderingEngines();
  if (engines.size() < 2)
    return;
  if (peer != enginePeer) {
    enginePeer = peer;
    if (defaultEngineIndex < 0)
      defaultEngineIndex = peer->getCurrentRenderingEngine();
  }
  int target = defaultEngineIndex;
  if (!gpuAcceleration)
    for (int i = 0; i < engines.size(); ++i)
      if (engines[i].containsIgnoreCase("Software"))
        target = i;
  if (peer->getCurrentRenderingEngine() != target)
    peer->setCurrentRenderingEngine(target);
}

void PullteqM5eEditor::visibilityChanged() { updateTimer(); }

void PullteqM5eEditor::parentHierarchyChanged() {
  if (earlyCover != nullptr && getPeer() != nullptr)
    earlyCover->editorWindowCreated();
  updateTimer();
  applyRenderingEngine();
}

// JUCE's VST3 attached() asks this after the host has set its frame and before
// it creates the editor's window, which can block for a second (first-time
// DirectX set-up) before JUCE reports the size. FL Studio keeps its frame at a
// default size until that report, cropping the early cover, so the size is
// reported here first.
bool PullteqM5eEditor::wantsLayerBackedView() const {
  if (processor.wrapperType == juce::AudioProcessor::wrapperType_VST3 &&
      getPeer() == nullptr)
    const_cast<PullteqM5eEditor *>(this)->askHostToFitEditor();
  return juce::AudioProcessorEditor::wantsLayerBackedView();
}

// The VST3 wrapper reports the editor's size to the host whenever the editor's
// bounds change; a 1 px move and back changes nothing else.
void PullteqM5eEditor::askHostToFitEditor() {
  setTopLeftPosition(0, 1);
  setTopLeftPosition(0, 0);
}

void PullteqM5eEditor::updateTimer() {
  if (isShowing())
    startTimerHz(refreshHz);
  else
    stopTimer();
}

void PullteqM5eEditor::timerCallback() {
  if (topBar != nullptr)
    topBar->refresh();
  const bool storedGpu = static_cast<bool>(
      apvts.state.getProperty(analog::settings::gpuAccelerationKey,
                              analog::settings::defaultGpuAcceleration));
  const bool gpuChanged = storedGpu != gpuAcceleration;
  gpuAcceleration = storedGpu;
  if (gpuChanged || getPeer() != enginePeer)
    applyRenderingEngine();
  if (const bool storedOn = storedAnimations(); storedOn != animations)
    applyAnimations(storedOn);
  const int stored = sanitisedPercent(
      apvts.state.getProperty(uiScalePercentKey, defaultUiScalePercent));
  if (stored == uiScalePercent)
    return;
  uiScalePercent = stored;
  applyUiScale();
}

void PullteqM5eEditor::applyUiScale() {
  const float factor = static_cast<float>(uiScalePercent) / 100.0f;
  content.setTransform(juce::AffineTransform::scale(factor));
  setSize(juce::roundToInt(designWidth * factor),
          juce::roundToInt(editorHeight * factor));
}

void PullteqM5eEditor::paintContent(juce::Graphics &g) {
  if (faceplate == nullptr)
    return;
  faceplate->prepareForScale(static_cast<double>(
      g.getInternalContext().getPhysicalPixelScaleFactor()));
  g.fillAll(faceplate->edgeColour());
}

void PullteqM5eEditor::paintOverChildren(juce::Graphics &) {
  if (faceplate == nullptr || placeholder == nullptr)
    return;
  const juce::Component::SafePointer<PullteqM5eEditor> self(this);
  juce::MessageManager::callAsync([self] {
    if (self == nullptr || self->placeholder == nullptr)
      return;
    self->earlyCover.reset();
    self->placeholder->fadeOut([self] { self->placeholder.reset(); });
  });
}
