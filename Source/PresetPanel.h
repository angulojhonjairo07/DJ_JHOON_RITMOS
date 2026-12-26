#pragma once
#include "PluginProcessor.h"

class PresetPanel : public juce::Component, private juce::Timer
{
public:
    explicit PresetPanel(RitmosProcessor& p) : proc(p)
    {
        for (auto& g : ritmos::genres) genre.addItem(tx(g.name), genre.getNumItems() + 1);
        genre.setSelectedId(1);
        name.setTextToShowWhenEmpty("Nombre del favorito", juce::Colours::grey);
        place(genre, 230, 20, 300); place(presetButton, 545, 20, 200);
        place(name, 230, 80, 300); place(saveFav, 545, 80, 200);
        place(favs, 230, 130, 300); place(loadFav, 545, 130, 200); place(folder, 760, 130, 200);
        place(ideas, 230, 190, 300); place(loadIdea, 545, 190, 200);
        place(saveProject, 230, 250, 300); place(loadProject, 545, 250, 200);
        place(status, 20, 340, 1100);

        presetButton.onClick = [this] { proc.applyPreset(genre.getSelectedId() - 1); say("Preset cargado"); };
        saveFav.onClick = [this]
        {
            const auto n = juce::File::createLegalFileName(name.getText().trim());
            if (n.isEmpty()) return say("Escribe un nombre");
            const auto file = dir().getChildFile(n + ".ritmos");
            if (file.existsAsFile()) return say("Ya existe un favorito con ese nombre");
            save(file);
        };
        loadFav.onClick = [this] { if (favs.getSelectedId() > 0) load(dir().getChildFile(favs.getText() + ".ritmos")); };
        folder.onClick = [this] { dir().createDirectory(); dir().revealToUser(); };
        loadIdea.onClick = [this]
        {
            const int i = ideas.getSelectedId() - 1;
            if (i >= 0 && i < (int) proc.ideas.size())
                say(proc.load(proc.ideas[(size_t) i].second) ? "Idea recuperada" : "No se pudo recuperar");
        };
        saveProject.onClick = [this] { choose(true); };
        loadProject.onClick = [this] { choose(false); };
        startTimerHz(2);
    }
    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colour(0xff151519));
        g.setColour(juce::Colours::silver);
        const char* titles[] {"Preset por género", "Guardar favorito", "Mis favoritos", "Historial de ideas", "Proyecto completo"};
        const int ys[] {20, 80, 130, 190, 250};
        for (int i = 0; i < 5; ++i) g.drawText(tx(titles[i]), 20, ys[i], 200, 30, juce::Justification::centredLeft);
    }

private:
    static juce::File dir()
    {
        return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
            .getChildFile("DJ JHOON RITMOS").getChildFile("Favoritos");
    }
    void place(juce::Component& c, int x, int y, int w) { c.setBounds(x, y, w, 30); addAndMakeVisible(c); }
    void say(const juce::String& s) { status.setText(s, juce::dontSendNotification); }
    void save(const juce::File& file)
    {
        juce::MemoryBlock data;
        proc.getStateInformation(data);
        file.getParentDirectory().createDirectory();
        say(file.replaceWithData(data.getData(), data.getSize()) ? "Guardado: " + file.getFileName()
                                                               : juce::String("No se pudo guardar"));
    }
    void load(const juce::File& file)
    {
        juce::MemoryBlock data;
        say(file.loadFileAsData(data) && proc.load(data) ? "Cargado: " + file.getFileName()
                                                         : juce::String("No se pudo cargar"));
    }
    void choose(bool saving)
    {
        chooser = std::make_unique<juce::FileChooser>("Proyecto RITMOS",
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.ritmos");
        const int flags = juce::FileBrowserComponent::canSelectFiles
            | (saving ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting
                      : (int) juce::FileBrowserComponent::openMode);
        chooser->launchAsync(flags, [this, saving](const juce::FileChooser& fc)
        {
            const auto f = fc.getResult();
            if (f == juce::File()) return;
            if (saving) save(f.withFileExtension("ritmos")); else load(f);
        });
    }
    // Actualiza las listas solo cuando cambian, para no perder la selección.
    void timerCallback() override
    {
        if (! isVisible()) return;
        juce::StringArray names, history;
        for (auto& f : dir().findChildFiles(juce::File::findFiles, false, "*.ritmos"))
            names.add(f.getFileNameWithoutExtension());
        names.sort(true);
        for (auto& i : proc.ideas) history.add(i.first);
        auto refresh = [](juce::ComboBox& box, const juce::StringArray& items, juce::StringArray& shown)
        {
            if (items == shown) return;
            shown = items;
            const auto selected = box.getText();
            box.clear(juce::dontSendNotification);
            box.addItemList(items, 1);
            box.setSelectedId(items.indexOf(selected) + 1, juce::dontSendNotification);
        };
        refresh(favs, names, shownFavs);
        refresh(ideas, history, shownIdeas);
    }

    RitmosProcessor& proc;
    juce::ComboBox genre, favs, ideas;
    juce::TextEditor name;
    juce::TextButton presetButton { "Cargar preset" }, saveFav { "Guardar" }, loadFav { "Cargar" },
        folder { "Abrir carpeta" }, loadIdea { "Recuperar" }, saveProject { "Guardar proyecto" },
        loadProject { "Cargar proyecto" };
    juce::Label status;
    juce::StringArray shownFavs, shownIdeas;
    std::unique_ptr<juce::FileChooser> chooser;
};
