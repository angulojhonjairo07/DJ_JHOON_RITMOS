#pragma once
#include "PluginProcessor.h"

class GeneratorPanel : public juce::Component, private juce::Timer
{
public:
    explicit GeneratorPanel(RitmosProcessor& p) : proc(p)
    {
        const std::vector<const char*> roles {"Lead","Pad","Bell","Pluck","Piano","Guitarra","Marimba","Strings","Brass"};
        for (int row = 0; row < 6; ++row)
        {
            const int t = tracks[row], y = rowY(row), k = t * 6;
            button("Generar idea", 96, y + 13, 102, [this, t] { run({ t }); });
            if (t == ritmos::drumTrack) { toggle(60, "Bloq", 492, y + 13); toggle(62, "Mute", 560, y + 13); continue; }
            if (t == 0) combo(k, roles, 492, y, 86);
            combo(k + 1, {"Oct -2","Oct -1","Oct 0","Oct +1","Oct +2"}, 580, y, 68);
            combo(k + 2, {"Vel 60%","Vel 80%","Vel 100%","Vel 115%"}, 650, y, 76);
            toggle(k + 3, "Bloq", 492, y + 28); toggle(k + 4, "Mute", 570, y + 28); toggle(k + 5, "Solo", 648, y + 28);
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
        button("GENERAR IDEAS", 8, 6, 250, [this] { run({ 0,1,5,6,7,8 }); });
        button("Play/Stop", 266, 6, 110, [this] { proc.playing = ! proc.playing.load(); });
        timerCallback();
        startTimerHz(4);
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colour(0xff151519));
        g.setColour(juce::Colour(0xffd4d7dc));
        const char* names[] {"Melodía 1","Ritmo","Arpegio","Bajo","Acordes","Percusión"};
        for (int row = 0; row < 6; ++row)
        {
            g.setColour(juce::Colour(0xffd4d7dc));
            g.drawText(tx(names[row]), 6, rowY(row), 88, 54, juce::Justification::centredLeft);
            paintPreview(g, row);
        }
        g.setColour(juce::Colour(0xffd4d7dc));
        for (auto& l : labels) g.drawText(tx(l.second), 730, l.first, 135, 26, juce::Justification::centredLeft);
    }

    std::function<void(int)> onOpen;

    void mouseUp(const juce::MouseEvent& e) override
    {
        for (int row = 0; row < 6; ++row)
            if (preview(row).contains(e.getPosition()) && onOpen) onOpen(tracks[row]);
    }
    void mouseMove(const juce::MouseEvent& e) override
    {
        bool over = false;
        for (int row = 0; row < 6; ++row) over = over || preview(row).contains(e.getPosition());
        setMouseCursor(over ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    }

private:
    static constexpr int tracks[6] {0,1,5,6,7,8};
    static int rowY(int row) { return 40 + row * 61; }
    static juce::Rectangle<int> preview(int row) { return { 204, rowY(row), 280, 56 }; }
    // Miniatura de la pista: 4 compases, altura ajustada a sus notas.
    void paintPreview(juce::Graphics& g, int row)
    {
        const auto r = preview(row);
        g.setColour(juce::Colour(0xff0a0a0c)); g.fillRect(r);
        g.setColour(juce::Colour(0xff6e0b12)); g.drawRect(r);
        for (int bar = 1; bar < 4; ++bar) g.drawVerticalLine(r.getX() + bar * r.getWidth() / 4, (float) r.getY(), (float) r.getBottom());
        int lo = 127, hi = 0;
        for (auto& n : proc.notes)
            if (n.track == tracks[row]) { lo = juce::jmin(lo, n.pitch); hi = juce::jmax(hi, n.pitch); }
        if (hi < lo)
        {
            g.setColour(juce::Colours::grey);
            g.drawText(tx("Vacía · clic para editar"), r, juce::Justification::centred);
            return;
        }
        g.setColour(juce::Colour(0xffff1f2d));
        const float unit = (float) r.getWidth() / 16.0f, high = (float) (r.getHeight() - 8);
        for (auto& n : proc.notes)
            if (n.track == tracks[row])
                g.fillRect((float) r.getX() + (float) n.start * unit,
                           (float) r.getY() + 2 + high * (float) (hi - n.pitch) / (float) juce::jmax(1, hi - lo),
                           juce::jmax(2.0f, (float) n.len * unit - 1), 4.0f);
    }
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
        repaint();
        if (! progression.hasKeyboardFocus(true)) progression.setText(proc.progressionText, false);
    }
    void run(std::initializer_list<int> list)
    {
        proc.history.push(proc.notes);
        for (int t : list) proc.generate(t, false);
        proc.remember();
        repaint();
    }

    RitmosProcessor& proc;
    juce::OwnedArray<juce::ComboBox> combos;
    juce::OwnedArray<juce::ToggleButton> toggles;
    juce::OwnedArray<juce::TextButton> buttons;
    juce::TextEditor progression;
    std::vector<std::pair<int, const char*>> labels;
};
