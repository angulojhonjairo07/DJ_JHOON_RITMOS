#include "PluginProcessor.h"
#include "PluginEditor.h"

RitmosProcessor::RitmosProcessor()
    : AudioProcessor(BusesProperties().withOutput("Salida", juce::AudioChannelSet::stereo(), true)),
      params(*this, nullptr, "RITMOS", layout()) {}

juce::AudioProcessorValueTreeState::ParameterLayout RitmosProcessor::layout()
{
    juce::StringArray g, s;
    for (auto& x : ritmos::genres) g.add(tx(x.name));
    for (auto& x : ritmos::scales) s.add(tx(x.name));
    const juce::StringArray keys {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};

    juce::AudioProcessorValueTreeState::ParameterLayout l;
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"genre",1}, tx("Género"), g, 0),
          std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"key",1}, "Tonalidad", keys, 0),
          std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"scale",1}, "Escala", s, 1),
          std::make_unique<juce::AudioParameterInt>(juce::ParameterID{"bpm",1}, "BPM", 60, 200, 140),
          std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"sync",1}, "Sync", true));
    return l;
}

void RitmosProcessor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer&)
{
    audio.clear();
    double bpm = 0.0;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
            bpm = pos->getBpm().orFallback(0.0);
    hostBpm = bpm;
}

void RitmosProcessor::getStateInformation(juce::MemoryBlock& data)
{
    if (auto xml = params.copyState().createXml())
        copyXmlToBinary(*xml, data);
}

void RitmosProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(params.state.getType()))
            params.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* RitmosProcessor::createEditor() { return new RitmosEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RitmosProcessor(); }
