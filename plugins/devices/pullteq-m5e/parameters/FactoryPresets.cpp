#include "FactoryPresets.h"

#include "PullteqM5ePresetData.h"

#include <algorithm>

namespace analog::pullteq_m5e::shell {

namespace {

// The host program order. Never reorder or remove entries: hosts store program numbers.
// Append new presets at the end. Files in presets/ missing from this list are still embedded and
// follow the listed ones in alphabetical order.
const char *const programOrder[] = {
    "Default.aspreset",
    "Vocals/Vocal Focus.aspreset",
    "Vocals/Vocal Mid Weight.aspreset",
    "Vocals/Vocal Up.aspreset",
    "Vocals/Vocal Older Mic.aspreset",
    "Guitar/Big Guitar Mids.aspreset",
    "Guitar/Electric Thicken.aspreset",
    "Guitar/Electric Focus.aspreset",
    "Guitar/Solo Guitar Cut.aspreset",
    "Guitar/Solo Guitar Push.aspreset",
    "Guitar/Fusion Lead Mids.aspreset",
    "Guitar/Clean Guitar Spike.aspreset",
    "Guitar/Plucky Guitar Full.aspreset",
    "Guitar/Plucky Guitar Lean.aspreset",
    "Guitar/Lap Steel Presence.aspreset",
    "Guitar/Acoustic Focus.aspreset",
    "Guitar/Acoustic Boom Tamer.aspreset",
    "Guitar/Acoustic Body Tamer.aspreset",
    "Guitar/Acoustic Less Bulk.aspreset",
    "Guitar/Big Acoustic Clear.aspreset",
    "Bass/Bass Focus.aspreset",
    "Bass/Bass Mid Growl.aspreset",
    "Bass/Bass Up.aspreset",
    "Bass/Soul Bass Round.aspreset",
    "Bass/Soul Bass Thick.aspreset",
    "Bass/Bass Bottom Up.aspreset",
    "Bass/Sub Bass Speaks.aspreset",
    "Drums/Kick Unboxed.aspreset",
    "Drums/Clicky Kick.aspreset",
    "Drums/Round Kick Crisp Snare.aspreset",
    "Drums/Snare Top Snap.aspreset",
    "Drums/Snare Full Snap.aspreset",
    "Drums/Snare Crisp Not Boxy.aspreset",
    "Drums/Snare Girth.aspreset",
    "Drums/Snare In Your Face.aspreset",
    "Drums/Hat Clear.aspreset",
    "Drums/Overheads Clear.aspreset",
    "Drums/Drum Bus Bigger.aspreset",
    "Keys/Piano Clarity.aspreset",
    "Keys/Grand Piano Open.aspreset",
    "Keys/Warm Keys.aspreset",
    "Keys/Reed Piano Range.aspreset",
    "Keys/Reed Piano Bark.aspreset",
    "Keys/Organ Body.aspreset",
    "Tone/Boombox Mids.aspreset",
    "Tone/Hollow Mid Scoop.aspreset",
    "Tone/Fixed Wah.aspreset",
};

juce::MemoryBlock resourceNamed(const juce::String &fileName) {
    for (int i = 0; i < PullteqM5ePresetData::namedResourceListSize; ++i)
        if (fileName == PullteqM5ePresetData::originalFilenames[i]) {
            int size = 0;
            const char *data = PullteqM5ePresetData::getNamedResource(
                PullteqM5ePresetData::namedResourceList[i], size);
            return juce::MemoryBlock(data, static_cast<size_t>(size));
        }
    return {};
}

std::vector<std::pair<juce::String, juce::MemoryBlock>> buildFactoryPresetFiles() {
    std::vector<std::pair<juce::String, juce::MemoryBlock>> files;
    juce::StringArray listed;
    for (const char *path : programOrder) {
        const juce::String relativePath(path);
        auto bytes = resourceNamed(relativePath.fromLastOccurrenceOf("/", false, false));
        if (bytes.getSize() == 0)
            continue;
        listed.add(relativePath.fromLastOccurrenceOf("/", false, false));
        files.emplace_back(relativePath, std::move(bytes));
    }
    juce::StringArray unlisted;
    for (int i = 0; i < PullteqM5ePresetData::namedResourceListSize; ++i)
        if (!listed.contains(PullteqM5ePresetData::originalFilenames[i]))
            unlisted.add(PullteqM5ePresetData::originalFilenames[i]);
    unlisted.sort(true);
    for (const auto &name : unlisted)
        files.emplace_back(name, resourceNamed(name));
    return files;
}

} // namespace

const std::vector<std::pair<juce::String, juce::MemoryBlock>> &factoryPresetFiles() {
    static const auto files = buildFactoryPresetFiles();
    return files;
}

} // namespace analog::pullteq_m5e::shell
