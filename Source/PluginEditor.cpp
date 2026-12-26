#include "PluginEditor.h"

namespace {
const juce::Colour black {0xff0a0a0c}, panel {0xff151519}, red {0xffff1f2d},
                   darkRed {0xff6e0b12}, silver {0xffd4d7dc};
}

MainView::MainView(RitmosProcessor& p) : proc(p), roll(p), generators(p), drums(p), midiPanel(p), presets(p)
{
    for (juce::Component* view : { (juce::Component*) &generators, (juce::Component*) &roll,
                                   (juce::Component*) &drums, (juce::Component*) &midiPanel, (juce::Component*) &presets })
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
    openRoll.onClick = [this] { show(roll.isVisible() ? (juce::Component&) generators : roll); };
    openDrums.onClick = [this] { show(drums.isVisible() ? (juce::Component&) generators : drums); };
    openMidi.onClick = [this] { show(midiPanel.isVisible() ? (juce::Component&) generators : midiPanel); };
    for (int i = 0; i < (int) ritmos::genres.size(); ++i)
    {
        auto* b = genreButtons.add(new juce::TextButton(tx(ritmos::genres[(size_t) i].name) + "\n" + juce::String(ritmos::genres[(size_t) i].bpm) + " BPM"));
        b->setBounds(20 + i * 130, 125, 122, 46);
        b->onClick = [this, i]
        {
            genreA->setValueAsCompleteGesture((float) i);
            bpm.setValue(ritmos::genres[(size_t) i].bpm);
            scale.setSelectedId(ritmos::genres[(size_t) i].scale + 1);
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
    setSize(1200, 750);
    startTimerHz(5);
}

void MainView::show(juce::Component& view)
{
    for (juce::Component* c : { (juce::Component*) &generators, (juce::Component*) &roll,
                                (juce::Component*) &drums, (juce::Component*) &midiPanel, (juce::Component*) &presets })
        c->setVisible(c == &view);
}

void MainView::showGenre(int index)
{
    for (int i = 0; i < genreButtons.size(); ++i)
        genreButtons[i]->setToggleState(i == index, juce::dontSendNotification);
}

void MainView::timerCallback()
{
    const double host = proc.hostBpm.load();
    const bool follow = sync.getToggleState() && host > 0;
    bpm.setVisible(! follow); // con sync manda el tempo del DAW
    hostInfo.setText(follow ? "DAW: " + juce::String(host, 1) : juce::String("Interno"),
                     juce::dontSendNotification);
}

void MainView::paint(juce::Graphics& g)
{
    g.fillAll(black);
    g.setGradientFill({darkRed, 0, 0, black, 0, 120, false});
    g.fillRect(0, 0, 1200, 115);
    auto text = [&g](const juce::String& s, int x, int y, int w, int h, float size, juce::Colour c)
    {
        g.setColour(c);
        g.setFont(juce::Font(juce::FontOptions(size, juce::Font::bold)));
        g.drawText(s, x, y, w, h, juce::Justification::centred);
    };
    text("DJ JHOON BEATS", 20, 30, 270, 50, 28, silver);
    text(tx("DJ JHOON – RITMOS"), 300, 15, 600, 60, 46, silver);
    text("CREA. COMBINA. PRODUCE.", 300, 75, 600, 25, 17, red);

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
    setResizeLimits(840, 525, 1920, 1200);
    getConstrainer()->setFixedAspectRatio(1.6);
    setSize(1200, 750);
}

void RitmosEditor::resized()
{
    view.setTransform(juce::AffineTransform::scale((float) getWidth() / 1200.0f));
}
