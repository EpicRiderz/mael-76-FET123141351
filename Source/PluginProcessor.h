#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Clone1176Core.h"

class Clone1176Processor : public juce::AudioProcessor
{
public:
    Clone1176Processor();
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Clone1176"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> grMeterDb { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    clone1176::Core core;
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Multiplicative> inGain, outGain;
    std::atomic<float>* pIn; std::atomic<float>* pOut; std::atomic<float>* pAtk;
    std::atomic<float>* pRel; std::atomic<float>* pRatio;
    int lastRatio = -1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Clone1176Processor)
};
