#pragma once
#include "PluginProcessor.h"

class JavorEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit JavorEditor(JavorProcessor&);
    ~JavorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override {
        if (presetBox.getSelectedItemIndex() != proc.presetIndex()) presetBox.setSelectedItemIndex(proc.presetIndex(), juce::dontSendNotification);
        undo.setEnabled(proc.canUndoRandom());
    }
    using APVTS = juce::AudioProcessorValueTreeState;
    struct Knob { juce::Slider slider; juce::Label label; std::unique_ptr<APVTS::SliderAttachment> link; };
    // A row of buttons driving one choice parameter
    struct Choice { juce::OwnedArray<juce::TextButton> buttons; std::unique_ptr<juce::ParameterAttachment> link; };
    void setup(Choice&, const char* id);

    JavorProcessor& proc;
    juce::LookAndFeel_V4 look;
    juce::ComboBox presetBox;
    juce::TextButton random { "Random" }, undo { "Undo" };
    juce::ToggleButton keep { "Keep instr." };
    juce::TooltipWindow tips { this };
    Choice instruments, articulations;
    std::array<Knob, 18> knobs;
    juce::ToggleButton legato { "Legato" }, mpe { "MPE" }, divisi { "Divisi" };
    std::unique_ptr<APVTS::ButtonAttachment> legatoLink, mpeLink, divisiLink;
    juce::MidiKeyboardComponent keys;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(JavorEditor)
};
