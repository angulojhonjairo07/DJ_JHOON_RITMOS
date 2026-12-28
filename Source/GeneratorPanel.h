#pragma once
#include "MidiPanel.h"

class GeneratorPanel : public juce::Component, private juce::Timer
{
public:
    explicit GeneratorPanel(RitmosProcessor& p) : proc(p)
    {
        const std::vector<const char*> roles {"Lead","Pad","Bell","Pluck","Piano","Guitarra","Marimba","Strings","Brass"};
        for (int row = 0; row < 6; ++row)
        {
            const int t = tracks[row], y = rowY(row), k = t * 6;
            button("Generar idea", 96, y, 102, [this, t] { run({ t }); });
            if (t != 6) combo(k, roles, 922, y, 86);
            combo(k + 1, {"Oct -2","Oct -1","Oct 0","Oct +1","Oct +2"}, 1010, y, 68);
            combo(k + 2, {"Vel 60%","Vel 80%","Vel 100%","Vel 115%"}, 1080, y, 76);
            toggle(k + 3, "Bloq", 6, y + 29); toggle(k + 4, "Mute", 72, y + 29); toggle(k + 5, "Solo", 138, y + 29);
        }
        const char* titles[] {"Armonía","Variación / síncopa","Inversión","Nº de acordes","Restricción",
                              "Arpegio: modo","Arpegio: figura","Arpegio: octavas","Swing extra","Arpegio: duración",
                              "Arpegio: probabilidad","Arpegio: pasos"};
        const std::vector<const char*> items[] { {"Tríada","Sus4","Séptima","Novena"}, {"Baja","Media","Alta"},
            {"Fundamental","1ª inversión","2ª inversión"}, {"1","2","3","4"}, {"Libre","Dentro de la escala"},
            {"Ascendente","Descendente","Asc. y desc.","Aleatorio"}, {"1/4","1/8","1/16","1/32"}, {"1","2","3"},
            {"0","1","2","3"}, {"25%","50%","75%","100%"}, {"25%","50%","75%","100%"}, {"4","8","12","16"} };
        for (int i = 0; i < 12; ++i)
        {
            combo(48 + i, items[i], 180, 8 + i * 27, 240);
            settings.addAndMakeVisible(combos.getLast());
            auto* l = titlesShown.add(new juce::Label({}, tx(titles[i])));
            l->setBounds(8, 8 + i * 27, 170, 25);
            settings.addAndMakeVisible(l);
        }
        combo(65, {"Activado","Desactivado"}, 180, 336, 240);
        settings.addAndMakeVisible(combos.getLast());
        auto* dialogue = titlesShown.add(new juce::Label({}, tx("Pregunta y respuesta")));
        dialogue->setBounds(8, 336, 170, 25);
        settings.addAndMakeVisible(dialogue);
        button("MIS SONIDOS", 696, 6, 160, [this] { if (onSounds) onSounds(); });
        button("GENERAR IDEAS", 8, 6, 220, [this] { run({ 7,0,1,5,6,2 }); });
        button("Play/Stop", 404, 6, 90, [this] { proc.playing = ! proc.playing.load(); });
        button("⚙ Ajustes", 1030, 6, 122, [this] { settings.setVisible(! settings.isVisible()); settings.toFront(false); });
        combo(63, {"Ánimo: del género","Alegre","Triste","Oscuro"}, 502, 6, 180);
        auto* mood = combos.getLast();
        mood->onChange = [this, mood]
        {
            const int m = mood->getSelectedId() - 1;
            proc.cfg[63] = m;
            auto* scale = proc.params.getParameter("scale");
            if (m > 0) scale->setValueNotifyingHost(scale->convertTo0to1(m == 1 ? 0.0f : m == 2 ? 1.0f : 6.0f));
        };
        exportAll.setButtonText("EXPORTAR TODO");
        exportAll.setBounds(236, 6, 160, 28);
        exportAll.onClick = [this] { if (! exportAll.wasDragged()) saveAll(); };
        addAndMakeVisible(exportAll);
        addChildComponent(settings);
        settings.setBounds(724, 38, 428, 370);
        timerCallback();
        startTimerHz(4);
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colour(0xff151519));
        g.setColour(juce::Colour(0xffd4d7dc));
        const char* names[] {"Melodía 1","Ritmo","Arpegio","Bajo","Acordes","Pad"};
        for (int row = 0; row < 6; ++row)
        {
            g.setColour(juce::Colour(0xffd4d7dc));
            g.setColour(juce::Colour(0xffff1f2d));
            g.fillRoundedRectangle(4.0f, (float) rowY(row) + 4, 18.0f, 20.0f, 4.0f);
            g.setColour(juce::Colours::white);
            g.drawText(juce::String(row + 1), 4, rowY(row) + 4, 18, 20, juce::Justification::centred);
            g.drawText(tx(names[row]), 26, rowY(row), 68, 28, juce::Justification::centredLeft);
            paintPreview(g, row);
        }
        g.setColour(juce::Colour(0xffd4d7dc));

    }

    std::function<void(int)> onOpen;
    std::function<void()> onSounds;

    // Clic en la miniatura: piano roll. Arrastrar: se lleva el MIDI de esa pista.
    void mouseDown(const juce::MouseEvent&) override { dragged = false; }
    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (dragged || e.getDistanceFromDragStart() < 6) return;
        for (int row = 0; row < 6; ++row)
        {
            if (! preview(row).contains(e.getMouseDownPosition())) continue;
            dragged = true;
            const int t = tracks[row];
            bool any = false;
            for (auto& n : proc.notes) any = any || n.track == t;
            if (! any) return;
            const auto file = midiio::write(proc, t, juce::File::getSpecialLocation(juce::File::tempDirectory)
                .getChildFile("DJ JHOON RITMOS").getChildFile(juce::String(midiio::names[row]) + ".mid"));
            if (file.existsAsFile())
                juce::DragAndDropContainer::performExternalDragDropOfFiles({ file.getFullPathName() }, false, this);
        }
    }
    void mouseUp(const juce::MouseEvent& e) override
    {
        if (dragged) return;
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
    static constexpr int tracks[6] {0,1,5,6,7,2};
    static int rowY(int row) { return 40 + row * 61; }
    static juce::Rectangle<int> preview(int row) { return { 204, rowY(row), 706, 56 }; }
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
        juce::ignoreUnused(label);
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
        auto* b = buttons.add(new juce::TextButton(tx(name)));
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
    }
    void run(std::initializer_list<int> list)
    {
        proc.history.push(proc.notes);
        for (int t : list) proc.generate(t, false);
        proc.remember();
        repaint();
    }

    void saveAll()
    {
        chooser = std::make_unique<juce::FileChooser>("Exportar todo",
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("RITMOS completo.mid"), "*.mid");
        chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                 | juce::FileBrowserComponent::warnAboutOverwriting,
            [this](const juce::FileChooser& fc)
            {
                if (fc.getResult() != juce::File()) midiio::write(proc, -1, fc.getResult().withFileExtension("mid"));
            });
    }
    struct Popup : juce::Component
    {
        void paint(juce::Graphics& g) override
        {
            g.fillAll(juce::Colour(0xff1c1c22));
            g.setColour(juce::Colour(0xffff1f2d)); g.drawRect(getLocalBounds(), 2);
        }
    };

    RitmosProcessor& proc;
    Popup settings;
    juce::OwnedArray<juce::Label> titlesShown;
    DragHandle exportAll { proc, -1, "RITMOS completo" };
    std::unique_ptr<juce::FileChooser> chooser;
    bool dragged = false;
    juce::OwnedArray<juce::ComboBox> combos;
    juce::OwnedArray<juce::ToggleButton> toggles;
    juce::OwnedArray<juce::TextButton> buttons;
};
