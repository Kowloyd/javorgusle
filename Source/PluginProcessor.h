#pragma once
#include <atomic>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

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
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Default"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    juce::AudioProcessorValueTreeState state;
    juce::MidiKeyboardState keyboard;
private:
    void handleAsyncUpdate() override;
    float value(const char* id) const { return state.getRawParameterValue(id)->load(); }
    javor::Engine engine;
    int lastArticulation = -1;
    std::atomic<int> pendingArticulation { -1 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(JavorProcessor)
};
