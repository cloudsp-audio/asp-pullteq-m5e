#include "PluginProcessor.h"

#include "AnimationState.h"
#include "GpuAccelerationState.h"
#include "ParameterLayout.h"
#include "StartupDefaults.h"
#include "TrimLinkProperty.h"
#include "UiScaleProperty.h"
#include "parameters/FactoryPresetHistory.h"
#include "parameters/FactoryPresets.h"
#include "parameters/ParameterText.h"
#include "parameters/ShortNamedParameter.h"
#include "ui/PullteqM5eEditor.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <exception>
#include <memory>
#include <optional>
#include <string_view>

namespace {

using namespace analog::pullteq_m5e;

using analog::parameters::ShortNamed;
using analog::parameters::ShortNames;
using analog::pullteq_m5e::shell::bypassId;
namespace oversampling = analog::oversampling;
constexpr int maxDeviceChannels = 2;
constexpr int versionHint = 1;

// D2: run inside a second OversampledDevice, it gives the dry signal the wet path's exact
// resampling delay (the Zero Latency filters delay highs more than lows).
class PassThroughDevice final : public analog::DeviceProcessor {
  public:
    void prepare(double, int, int) override {}
    void reset() noexcept override {}
    void process(float *const *, int, int) noexcept override {}
    bool setParameter(std::string_view, double) noexcept override { return false; }
    int getLatencySamples() const noexcept override { return 0; }
    int getTailSamples() const noexcept override { return 0; }
    std::uint64_t getStageResetCount() const noexcept override { return 0; }
};

constexpr const char *productSlug = "pullteq-m5e";
constexpr const char *inTrimId = "x_trim_in";
constexpr const char *outTrimId = "x_trim_out";
constexpr const char *mixId = "x_mix";
const juce::StringArray globalParameterIds{bypassId};
// Global options: live in the settings file only, never in the saved state, presets or A/B.
const char *const globalStateKeys[] = {uiScalePercentKey,
                                       analog::settings::gpuAccelerationKey,
                                       analog::settings::animationsKey,
                                       oversampling::realtimeFactorKey,
                                       oversampling::offlineFactorKey,
                                       oversampling::phaseKey,
                                       oversampling::offlinePhaseKey};

// Root properties written only into the saved session, never kept in the live state.
constexpr int stateVersion = 1;
constexpr const char *stateVersionKey = "x_state_version";
constexpr const char *pluginSlugKey = "x_plugin";
constexpr const char *pluginVersionKey = "x_plugin_version";

constexpr float trimMirrorToleranceDb = 0.01f;
// The latency/trim-link poll runs at 10 Hz while there is work and slows to 2 Hz when idle.
// Changes made on the message thread wake it at once; audio-thread changes (automation, the
// VST3 render-mode switch) wait for the next poll, as no lock-free wake exists.
constexpr int activePollMs = 100;
constexpr int idlePollMs = 500;
constexpr int idlePollStepMs = 100;

std::array<std::string_view, parameterCount> deviceParameterIds() {
    std::array<std::string_view, parameterCount> ids;
    for (std::size_t i = 0; i < parameterCount; ++i)
        ids[i] = parameterInfo[i].id;
    return ids;
}

void addTrim(juce::AudioProcessorValueTreeState::ParameterLayout &layout, const char *id,
             const juce::String &name, ShortNames shortNames) {
    layout.add(std::make_unique<ShortNamed<juce::AudioParameterFloat>>(
        std::move(shortNames), juce::ParameterID{id, versionHint}, name,
        juce::NormalisableRange<float>(analog::shared::GainTrim::kMinGainDb,
                                       analog::shared::GainTrim::kMaxGainDb, 0.1f),
        0.0f,
        analog::parameters::gainDbAttributes(analog::shared::GainTrim::kMinGainDb,
                                             analog::shared::GainTrim::kMaxGainDb, 0.0f)));
}

void addMix(juce::AudioProcessorValueTreeState::ParameterLayout &layout) {
    layout.add(std::make_unique<ShortNamed<juce::AudioParameterFloat>>(
        ShortNames{"Mix", "Mix"}, juce::ParameterID{mixId, versionHint}, "Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 100.0f,
        analog::parameters::percentAttributes(0.0f, 100.0f, 100.0f)));
}

juce::AudioProcessorValueTreeState::ParameterLayout createLayout() {
    auto layout = analog::pullteq_m5e::shell::createParameterLayout();
    addTrim(layout, inTrimId, "Input Trim", {"In Trim", "InTr"});
    addTrim(layout, outTrimId, "Output Trim", {"Out Trim", "OutT"});
    addMix(layout);
    return layout;
}

analog::presets::PresetConfig createPresetConfig() {
    analog::presets::PresetConfig config;
    config.pluginId = productSlug;
    config.pluginName = JucePlugin_Name;
    config.userFolder = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                            .getChildFile(analog::settings::companyName)
                            .getChildFile(config.pluginName)
                            .getChildFile("Presets");
    config.excludedParameterIds = globalParameterIds;
    config.excludedStateKeys = {uiScalePercentKey,
                                analog::settings::gpuAccelerationKey,
                                analog::settings::animationsKey,
                                oversampling::realtimeFactorKey,
                                oversampling::offlineFactorKey,
                                oversampling::phaseKey,
                                oversampling::offlinePhaseKey,
                                analog::abcompare::AbCompare::activeSlotKey,
                                analog::abcompare::AbCompare::comparisonKey};
    config.stateDefaults = {{trimLinkKey, defaultTrimLink}};
    config.embedded = &analog::pullteq_m5e::shell::factoryPresetFiles;
    config.factoryHistory.assign(std::begin(analog::presets::factoryPresetHistory),
                                 std::end(analog::presets::factoryPresetHistory));
    return config;
}

analog::settings::StartupDefaults builtInGlobalSettings() {
    analog::settings::StartupDefaults defaults;
    defaults.realtimeFactor = oversampling::defaultRealtimeFactor;
    defaults.offlineFactor = oversampling::defaultOfflineFactor;
    defaults.phase = oversampling::defaultPhase;
    defaults.offlinePhase = oversampling::defaultOfflinePhase;
    defaults.uiScalePercent = defaultUiScalePercent;
    defaults.gpuAcceleration = analog::settings::defaultGpuAcceleration;
    defaults.animations = analog::settings::defaultAnimations;
    return defaults;
}

// Reads the settings file if it exists; otherwise creates it from the built-in defaults.
analog::settings::StartupDefaults loadGlobalSettings() {
    auto &settings = analog::settings::UserSettings::shared();
    if (settings.file().existsAsFile()) {
        auto loaded = analog::settings::StartupDefaults::load(settings);
        return loaded;
    }
    const auto defaults = builtInGlobalSettings();
    defaults.save(settings);
    return defaults;
}

// The global options always come from the settings file, at startup and on every state load, so
// a project never brings its own. Bad or missing stored values read as the built-in default.
void applyGlobalSettings(juce::ValueTree &state) {
    const auto stored = loadGlobalSettings();
    state.setProperty(oversampling::realtimeFactorKey,
                      analog::shared::factorValue(
                          stored.realtimeFactor.value_or(oversampling::defaultRealtimeFactor)),
                      nullptr);
    state.setProperty(oversampling::offlineFactorKey,
                      analog::shared::factorValue(
                          stored.offlineFactor.value_or(oversampling::defaultOfflineFactor)),
                      nullptr);
    state.setProperty(oversampling::phaseKey,
                      oversampling::tokenOf(stored.phase.value_or(oversampling::defaultPhase)),
                      nullptr);
    state.setProperty(
        oversampling::offlinePhaseKey,
        oversampling::tokenOf(stored.offlinePhase.value_or(oversampling::defaultOfflinePhase)),
        nullptr);
    state.setProperty(uiScalePercentKey, stored.uiScalePercent.value_or(defaultUiScalePercent),
                      nullptr);
    state.setProperty(analog::settings::gpuAccelerationKey,
                      stored.gpuAcceleration.value_or(analog::settings::defaultGpuAcceleration),
                      nullptr);
    state.setProperty(analog::settings::animationsKey,
                      stored.animations.value_or(analog::settings::defaultAnimations), nullptr);
}

analog::abcompare::AbCompareConfig createAbCompareConfig() {
    analog::abcompare::AbCompareConfig config;
    config.excludedParameterIds = globalParameterIds;
    using analog::presets::PresetManager;
    config.slotStateKeys = {{trimLinkKey, defaultTrimLink},
                            {PresetManager::presetNameKey, juce::String()},
                            {PresetManager::presetPathKey, juce::String()},
                            {PresetManager::presetFactoryKey, false},
                            {PresetManager::presetValuesKey, juce::String()}};
    config.presetNameKey = PresetManager::presetNameKey;
    return config;
}

} // namespace

PullteqM5eProcessor::PullteqM5eProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters_(*this, nullptr, "state", createLayout()),
      presets_(parameters_, createPresetConfig()), abCompare_(parameters_, createAbCompareConfig()),
      device_([] { return std::make_unique<PullteqM5e>(); }, deviceParameterIds()),
      dryAligner_([] { return std::make_unique<PassThroughDevice>(); },
                  std::span<const std::string_view>{}) {
    for (std::size_t i = 0; i < parameterCount; ++i)
        rawValues_[i] = parameters_.getRawParameterValue(
            juce::String(parameterInfo[i].id.data(), parameterInfo[i].id.size()));
    bypassRaw_ = parameters_.getRawParameterValue(bypassId);
    bypassParameter_ = parameters_.getParameter(bypassId);
    inTrimRaw_ = parameters_.getRawParameterValue(inTrimId);
    outTrimRaw_ = parameters_.getRawParameterValue(outTrimId);
    mixRaw_ = parameters_.getRawParameterValue(mixId);
    parameters_.addParameterListener(inTrimId, this);
    parameters_.addParameterListener(outTrimId, this);
    applyGlobalSettings(parameters_.state);
    parameters_.state.addListener(this);
    refreshTrimLinkFlag();
    readOversamplingState();
    presets_.rescan();
    loadDefaultPreset();
    startTimer(activePollMs);
}

PullteqM5eProcessor::~PullteqM5eProcessor() {
    stopTimer();
    parameters_.state.removeListener(this);
    parameters_.removeParameterListener(inTrimId, this);
    parameters_.removeParameterListener(outTrimId, this);
}

// A fresh instance starts on the root-level "Default.aspreset" only (matched by relative path, so a
// Default in a subfolder is never used); a host-restored state replaces it later.
void PullteqM5eProcessor::loadDefaultPreset() {
    for (int i = 0; i < presets_.flatCount(); ++i)
        if (const auto *node = presets_.nodeAtFlatIndex(i);
            node != nullptr && !node->isFolder && node->relativePath == "Default.aspreset") {
            presets_.load(*node);
            return;
        }
}

void PullteqM5eProcessor::saveStartupDefaults() {
    analog::settings::StartupDefaults defaults;
    defaults.realtimeFactor = realtimeFactor_.load();
    defaults.offlineFactor = offlineFactor_.load();
    defaults.phase = realtimePhase_.load();
    defaults.offlinePhase = offlinePhase_.load();
    defaults.uiScalePercent =
        static_cast<int>(parameters_.state.getProperty(uiScalePercentKey, defaultUiScalePercent));
    defaults.gpuAcceleration = static_cast<bool>(parameters_.state.getProperty(
        analog::settings::gpuAccelerationKey, analog::settings::defaultGpuAcceleration));
    defaults.animations = static_cast<bool>(parameters_.state.getProperty(
        analog::settings::animationsKey, analog::settings::defaultAnimations));
    defaults.save(analog::settings::UserSettings::shared());
}

analog::shared::OversamplingFactor PullteqM5eProcessor::realtimeFactor() const noexcept {
    return realtimeFactor_.load();
}

analog::shared::OversamplingFactor PullteqM5eProcessor::offlineFactor() const noexcept {
    return offlineFactor_.load();
}

analog::shared::OversamplingPhase PullteqM5eProcessor::realtimePhase() const noexcept {
    return realtimePhase_.load();
}

analog::shared::OversamplingPhase PullteqM5eProcessor::offlinePhase() const noexcept {
    return offlinePhase_.load();
}

analog::shared::OversamplingPhase
PullteqM5eProcessor::activePhase(bool nonRealtime) const noexcept {
    return nonRealtime ? offlinePhase() : realtimePhase();
}

void PullteqM5eProcessor::readOversamplingState() {
    const auto &state = parameters_.state;
    realtimeFactor_ = oversampling::factorFromNumber(state[oversampling::realtimeFactorKey])
                          .value_or(oversampling::defaultRealtimeFactor);
    offlineFactor_ = oversampling::factorFromNumber(state[oversampling::offlineFactorKey])
                         .value_or(oversampling::defaultOfflineFactor);
    realtimePhase_ = oversampling::phaseFromToken(state[oversampling::phaseKey].toString())
                         .value_or(oversampling::defaultPhase);
    offlinePhase_ = oversampling::phaseFromToken(state[oversampling::offlinePhaseKey].toString())
                        .value_or(oversampling::defaultOfflinePhase);
    if (prepared_.load() && juce::MessageManager::existsAndIsCurrentThread()) {
        setLatencySamples(activeLatency());
        return;
    }
    latencyDirty_ = true;
    wakeTimer();
}

int PullteqM5eProcessor::activeLatency() const noexcept {
    if (!deviceReady_)
        return 0;
    const bool nonRealtime = isNonRealtime();
    return device_.latencyFor(analog::shared::OversamplingController::wantedSetting(
        nonRealtime, realtimeFactor(), offlineFactor(), activePhase(nonRealtime)));
}

void PullteqM5eProcessor::parameterChanged(const juce::String &id, float) {
    // May run on the audio thread: atomic stores only there (wakeTimer checks the thread).
    if (id == inTrimId)
        inTrimTouched_ = true;
    else if (id == outTrimId)
        outTrimTouched_ = true;
    wakeTimer();
}

void PullteqM5eProcessor::valueTreePropertyChanged(juce::ValueTree &tree,
                                                   const juce::Identifier &property) {
    if (tree != parameters_.state)
        return;
    if (property == juce::Identifier(trimLinkKey)) {
        refreshTrimLinkFlag();
        wakeTimer();
    } else if (property == juce::Identifier(oversampling::realtimeFactorKey) ||
               property == juce::Identifier(oversampling::offlineFactorKey) ||
               property == juce::Identifier(oversampling::phaseKey) ||
               property == juce::Identifier(oversampling::offlinePhaseKey)) {
        readOversamplingState();
    }
}

void PullteqM5eProcessor::wakeTimer() {
    if (juce::MessageManager::existsAndIsCurrentThread() && getTimerInterval() != activePollMs)
        startTimer(activePollMs);
}

void PullteqM5eProcessor::refreshTrimLinkFlag() {
    const bool linked =
        static_cast<bool>(parameters_.state.getProperty(trimLinkKey, defaultTrimLink));
    if (linked && !trimLinked_.exchange(true))
        inTrimTouched_ = true; // output follows input when link is switched on
    else if (!linked)
        trimLinked_ = false;
}

bool PullteqM5eProcessor::mirrorLinkedTrims() {
    const bool inTouched = inTrimTouched_.exchange(false);
    const bool outTouched = outTrimTouched_.exchange(false);
    if (!trimLinked_.load() || (!inTouched && !outTouched))
        return inTouched || outTouched;
    const float inDb = inTrimRaw_->load();
    const float outDb = outTrimRaw_->load();
    if (std::abs(inDb + outDb) <= trimMirrorToleranceDb)
        return true;
    const bool followInput = inTouched || !outTouched;
    auto *target = parameters_.getParameter(followInput ? outTrimId : inTrimId);
    if (target != nullptr)
        target->setValueNotifyingHost(target->convertTo0to1(followInput ? -inDb : -outDb));
    return true;
}

bool PullteqM5eProcessor::reportPendingLatency() {
    if (!prepared_.load() || !latencyDirty_.exchange(false))
        return false;
    setLatencySamples(activeLatency());
    return true;
}

void PullteqM5eProcessor::timerCallback() {
    const bool trimsWorked = mirrorLinkedTrims();
    const bool latencyWorked = reportPendingLatency();
    const int interval = getTimerInterval();
    if (trimsWorked || latencyWorked) {
        if (interval != activePollMs)
            startTimer(activePollMs);
    } else if (interval < idlePollMs) {
        startTimer(std::min(idlePollMs, interval + idlePollStepMs));
    }
}

void PullteqM5eProcessor::setNonRealtime(bool isNonRealtime) noexcept {
    const bool changed = isNonRealtime != this->isNonRealtime();
    AudioProcessor::setNonRealtime(isNonRealtime);
    if (!changed || !prepared_.load())
        return;
    if (juce::MessageManager::existsAndIsCurrentThread())
        setLatencySamples(activeLatency());
    else
        latencyDirty_ = true;
}

void PullteqM5eProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    maxBlockSize_ = std::max(samplesPerBlock, 1);
    prepared_ = false;
    pushParametersToDevice();
    try {
        device_.prepare(sampleRate, maxBlockSize_, maxDeviceChannels);
        deviceReady_ = true;
    } catch (const std::exception &) {
        // The amplifier could not be solved at this rate: the audio passes unchanged.
        deviceReady_ = false;
        tailSeconds_ = 0.0;
        setLatencySamples(0);
        return;
    }
    const bool nonRealtime = isNonRealtime();
    controller_.prepare(sampleRate, nonRealtime, realtimeFactor(), offlineFactor(),
                        activePhase(nonRealtime), device_);
    controller_.setSettingChangeKind(analog::shared::SwitchKind::FadeOutIn);
    // A render-mode flip without re-activation (CLAP render.set, VST3 processMode) would
    // otherwise hard-cut to an empty path (P3c R1).
    controller_.setModeFlipKind(analog::shared::SwitchKind::FadeOutIn);
    constexpr int dryFadeSamples = 64;
    int largestLatency = 0;
    for (const auto mode : analog::shared::allOversamplingPhases)
        largestLatency = std::max(
            largestLatency, device_.latencyFor({analog::shared::maxOversamplingFactor, mode}));
    dryPad_.prepare(largestLatency, maxBlockSize_, maxDeviceChannels, dryFadeSamples);
    dryPad_.setDelay(device_.getLatencySamples());
    dryPad_.reset();
    tailSeconds_ = device_.getTailSamples() / sampleRate;
    setLatencySamples(activeLatency());
    latencyDirty_ = false;
    prepared_ = true;
    dryBuffer_.setSize(maxDeviceChannels, maxBlockSize_);
    alignedDry_.setSize(maxDeviceChannels, maxBlockSize_);
    dryAligner_.prepare(sampleRate, maxBlockSize_, maxDeviceChannels);
    dryAlignerRunning_ = false;
    inTrim_.prepare(sampleRate, maxBlockSize_);
    outTrim_.prepare(sampleRate, maxBlockSize_);
    mix_.prepare(sampleRate, maxBlockSize_, maxDeviceChannels);
    pushExtrasToCore();
    inTrim_.reset();
    outTrim_.reset();
    mix_.reset();
    constexpr double bypassFadeSeconds = 0.01;
    wetGain_.reset(sampleRate, bypassFadeSeconds);
    wetGain_.setCurrentAndTargetValue(bypassRaw_->load() >= 0.5f ? 0.0f : 1.0f);
}

bool PullteqM5eProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const {
    const auto &output = layouts.getMainOutputChannelSet();
    return (output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo()) &&
           output == layouts.getMainInputChannelSet();
}

void PullteqM5eProcessor::pushParametersToDevice() noexcept {
    for (std::size_t i = 0; i < parameterCount; ++i)
        device_.setParameter(parameterInfo[i].id,
                             analog::pullteq_m5e::shell::deviceValue(i, rawValues_[i]->load()));
}

void PullteqM5eProcessor::pushExtrasToCore() noexcept {
    inTrim_.setGainDb(inTrimRaw_->load());
    outTrim_.setGainDb(trimLinked_.load() ? -inTrimRaw_->load() : outTrimRaw_->load());
    mix_.setMix(mixRaw_->load() * 0.01f);
}

void PullteqM5eProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &) {
    const juce::ScopedNoDenormals noDenormals;
    if (!deviceReady_)
        return;
    const int totalSamples = buffer.getNumSamples();
    // One read, so the factor and the phase always come from the same mode.
    const bool nonRealtime = isNonRealtime();
    controller_.beginBlock(nonRealtime, realtimeFactor(), offlineFactor(), activePhase(nonRealtime),
                           totalSamples, device_);
    // Same kind as both controller kinds set in prepareToPlay, so the paths switch in step.
    dryAligner_.setTarget(device_.targetSetting(), device_.latencyFor(device_.targetSetting()),
                          analog::shared::SwitchKind::FadeOutIn);
    pushParametersToDevice();
    pushExtrasToCore();
    wetGain_.setTargetValue(bypassRaw_->load() >= 0.5f ? 0.0f : 1.0f);
    dryPad_.setDelay(device_.getLatencySamples());
    const int channels = std::min(buffer.getNumChannels(), maxDeviceChannels);
    // The host may exceed the block size it announced; the core accepts at most
    // that size.
    for (int start = 0; start < totalSamples; start += maxBlockSize_)
        processChunk(buffer, start, std::min(maxBlockSize_, totalSamples - start), channels);
}

// The device keeps running while bypassed, so its state still follows the programme when bypass is
// released.
void PullteqM5eProcessor::processChunk(juce::AudioBuffer<float> &buffer, int start, int count,
                                       int channels) noexcept {
    float *io[maxDeviceChannels] = {};
    for (int channel = 0; channel < channels; ++channel) {
        io[channel] = buffer.getWritePointer(channel) + start;
        dryBuffer_.copyFrom(channel, 0, io[channel], count);
    }
    float *dry[maxDeviceChannels] = {};
    for (int channel = 0; channel < channels; ++channel)
        dry[channel] = dryBuffer_.getWritePointer(channel);
    const bool alignDry = !mix_.fullyWet();
    float *mixDry[maxDeviceChannels] = {};
    for (int channel = 0; channel < channels; ++channel) {
        mixDry[channel] = alignDry ? alignedDry_.getWritePointer(channel) : dry[channel];
        if (alignDry)
            alignedDry_.copyFrom(channel, 0, io[channel], count);
    }
    dryPad_.process(dry, channels, count);
    if (alignDry) {
        // Idle while fully wet; a clean restart is masked by the mix ramp from 1.
        if (!dryAlignerRunning_)
            dryAligner_.reset();
        dryAligner_.process(mixDry, channels, count);
    }
    dryAlignerRunning_ = alignDry;
    inTrim_.process(io, channels, count);
    device_.process(io, channels, count);
    outTrim_.process(io, channels, count);
    mix_.process(mixDry, io, channels, count);
    if (!wetGain_.isSmoothing()) {
        if (wetGain_.getTargetValue() < 0.5f)
            for (int channel = 0; channel < channels; ++channel)
                std::copy_n(dry[channel], count, io[channel]);
        return;
    }
    for (int sample = 0; sample < count; ++sample) {
        const float wet = wetGain_.getNextValue();
        for (int channel = 0; channel < channels; ++channel)
            io[channel][sample] = dry[channel][sample] * (1.0f - wet) + io[channel][sample] * wet;
    }
}

OversamplingDiagnosticsView PullteqM5eProcessor::oversamplingDiagnostics() const {
    const auto status = oversamplingStatus().read();
    OversamplingDiagnosticsView view;
    view.realtimeLatencySamples = prepared_.load() && deviceReady_.load()
                                      ? device_.exactLatencyFor({realtimeFactor(), realtimePhase()})
                                      : -1.0;
    view.offlinePassRunning = status.offlinePassRunning;
    view.lastOfflinePassSeconds = status.lastOfflinePassSeconds;
    view.lastOfflinePassFactor = static_cast<int>(status.lastOfflinePassFactor);
    view.hasOfflinePass = status.offlinePassCount > 0;
    return view;
}

juce::AudioProcessorEditor *PullteqM5eProcessor::createEditor() {
    // JUCE destroys the editor before the processor, so capturing `this` is safe.
    auto *editor = new PullteqM5eEditor(
        *this, parameters_, [this] { return oversamplingDiagnostics(); }, &presets_, &abCompare_,
        &editorResources_);
    editor->onSaveStartupDefaults = [this] { saveStartupDefaults(); };
    return editor;
}

int PullteqM5eProcessor::getNumPrograms() { return std::max(1, presets_.embeddedCount()); }

int PullteqM5eProcessor::getCurrentProgram() { return currentProgram_; }

void PullteqM5eProcessor::setCurrentProgram(int index) {
    if (!juce::MessageManager::existsAndIsCurrentThread())
        return;
    if (presets_.loadEmbedded(index))
        currentProgram_ = index;
}

const juce::String PullteqM5eProcessor::getProgramName(int index) {
    return presets_.embeddedName(index);
}

void PullteqM5eProcessor::getStateInformation(juce::MemoryBlock &destination) {
    if (juce::MessageManager::existsAndIsCurrentThread())
        abCompare_.comparisonActive();
    auto state = parameters_.copyState();
    for (const auto *key : globalStateKeys)
        state.removeProperty(key, nullptr);
    state.setProperty(stateVersionKey, stateVersion, nullptr);
    state.setProperty(pluginSlugKey, productSlug, nullptr);
    state.setProperty(pluginVersionKey, JucePlugin_VersionString, nullptr);
    if (const auto xml = state.createXml())
        copyXmlToBinary(*xml, destination);
}

void PullteqM5eProcessor::setStateInformation(const void *data, int sizeInBytes) {
    const auto xml = getXmlFromBinary(data, sizeInBytes);
    if (xml == nullptr || !xml->hasTagName(parameters_.state.getType()) ||
        xml->getStringAttribute(pluginSlugKey) != productSlug)
        return;
    if (xml->getIntAttribute(stateVersionKey, stateVersion) > stateVersion)
        return;
    auto restored = juce::ValueTree::fromXml(*xml);
    for (const auto *key : {stateVersionKey, pluginSlugKey, pluginVersionKey})
        restored.removeProperty(key, nullptr);
    // Overrides the global options older versions saved in the state. Set before replaceState so
    // the latency is read and reported once, not once per option.
    applyGlobalSettings(restored);
    // replaceState only sets parameters present in the saved state; reset first so none keep
    // Default's values.
    presets_.initialize();
    parameters_.replaceState(restored);
    if (!parameters_.state.hasProperty(trimLinkKey))
        parameters_.state.setProperty(trimLinkKey, defaultTrimLink, nullptr);
    refreshTrimLinkFlag();
    readOversamplingState();
    presets_.stateWasReplaced();
    abCompare_.stateWasReplaced();
}

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new PullteqM5eProcessor(); }
