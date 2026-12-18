#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace clone1176;

static double dbToLin(double d) { return std::pow(10.0, d / 20.0); }

juce::AudioProcessorValueTreeState::ParameterLayout Clone1176Processor::createLayout()
{
    using namespace juce;
    auto gainText = [](const double* tab) {
        return [tab](float v, int) { return String(taperDb(tab, v), 1) + " dB"; };
    };
    AudioProcessorValueTreeState::ParameterLayout l;
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{"input", 1}, "Input", NormalisableRange<float>(0.f, 1.f), 0.5f,
          AudioParameterFloatAttributes().withStringFromValueFunction(gainText(kInputTaperDb))));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{"output", 1}, "Output", NormalisableRange<float>(0.f, 1.f), 0.625f,
          AudioParameterFloatAttributes().withStringFromValueFunction(gainText(kOutputTaperDb))));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{"attack", 1}, "Attack", NormalisableRange<float>(1.f, 7.f), 4.f));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{"release", 1}, "Release", NormalisableRange<float>(1.f, 7.f), 4.f));
    l.add(std::make_unique<AudioParameterChoice>(ParameterID{"ratio", 1}, "Ratio", StringArray{"4:1", "8:1", "12:1", "20:1", "All"}, 0));
    return l;
}

Clone1176Processor::Clone1176Processor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "STATE", createLayout())
{
    pIn = apvts.getRawParameterValue("input");   pOut = apvts.getRawParameterValue("output");
    pAtk = apvts.getRawParameterValue("attack"); pRel = apvts.getRawParameterValue("release");
    pRatio = apvts.getRawParameterValue("ratio");
}

bool Clone1176Processor::isBusesLayoutSupported(const BusesLayout& l) const
{
    const auto& o = l.getMainOutputChannelSet();
    return (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo()) && o == l.getMainInputChannelSet();
}

void Clone1176Processor::prepareToPlay(double sr, int)
{
    core.prepare(sr);
    lastRatio = -1;
    inGain.reset(sr, 0.02);  inGain.setCurrentAndTargetValue(dbToLin(taperDb(kInputTaperDb, *pIn)));
    outGain.reset(sr, 0.02); outGain.setCurrentAndTargetValue(dbToLin(taperDb(kOutputTaperDb, *pOut)));
}

void Clone1176Processor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int ratio = (int) std::lround(pRatio->load());
    if (ratio != lastRatio) { core.setRatio(ratio); lastRatio = ratio; }
    core.setTimes(*pAtk, *pRel);
    inGain.setTargetValue(dbToLin(taperDb(kInputTaperDb, *pIn)));
    const float outPos = *pOut;
    outGain.setTargetValue(outPos <= 0.f ? 1e-6 : dbToLin(taperDb(kOutputTaperDb, outPos)));

    const int nch = std::min(2, buf.getNumChannels()), n = buf.getNumSamples();
    float* ch[2] = { buf.getWritePointer(0), nch > 1 ? buf.getWritePointer(1) : nullptr };
    double maxGr = 0.0;
    for (int i = 0; i < n; ++i)
    {
        double fr[2] = { ch[0][i], nch > 1 ? (double) ch[1][i] : 0.0 };
        maxGr = std::max(maxGr, core.processFrame(fr, nch, inGain.getNextValue(), outGain.getNextValue()));
        for (int c = 0; c < nch; ++c) ch[c][i] = (float) fr[c];
    }
    grMeterDb.store((float) maxGr);
}

juce::AudioProcessorEditor* Clone1176Processor::createEditor() { return new Clone1176Editor(*this); }

void Clone1176Processor::getStateInformation(juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary(*xml, dest);
}
void Clone1176Processor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType())) apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Clone1176Processor(); }
