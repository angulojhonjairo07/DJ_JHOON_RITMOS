#pragma once
#include <JuceHeader.h>
#include "core/Music.h"
#include "core/Notes.h"
#include "core/Arrange.h"

inline juce::String tx(const char* s) { return juce::String::fromUTF8(s); }

class RitmosProcessor : public juce::AudioProcessor
{
public:
    RitmosProcessor();
    void prepareToPlay(double sr, int) override { rate = sr; }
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
    juce::MidiKeyboardState keyboard;
    std::atomic<float> level { 0.0f }; // pico de salida
    std::atomic<double> hostBpm { 0.0 }; // 0 = sin tempo del host
    // La UI es la única que modifica notes, siempre con lock.
    ritmos::Notes notes;
    ritmos::History history;
    juce::SpinLock lock;
    std::atomic<bool> playing { false }, preview { true };
    std::atomic<double> playhead { 0.0 };
    // 8 pistas x {sonido, octava, velocity, bloqueo, mute, solo} + 12 ajustes.
    std::array<std::atomic<int>, 66> cfg;
    juce::String progressionText; // solo hilo de mensajes
    struct Sample { juce::AudioBuffer<float> data; double rate = 44100.0; juce::String path; };
    // ranuras: 0-7 pistas, 9-19 percusión
    std::array<std::unique_ptr<Sample>, 20> samples;
    std::array<std::atomic<int>, 20> roots;
    bool loadSample(int slot, const juce::File&);
    void clearSample(int slot);
    void defaults();
    void applySounds(int genre); // instrumentos de prueba propios de cada género
    void generate(int track, bool saveUndo = true);
    // Historial de la sesión (hilo de mensajes).
    std::vector<std::pair<juce::String, juce::MemoryBlock>> ideas;
    int ideaCount = 0;
    void remember();
    bool load(const juce::MemoryBlock&); // se puede deshacer en el piano roll
    void applyPreset(int genre);
    int rhythmVariant = juce::Random::getSystemRandom().nextInt(100);
    static constexpr double total = 16.0; // 4 compases de 4/4
private:
    struct Active { int ch = 0, pitch = 0; double left = 0; };
    struct Voice { int ch = 0, pitch = -1; float phase = 0, amp = 0; bool held = false; int tone = -1; float env = 0; int slot = 0; double pos = 0; float phase2 = 0, bright = 1, low = 0; };
    std::array<Active, 64> active {};
    std::array<Voice, 32> voices {};
    juce::Random noise;
    void startVoice(int track, int ch, int pitch, int vel);
    double rate = 44100.0, internalPos = 0.0, expected = -1.0;
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
};
