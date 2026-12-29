#pragma once
#include "PluginProcessor.h"

class JavorEditor final : public juce::AudioProcessorEditor {
public:
    explicit JavorEditor(JavorProcessor&);
    ~JavorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    using APVTS = juce::AudioProcessorValueTreeState;
    struct Knob { juce::Slider slider; juce::Label label; std::unique_ptr<APVTS::SliderAttachment> link; };
    // A row of buttons driving one choice parameter
    struct Choice { juce::OwnedArray<juce::TextButton> buttons; std::unique_ptr<juce::ParameterAttachment> link; };
    void setup(Choice&, const char* id);

    JavorProcessor& proc;
    juce::LookAndFeel_V4 look;
    Choice instruments, articulations;
    std::array<Knob, 18> knobs;
    juce::ToggleButton legato { "Legato" }, mpe { "MPE" }, divisi { "Divisi" };
    std::unique_ptr<APVTS::ButtonAttachment> legatoLink, mpeLink, divisiLink;
    juce::MidiKeyboardComponent keys;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(JavorEditor)
};
