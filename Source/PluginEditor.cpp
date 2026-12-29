#include "PluginEditor.h"

namespace {
const juce::Colour kBack { 0xff14211f }, kPanel { 0xff1d302c }, kLine { 0xff35524b }, kText { 0xffe6efe9 }, kDim { 0xff9db5ac }, kAccent { 0xff7fd1a8 };
struct Item { const char* id; const char* name; };
const Item kItems[16] = {
    { "dynamics", "Dyn range" }, { "swell", "Swell" }, { "pressure", "Pressure" }, { "position", "Position" }, { "attack", "Attack" }, { "release", "Release" }, { "glide", "Glide" }, { "noise", "Bow noise" },
    { "vibRate", "Vib rate" }, { "vibDepth", "Vib depth" }, { "vibDelay", "Vib delay" }, { "human", "Humanise" }, { "bright", "Brightness" }, { "body", "Body" }, { "reverb", "Reverb" }, { "gain", "Output" } };
}

void JavorEditor::setup(Choice& c, const char* id) {
    auto* param = dynamic_cast<juce::AudioParameterChoice*>(proc.state.getParameter(id));
    jassert(param != nullptr);
    c.link = std::make_unique<juce::ParameterAttachment>(*param, [&c](float v) {
        for (int i = 0; i < c.buttons.size(); ++i) c.buttons[i]->setToggleState(i == juce::roundToInt(v), juce::dontSendNotification); });
    for (int i = 0; i < param->choices.size(); ++i) {
        auto* b = c.buttons.add(new juce::TextButton(param->choices[i]));
        b->onClick = [&c, i] { c.link->setValueAsCompleteGesture(float(i)); };
        addAndMakeVisible(b);
    }
    c.link->sendInitialUpdate();
}

JavorEditor::JavorEditor(JavorProcessor& p)
    : AudioProcessorEditor(p), proc(p), keys(p.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard) {
    look.setColour(juce::TextButton::buttonColourId, kPanel);
    look.setColour(juce::TextButton::buttonOnColourId, kAccent);
    look.setColour(juce::TextButton::textColourOffId, kText);
    look.setColour(juce::TextButton::textColourOnId, kBack);
    look.setColour(juce::ComboBox::outlineColourId, kLine);
    look.setColour(juce::Slider::rotarySliderFillColourId, kAccent);
    look.setColour(juce::Slider::rotarySliderOutlineColourId, kLine);
    look.setColour(juce::Slider::thumbColourId, kText);
    look.setColour(juce::Slider::textBoxTextColourId, kDim);
    look.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    look.setColour(juce::Label::textColourId, kText);
    look.setColour(juce::ToggleButton::textColourId, kText);
    look.setColour(juce::ToggleButton::tickColourId, kAccent);
    setLookAndFeel(&look);

    setup(instruments, "instrument");
    setup(articulations, "articulation");
    for (size_t i = 0; i < knobs.size(); ++i) {
        auto& k = knobs[i];
        k.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 18);
        k.label.setText(kItems[i].name, juce::dontSendNotification);
        k.label.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(k.slider); addAndMakeVisible(k.label);
        k.link = std::make_unique<APVTS::SliderAttachment>(proc.state, kItems[i].id, k.slider);
        k.slider.setNumDecimalPlacesToDisplay(2);
    }
    addAndMakeVisible(legato); addAndMakeVisible(mpe); addAndMakeVisible(divisi);
    divisi.setTooltip("Chords are shared between violin, viola, cello and bass");
    divisi.onStateChange = [this] { const bool on = divisi.getToggleState(); for (auto* b : instruments.buttons) b->setEnabled(!on); legato.setEnabled(!on); };
    legatoLink = std::make_unique<APVTS::ButtonAttachment>(proc.state, "legato", legato);
    mpeLink = std::make_unique<APVTS::ButtonAttachment>(proc.state, "mpe", mpe);
    divisiLink = std::make_unique<APVTS::ButtonAttachment>(proc.state, "divisi", divisi);
    bend.setSliderStyle(juce::Slider::IncDecButtons);
    bend.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 36, 24);
    bendLabel.setText("Bend range", juce::dontSendNotification);
    bendLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(bend); addAndMakeVisible(bendLabel);
    bendLink = std::make_unique<APVTS::SliderAttachment>(proc.state, "bend", bend);
    keys.setAvailableRange(12, 103); keys.setLowestVisibleKey(36);
    addAndMakeVisible(keys);
    setSize(900, 560);
}

JavorEditor::~JavorEditor() { setLookAndFeel(nullptr); }

void JavorEditor::paint(juce::Graphics& g) {
    g.fillAll(kBack);
    g.setColour(kText); g.setFont(juce::FontOptions(28.0f, juce::Font::bold));
    g.drawText("Javor", 20, 12, 200, 36, juce::Justification::centredLeft);
}

void JavorEditor::resized() {
    auto r = getLocalBounds().reduced(20, 12);
    auto top = r.removeFromTop(36);
    top.removeFromLeft(300);
    divisi.setBounds(top.removeFromLeft(100)); legato.setBounds(top.removeFromLeft(100)); mpe.setBounds(top.removeFromLeft(90));
    bendLabel.setBounds(top.removeFromLeft(110)); bend.setBounds(top.removeFromLeft(110).reduced(0, 5));
    auto row = [](juce::Rectangle<int> a, juce::OwnedArray<juce::TextButton>& b, int from, int n) {
        const int w = a.getWidth()/n; for (int i = 0; i < n; ++i) b[from+i]->setBounds(a.removeFromLeft(w).reduced(3)); };
    r.removeFromTop(8); row(r.removeFromTop(48), instruments.buttons, 0, 4);
    r.removeFromTop(6); row(r.removeFromTop(34), articulations.buttons, 0, 6);
    row(r.removeFromTop(34), articulations.buttons, 6, 6);
    keys.setBounds(r.removeFromBottom(84)); r.removeFromBottom(10); r.removeFromTop(10);
    const int h = r.getHeight()/2, w = r.getWidth()/8;
    for (size_t i = 0; i < knobs.size(); ++i) {
        auto c = juce::Rectangle<int>(r.getX()+int(i%8)*w, r.getY()+int(i/8)*h, w, h).reduced(4);
        knobs[i].label.setBounds(c.removeFromTop(20)); knobs[i].slider.setBounds(c);
    }
}
