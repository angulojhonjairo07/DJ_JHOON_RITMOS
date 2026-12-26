#pragma once
#include "PluginProcessor.h"

// One shots propios: un sonido por pista y por instrumento de percusión.
class SamplePanel : public juce::Component, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    std::function<void()> onBack;
    explicit SamplePanel(RitmosProcessor& p) : proc(p)
    {
        const char* names[] {"Melodía 1","Ritmo","Pad","Arpegio","Bajo","Acordes"};
        const int ids[] {0,1,2,5,6,7};
        for (int i = 0; i < 17; ++i)
        {
            const int slot = i < 6 ? ids[i] : 9 + i - 6;
            const auto title = tx(i < 6 ? names[i] : ritmos::drumNames[i - 6]);
            const int x = i < 6 ? 8 : 584, y = 44 + (i < 6 ? i : i - 6) * 33;
            auto* r = rows.add(new Row());
            r->slot = slot; r->title = title;
            r->load.setButtonText(title);
            r->load.setBounds(x, y, 110, 28); r->file.setBounds(x + 114, y, 290, 28);
            r->root.setBounds(x + 406, y, 90, 28); r->clear.setBounds(x + 500, y, 60, 28);
            for (int n = 24; n <= 96; ++n) r->root.addItem(juce::MidiMessage::getMidiNoteName(n, true, true, 4), n);
            r->root.onChange = [this, r] { proc.roots[(size_t) r->slot] = r->root.getSelectedId(); };
            r->load.onClick = [this, r] { choose(r->slot); };
            r->clear.onClick = [this, r] { proc.clearSample(r->slot); timerCallback(); };
            r->root.setVisible(i < 6);
            addAndMakeVisible(r->load); addAndMakeVisible(r->file); addAndMakeVisible(r->clear);
            if (i < 6) addAndMakeVisible(r->root);
        }
        back.setBounds(8, 6, 120, 28); back.onClick = [this] { if (onBack) onBack(); };
        help.setBounds(140, 6, 1000, 28);
        help.setText(tx("Pulsa el nombre o suelta un WAV/AIFF/FLAC en su fila. Raíz = nota original del one shot."), juce::dontSendNotification);
        addAndMakeVisible(back); addAndMakeVisible(help);
        startTimerHz(3);
    }
    void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff151519)); }
    bool isInterestedInFileDrag(const juce::StringArray&) override { return true; }
    void filesDropped(const juce::StringArray& files, int x, int y) override
    {
        for (auto* r : rows)
            if (r->load.getBounds().getUnion(r->clear.getBounds()).contains(x, y)) use(r->slot, juce::File(files[0]));
    }

private:
    struct Row { int slot = 0; juce::String title; juce::TextButton load, clear { "Quitar" }; juce::Label file; juce::ComboBox root; };
    void use(int slot, const juce::File& f)
    {
        const bool ok = proc.loadSample(slot, f);
        help.setText(ok ? "Cargado: " + f.getFileName() : juce::String("No se pudo leer ese audio"), juce::dontSendNotification);
        timerCallback();
    }
    void choose(int slot)
    {
        chooser = std::make_unique<juce::FileChooser>("Cargar one shot", juce::File(), "*.wav;*.aif;*.aiff;*.flac");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this, slot](const juce::FileChooser& fc) { if (fc.getResult() != juce::File()) use(slot, fc.getResult()); });
    }
    void timerCallback() override
    {
        for (auto* r : rows)
        {
            const auto& s = proc.samples[(size_t) r->slot];
            r->file.setText(s ? juce::File(s->path).getFileName() : tx("Sonido interno"), juce::dontSendNotification);
            r->root.setSelectedId(proc.roots[(size_t) r->slot], juce::dontSendNotification);
        }
    }
    RitmosProcessor& proc;
    juce::OwnedArray<Row> rows;
    juce::TextButton back { "VOLVER" };
    juce::Label help;
    std::unique_ptr<juce::FileChooser> chooser;
};
