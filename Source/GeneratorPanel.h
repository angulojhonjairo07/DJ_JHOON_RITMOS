#pragma once
#include "PluginProcessor.h"

class GeneratorPanel : public juce::Component, private juce::Timer
{
public:
    explicit GeneratorPanel(RitmosProcessor& p) : proc(p)
    {
        const std::vector<const char*> roles {"Lead","Pad","Bell","Pluck","Piano","Guitarra","Marimba","Strings","Brass"};
        for (int t = 0; t < 8; ++t)
        {
            const int y = 46 + t * 40, b = t * 6;
            if (t < 5) combo(b, roles, 200, y, 120);
            combo(b + 1, {"Oct -2","Oct -1","Oct 0","Oct +1","Oct +2"}, 326, y, 82);
            combo(b + 2, {"Vel 60%","Vel 80%","Vel 100%","Vel 115%"}, 414, y, 100);
            toggle(b + 3, "Bloq", 520, y); toggle(b + 4, "Mute", 588, y); toggle(b + 5, "Solo", 656, y);
            button("Generar", 108, y, 86, [this, t] { run({ t }); });
        }
        combo(48, {"Tríada","Sus4","Séptima","Novena"}, 870, 46, 270, "Armonía");
        combo(49, {"Baja","Media","Alta"}, 870, 80, 270, "Variación / síncopa");
        combo(50, {"Fundamental","1ª inversión","2ª inversión"}, 870, 114, 270, "Inversión");
        combo(51, {"1","2","3","4"}, 870, 148, 270, "Nº de acordes");
        combo(52, {"Libre","Dentro de la escala"}, 870, 182, 270, "Restricción");
        combo(53, {"Ascendente","Descendente","Asc. y desc.","Aleatorio"}, 870, 216, 270, "Arpegio: modo");
        combo(54, {"1/4","1/8","1/16","1/32"}, 870, 250, 270, "Arpegio: figura");
        combo(55, {"1","2","3"}, 870, 284, 270, "Arpegio: octavas");
        combo(56, {"0","1","2","3"}, 870, 318, 270, "Swing extra");
        combo(57, {"25%","50%","75%","100%"}, 870, 352, 70, "Duración / prob. / pasos");
        combo(58, {"25%","50%","75%","100%"}, 946, 352, 70);
        combo(59, {"4","8","12","16"}, 1022, 352, 70);
        progression.setTextToShowWhenEmpty(tx("Progresión propia, ej: 1 6 3 7"), juce::Colours::grey);
        progression.setBounds(870, 386, 270, 24);
        progression.onTextChange = [this] { proc.progressionText = progression.getText(); };
        addAndMakeVisible(progression);
        button("GENERAR IDEAS", 8, 6, 250, [this] { run({ 0,1,2,3,4,5,6,7,8 }); });
        button("Play/Stop", 266, 6, 110, [this] { proc.playing = ! proc.playing.load(); });
        timerCallback();
        startTimerHz(4);
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colour(0xff151519));
        g.setColour(juce::Colour(0xffd4d7dc));
        const char* names[] {"Melodía 1","Melodía 2","Melodía 3","Melodía 4","Melodía 5","Arpegio","Bajo","Acordes"};
        for (int t = 0; t < 8; ++t) g.drawText(tx(names[t]), 10, 46 + t * 40, 95, 28, juce::Justification::centredLeft);
        for (auto& l : labels) g.drawText(tx(l.second), 730, l.first, 135, 26, juce::Justification::centredLeft);
        g.drawText(tx("Percusión: usa el secuenciador de ritmos"), 10, 375, 300, 24, juce::Justification::centredLeft);
    }

private:
    void combo(int id, const std::vector<const char*>& items, int x, int y, int w, const char* label = nullptr)
    {
        auto* c = combos.add(new juce::ComboBox());
        for (size_t i = 0; i < items.size(); ++i) c->addItem(tx(items[i]), (int) i + 1);
        c->setComponentID(juce::String(id));
        c->onChange = [this, c, id] { proc.cfg[(size_t) id] = c->getSelectedId() - 1; };
        c->setBounds(x, y, w, 28);
        addAndMakeVisible(c);
        if (label != nullptr) labels.push_back({ y, label });
    }
    void toggle(int id, const char* name, int x, int y)
    {
        auto* b = toggles.add(new juce::ToggleButton(name));
        b->setComponentID(juce::String(id));
        b->onClick = [this, b, id] { proc.cfg[(size_t) id] = b->getToggleState() ? 1 : 0; };
        b->setBounds(x, y, 66, 28);
        addAndMakeVisible(b);
    }
    void button(const char* name, int x, int y, int w, std::function<void()> f)
    {
        auto* b = buttons.add(new juce::TextButton(name));
        b->onClick = std::move(f);
        b->setBounds(x, y, w, 28);
        addAndMakeVisible(b);
    }
    // Mantiene los controles al día cuando el DAW carga un proyecto.
    void timerCallback() override
    {
        for (auto* c : combos)
            c->setSelectedId(proc.cfg[(size_t) c->getComponentID().getIntValue()].load() + 1, juce::dontSendNotification);
        for (auto* b : toggles)
            b->setToggleState(proc.cfg[(size_t) b->getComponentID().getIntValue()] != 0, juce::dontSendNotification);
        if (! progression.hasKeyboardFocus(true)) progression.setText(proc.progressionText, false);
    }
    void run(std::initializer_list<int> tracks)
    {
        for (int t : tracks) proc.generate(t);
    }

    RitmosProcessor& proc;
    juce::OwnedArray<juce::ComboBox> combos;
    juce::OwnedArray<juce::ToggleButton> toggles;
    juce::OwnedArray<juce::TextButton> buttons;
    juce::TextEditor progression;
    std::vector<std::pair<int, const char*>> labels;
};
