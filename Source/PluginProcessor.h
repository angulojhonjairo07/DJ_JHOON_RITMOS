#pragma once
#include <JuceHeader.h>
#include "core/Music.h"

inline juce::String tx(const char* s) { return juce::String::fromUTF8(s); }

class RitmosProcessor : public juce::AudioProcessor
{
public:
    RitmosProcessor();
    void prepareToPlay(double, int) override {}
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "DJ JHOON RITMOS"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState params;
    std::atomic<double> hostBpm { 0.0 }; // 0 = sin tempo del host
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
};
