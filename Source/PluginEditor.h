#pragma once
#include "PluginProcessor.h"

class Clone1176Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Clone1176Editor(Clone1176Processor&);
    ~Clone1176Editor() override { stopTimer(); }
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override { repaint(meterArea); }
    Clone1176Processor& proc;
    juce::Slider input, output, attack, release;
    juce::Label lIn, lOut, lAtk, lRel;
    juce::ComboBox ratio;
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SA> aIn, aOut, aAtk, aRel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> aRatio;
    juce::Rectangle<int> meterArea;
    float shownGr = 0.f;
};
