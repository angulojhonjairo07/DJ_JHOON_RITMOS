#include "PluginEditor.h"

namespace {
const juce::Colour black {0xff0a0a0c}, panel {0xff151519}, red {0xffff1f2d},
                   darkRed {0xff6e0b12}, silver {0xffd4d7dc};
}

MainView::MainView(RitmosProcessor& p) : proc(p), roll(p), generators(p), drums(p), midiPanel(p), presets(p), sounds(p), piano(p.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    addAndMakeVisible(piano);
    piano.setBounds(170, 752, 860, 62);
    piano.setAvailableRange(36, 96);
    piano.setKeyWidth(860.0f / 36.0f);
    piano.setScrollButtonsVisible(false);
    for (juce::Component* view : { (juce::Component*) &generators, (juce::Component*) &roll,
                                   (juce::Component*) &drums, (juce::Component*) &midiPanel, (juce::Component*) &presets, (juce::Component*) &sounds })
    {
        addChildComponent(view);
        view->setBounds(20, 180, 1160, 412);
    }
    generators.setVisible(true);
    generators.onOpen = [this](int t) { show(roll); roll.showTrack(t); };
    for (auto* button : { &openRoll, &openDrums, &openMidi, &openPresets }) addAndMakeVisible(button);
    openRoll.setBounds(320, 630, 300, 40);
    openDrums.setBounds(320, 685, 300, 40);
    openMidi.setBounds(635, 630, 270, 40);
    openPresets.setBounds(635, 685, 270, 40);
    openPresets.onClick = [this] { show(presets.isVisible() ? (juce::Component&) generators : presets); };
    generators.onSounds = [this] { show(sounds); };
    sounds.onBack = [this] { show(generators); };
    progression.setTextToShowWhenEmpty(tx("Progresión propia: 1 6 3 7"), juce::Colours::grey);
    progression.setBounds(940, 564, 240, 28);
    progression.onTextChange = [this] { proc.progressionText = progression.getText(); };
    addAndMakeVisible(progression);
    openRoll.onClick = [this] { show(roll.isVisible() ? (juce::Component&) generators : roll); };
    openDrums.onClick = [this] { show(drums.isVisible() ? (juce::Component&) generators : drums); };
    openMidi.onClick = [this] { show(midiPanel.isVisible() ? (juce::Component&) generators : midiPanel); };
    for (int i = 0; i < (int) ritmos::genres.size(); ++i)
    {
        auto* b = genreButtons.add(new juce::TextButton(tx(ritmos::genres[(size_t) i].name) + "  " + juce::String(ritmos::genres[(size_t) i].bpm) + " BPM"));
        b->setBounds(20 + (i % 7) * 166, 123 + (i / 7) * 28, 160, 27);
        b->onClick = [this, i]
        {
            genreA->setValueAsCompleteGesture((float) i);
            proc.applySounds(i);
            bpm.setValue(ritmos::genres[(size_t) i].bpm);
            const int mood = proc.cfg[63];
            scale.setSelectedId((mood == 1 ? 0 : mood == 2 ? 1 : mood == 3 ? 6 : ritmos::genres[(size_t) i].scale) + 1);
        };
        addAndMakeVisible(b);
    }
    auto choices = [this](juce::ComboBox& box, const char* id)
    {
        auto* c = dynamic_cast<juce::AudioParameterChoice*>(proc.params.getParameter(id));
        box.addItemList(c->choices, 1);
        addAndMakeVisible(box);
    };
    choices(key, "key");
    choices(scale, "scale");
    key.setBounds(940, 600, 70, 32);
    scale.setBounds(1018, 600, 162, 32);
    bpm.setBounds(940, 645, 240, 32);
    sync.setBounds(940, 685, 130, 30);
    hostInfo.setBounds(1070, 685, 110, 30);
    for (juce::Component* c : { (juce::Component*) &bpm, (juce::Component*) &sync, (juce::Component*) &hostInfo })
        addAndMakeVisible(c);

    keyA = std::make_unique<APVTS::ComboBoxAttachment>(proc.params, "key", key);
    scaleA = std::make_unique<APVTS::ComboBoxAttachment>(proc.params, "scale", scale);
    bpmA = std::make_unique<APVTS::SliderAttachment>(proc.params, "bpm", bpm);
    syncA = std::make_unique<APVTS::ButtonAttachment>(proc.params, "sync", sync);
    genreA = std::make_unique<juce::ParameterAttachment>(*proc.params.getParameter("genre"),
                 [this](float v) { showGenre((int) v); });
    genreA->sendInitialUpdate();
    addAndMakeVisible(volume);
    volume.setBounds(60, 605, 100, 100);
    volumeA = std::make_unique<APVTS::SliderAttachment>(proc.params, "vol", volume);
    setSize(1200, 820);
    startTimerHz(20);
}

void MainView::paintOverChildren(juce::Graphics& g)
{
    const juce::Rectangle<float> area(19, 179, 1162, 414);
    g.setColour(red.withAlpha(0.25f)); g.drawRoundedRectangle(area.expanded(3), 9, 4.0f);
    g.setColour(red); g.drawRoundedRectangle(area, 6, 1.5f);
    g.setColour(silver); g.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::bold)));
    g.drawText("VOL. PRUEBA", 50, 705, 120, 18, juce::Justification::centred);
    g.drawText("SALIDA", 200, 705, 70, 18, juce::Justification::centred);
    const int lit = juce::roundToInt(juce::jlimit(0.0f, 1.0f, proc.level.load()) * 16.0f);
    for (int i = 0; i < 16; ++i)
    {
        const auto on = i < 11 ? juce::Colours::limegreen : i < 14 ? juce::Colours::yellow : red;
        g.setColour(i < lit ? on : on.withAlpha(0.15f));
        g.fillRect(225, 695 - i * 6, 20, 4);
    }
}

void MainView::show(juce::Component& view)
{
    for (juce::Component* c : { (juce::Component*) &generators, (juce::Component*) &roll,
                                (juce::Component*) &drums, (juce::Component*) &midiPanel, (juce::Component*) &presets, (juce::Component*) &sounds })
        c->setVisible(c == &view);
}

void MainView::showGenre(int index)
{
    for (int i = 0; i < genreButtons.size(); ++i)
        genreButtons[i]->setToggleState(i == index, juce::dontSendNotification);
}

void MainView::timerCallback()
{
    repaint(215, 600, 40, 115); // medidor
    if (! progression.hasKeyboardFocus(true)) progression.setText(proc.progressionText, false);
    const double host = proc.hostBpm.load();
    const bool follow = sync.getToggleState() && host > 0;
    bpm.setVisible(! follow); // con sync manda el tempo del DAW
    hostInfo.setText(follow ? "DAW: " + juce::String(host, 1) : juce::String("Interno"),
                     juce::dontSendNotification);
}

void MainView::paint(juce::Graphics& g)
{
    g.fillAll(black);
    g.setGradientFill({juce::Colour(0xffa30d16), 600, 0, black, 600, 125, false});
    g.fillRect(0, 0, 1200, 122);
    juce::Random city(5); // silueta de ciudad, siempre igual
    for (int x = 0; x < 1200; x += 26)
    {
        const int h = 20 + city.nextInt(x > 330 && x < 870 ? 25 : 75);
        g.setColour(juce::Colour(0xb0060607));
        g.fillRect(x, 122 - h, 23, h);
        g.setColour(juce::Colour(0x70ff5a5a));
        for (int y = 126 - h; y < 116; y += 9)
            if (city.nextBool()) g.fillRect(x + 4 + city.nextInt(12), y, 3, 3);
    }
    auto text = [&g](const juce::String& s, int x, int y, int w, int h, float size, juce::Colour c)
    {
        g.setColour(c);
        g.setFont(juce::Font(juce::FontOptions(size, juce::Font::bold)));
        g.drawText(s, x, y, w, h, juce::Justification::centred);
    };
    auto neon = [&](const juce::String& s, int x, int y, int w, int h, float size)
    {
        g.setFont(juce::Font(juce::FontOptions(size, juce::Font::bold | juce::Font::italic)));
        g.setColour(juce::Colour(0x45ff1f2d));
        for (int dx = -4; dx <= 4; dx += 4)
            for (int dy = -4; dy <= 4; dy += 4)
                g.drawText(s, x + dx, y + dy, w, h, juce::Justification::centred);
        g.setGradientFill({juce::Colours::white, 0, (float) y + 10, juce::Colour(0xff6f747c), 0, (float) (y + h), false});
        g.drawText(s, x, y, w, h, juce::Justification::centred);
    };
    juce::Path crown;
    crown.startNewSubPath(125, 32);
    for (auto point : { juce::Point<float>(120, 10), juce::Point<float>(136, 22), juce::Point<float>(150, 6),
                        juce::Point<float>(164, 22), juce::Point<float>(180, 10), juce::Point<float>(175, 32) })
        crown.lineTo(point);
    crown.closeSubPath();
    g.setColour(red); g.fillPath(crown);
    neon("DJ JHOON", 20, 34, 260, 46, 42);
    text("BEATS", 100, 78, 180, 26, 24, red);
    neon("RITMOS", 300, 6, 600, 74, 76);
    text(tx("MELODÍAS • ARPEGIOS • ACORDES • BAJO • RITMOS"), 300, 80, 600, 18, 14, silver);
    text("CREA. COMBINA. PRODUCE.", 300, 99, 600, 20, 16, red);
    text(tx("Trap • Detroit • Afrobeat • Reggaetón • Dancehall • Salsa"), 0, 732, 1200, 17, 13, silver);
    neon("BARRIO MUSIC", 8, 760, 156, 44, 19);
    neon("Dj Jhoon", 1036, 760, 156, 44, 30);
    auto box = [&](juce::Rectangle<int> r, const juce::String& title, const char* phase)
    {
        g.setColour(panel);  g.fillRoundedRectangle(r.toFloat(), 8);
        g.setColour(red);    g.drawRoundedRectangle(r.toFloat(), 8, 1.5f);
        text(title, r.getX(), r.getY(), r.getWidth(), r.getHeight() - 16, 17, silver);
        text(tx(phase), r.getX(), r.getBottom() - 20, r.getWidth(), 16, 11, red);
    };
    for (int i = 0; i < 5; ++i)
        box({20, 185 + i * 58, 850, 52}, tx("MELODÍA ") + juce::String(i + 1), "Fase 3");
    box({885, 185, 295, 284}, "ARPEGIADOR", "Fase 3");
    box({20, 480, 383, 70}, "BAJO", "Fase 3");
    box({408, 480, 383, 70}, "ACORDES", "Fase 3");
    box({796, 480, 384, 70}, "RITMOS", "Fase 4");
    box({20, 560, 900, 170}, "", "");
}

RitmosEditor::RitmosEditor(RitmosProcessor& p) : AudioProcessorEditor(p), view(p)
{
    look.setColour(juce::TextButton::buttonColourId, panel);
    look.setColour(juce::TextButton::buttonOnColourId, red);
    look.setColour(juce::ComboBox::backgroundColourId, panel);
    look.setColour(juce::ComboBox::outlineColourId, red);
    look.setColour(juce::ToggleButton::tickColourId, red);
    setLookAndFeel(&look);
    addAndMakeVisible(view);
    setResizable(true, true);
    setResizeLimits(720, 492, 1800, 1230);
    getConstrainer()->setFixedAspectRatio(1200.0 / 820.0);
    setSize(1100, 752);
}

void RitmosEditor::resized()
{
    view.setTransform(juce::AffineTransform::scale((float) getWidth() / 1200.0f));
}
