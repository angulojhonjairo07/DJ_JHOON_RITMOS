#pragma once
#include "PianoRoll.h"
#include "NeonLook.h"
#include "GeneratorPanel.h"
#include "DrumGrid.h"
#include "MidiPanel.h"
#include "PresetPanel.h"
#include "SamplePanel.h"

// Lienzo de diseño fijo (1200x750); el editor lo escala.
class MainView : public juce::Component, private juce::Timer
{
public:
    explicit MainView(RitmosProcessor&);
    void paint(juce::Graphics&) override;
    void paintOverChildren(juce::Graphics&) override;
private:
    void timerCallback() override;
    void showGenre(int);
    RitmosProcessor& proc;
    juce::OwnedArray<juce::TextButton> genreButtons;
    juce::ComboBox key, scale;
    juce::Slider bpm { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
    juce::ToggleButton sync { "TEMPO SYNC" };
    juce::Label hostInfo;
    PianoRoll roll;
    GeneratorPanel generators;
    DrumGrid drums;
    MidiPanel midiPanel;
    juce::TextButton openMidi { "EXPORTAR / IMPORTAR MIDI" };
    PresetPanel presets;
    juce::TextButton openPresets { "PRESETS Y PROYECTOS" };
    SamplePanel sounds;
    juce::MidiKeyboardComponent piano;
    juce::TextEditor progression;
    void show(juce::Component&);
    juce::Slider volume { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> volumeA;
    juce::TextButton openDrums { "SECUENCIADOR DE RITMOS" };
    juce::TextButton openRoll { "GENERADORES / PIANO ROLL" };
    using APVTS = juce::AudioProcessorValueTreeState;
    std::unique_ptr<APVTS::ComboBoxAttachment> keyA, scaleA;
    std::unique_ptr<APVTS::SliderAttachment> bpmA;
    std::unique_ptr<APVTS::ButtonAttachment> syncA;
    std::unique_ptr<juce::ParameterAttachment> genreA;
};

class RitmosEditor : public juce::AudioProcessorEditor
{
public:
    explicit RitmosEditor(RitmosProcessor&);
    ~RitmosEditor() override { setLookAndFeel(nullptr); }
    void resized() override;
private:
    NeonLook look;
    MainView view;
};
