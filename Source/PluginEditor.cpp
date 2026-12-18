#include "PluginEditor.h"

Clone1176Editor::Clone1176Editor(Clone1176Processor& p) : AudioProcessorEditor(&p), proc(p)
{
    auto setup = [this](juce::Slider& s, juce::Label& l, const char* name) {
        s.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 18);
        addAndMakeVisible(s);
        l.setText(name, juce::dontSendNotification);
        l.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(l);
    };
    setup(input, lIn, "INPUT"); setup(output, lOut, "OUTPUT"); setup(attack, lAtk, "ATTACK"); setup(release, lRel, "RELEASE");
    ratio.addItemList({"4:1", "8:1", "12:1", "20:1", "All"}, 1);
    addAndMakeVisible(ratio);
    aIn = std::make_unique<SA>(proc.apvts, "input", input);   aOut = std::make_unique<SA>(proc.apvts, "output", output);
    aAtk = std::make_unique<SA>(proc.apvts, "attack", attack); aRel = std::make_unique<SA>(proc.apvts, "release", release);
    aRatio = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts, "ratio", ratio);
    setSize(560, 300);
    startTimerHz(30);
}

void Clone1176Editor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff1c1d20));
    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(20.f, juce::Font::bold));
    g.drawText("CLONE 1176", 16, 8, 300, 28, juce::Justification::left);
    // gain reduction meter (0..24 dB), with fast attack / slow fall ballistics
    const float gr = proc.grMeterDb.load();
    shownGr = gr > shownGr ? gr : shownGr * 0.9f + gr * 0.1f;
    auto m = meterArea.toFloat();
    g.setColour(juce::Colour(0xff0d0d0f)); g.fillRoundedRectangle(m, 3.f);
    const float frac = juce::jlimit(0.f, 1.f, shownGr / 24.f);
    g.setColour(juce::Colour(0xffe8b04a));
    g.fillRoundedRectangle(m.withWidth(m.getWidth() * frac), 3.f);
    g.setColour(juce::Colours::white); g.setFont(12.f);
    g.drawText("GR " + juce::String(shownGr, 1) + " dB", meterArea, juce::Justification::centred);
}

void Clone1176Editor::resized()
{
    auto r = getLocalBounds().reduced(16);
    r.removeFromTop(32);
    auto top = r.removeFromTop(24);
    ratio.setBounds(top.removeFromRight(100));
    meterArea = top.withTrimmedRight(12);
    r.removeFromTop(10);
    const int w = r.getWidth() / 4;
    juce::Slider* s[] = { &input, &output, &attack, &release };
    juce::Label* l[] = { &lIn, &lOut, &lAtk, &lRel };
    for (int i = 0; i < 4; ++i)
    {
        auto c = r.removeFromLeft(w);
        l[i]->setBounds(c.removeFromTop(20));
        s[i]->setBounds(c);
    }
}
