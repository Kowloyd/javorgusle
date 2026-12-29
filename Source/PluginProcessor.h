#pragma once
#include <atomic>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Presets.h"

class JavorProcessor final : public juce::AudioProcessor, private juce::AsyncUpdater {
public:
    JavorProcessor();
    ~JavorProcessor() override { cancelPendingUpdate(); }
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Javor"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool supportsMPE() const override { return true; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return usesPrograms() ? int(javor::presets().size()) : 1; }
    int getCurrentProgram() override { return usesPrograms() ? currentPreset.load() : 0; }
    void setCurrentProgram(int i) override { if (usesPrograms() && i != currentPreset) loadPreset(i); } // hosts re-send the current one; keep edits
    const juce::String getProgramName(int i) override { return presetName(i); }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    void loadPreset(int);
    void randomise(bool keepInstrument); // everything except MPE and bend range
    bool undoRandom();
    bool canUndoRandom() const { return ! beforeRandom.empty(); }
    int presetIndex() const { return currentPreset; }
    static int presetCount() { return int(javor::presets().size()); }
    static juce::String presetName(int i) { return juce::isPositiveAndBelow(i, int(javor::presets().size())) ? juce::String::fromUTF8(javor::presets()[size_t(i)].name) : juce::String(); }
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    juce::AudioProcessorValueTreeState state;
    juce::MidiKeyboardState keyboard;
private:
    // AU shows these as factory presets in Logic. In VST3 a program is an automatable parameter that would
    // overwrite the user's edits behind their back, so there the menu in the plugin window is used instead.
    bool usesPrograms() const { return wrapperType == wrapperType_AudioUnit; }
    void setParam(const juce::String& id, float value);
    std::vector<float> beforeRandom; // message thread only
    void handleAsyncUpdate() override;
    float value(const char* id) const { return state.getRawParameterValue(id)->load(); }
    javor::Engine engine;
    std::atomic<int> currentPreset { 0 };
    int lastArticulation = -1;
    std::atomic<int> pendingArticulation { -1 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(JavorProcessor)
};
