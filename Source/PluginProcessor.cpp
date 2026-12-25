#include "PluginProcessor.h"
#include "PluginEditor.h"

RitmosProcessor::RitmosProcessor()
    : AudioProcessor(BusesProperties().withOutput("Salida", juce::AudioChannelSet::stereo(), true)),
      params(*this, nullptr, "RITMOS", layout()) {}

juce::AudioProcessorValueTreeState::ParameterLayout RitmosProcessor::layout()
{
    juce::StringArray g, s;
    for (auto& x : ritmos::genres) g.add(tx(x.name));
    for (auto& x : ritmos::scales) s.add(tx(x.name));
    const juce::StringArray keys {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};

    juce::AudioProcessorValueTreeState::ParameterLayout l;
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"genre",1}, tx("Género"), g, 0),
          std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"key",1}, "Tonalidad", keys, 0),
          std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"scale",1}, "Escala", s, 1),
          std::make_unique<juce::AudioParameterInt>(juce::ParameterID{"bpm",1}, "BPM", 60, 200, 140),
          std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"sync",1}, "Sync", true));
    return l;
}

void RitmosProcessor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    audio.clear();
    midi.clear();
    const int size = audio.getNumSamples();
    double bpm = 0.0, ppq = 0.0;
    bool hostPlaying = false;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
        {
            bpm = pos->getBpm().orFallback(0.0);
            ppq = pos->getPpqPosition().orFallback(0.0);
            hostPlaying = pos->getIsPlaying();
        }
    hostBpm = bpm;
    const bool sync = *params.getRawParameterValue("sync") > 0.5f;
    const bool follow = sync && hostPlaying;
    const double tempo = sync && bpm > 0 ? bpm : (double) *params.getRawParameterValue("bpm");
    const double perSample = tempo / 60.0 / rate, span = perSample * size;
    const bool run = follow || playing.load();

    auto off = [&](Active& a, int at)
    {
        midi.addEvent(juce::MidiMessage::noteOff(a.ch, a.pitch), at);
        for (auto& v : voices) if (v.ch == a.ch && v.pitch == a.pitch) v.held = false;
        a.ch = 0;
    };
    double start = follow ? ppq : internalPos;
    const bool jumped = expected >= 0 && std::abs(start - expected) > 0.01;
    for (auto& a : active)
        if (a.ch != 0)
        {
            if (! run || jumped) off(a, 0);
            else if (a.left < span) off(a, juce::jlimit(0, size - 1, (int) (a.left / perSample)));
            else a.left -= span;
        }

    if (run)
    {
        const juce::SpinLock::ScopedLockType sl(lock);
        const double from = std::fmod(std::max(start, 0.0), total);
        for (auto& n : notes)
        {
            double d = n.start - from;
            if (d < 0) d += total;
            if (d >= span) continue;
            const int at = juce::jlimit(0, size - 1, (int) (d / perSample));
            const int ch = n.track == 8 ? 10 : n.track + 1;
            for (auto& a : active) if (a.ch == ch && a.pitch == n.pitch) off(a, at);
            for (auto& a : active)
                if (a.ch == 0)
                {
                    midi.addEvent(juce::MidiMessage::noteOn(ch, n.pitch, (juce::uint8) n.vel), at);
                    a = { ch, n.pitch, n.len - (span - d) };
                    if (a.left < 0) a.left = 0;
                    if (preview.load())
                        for (auto& v : voices)
                            if (v.amp < 0.001f) { v = { ch, n.pitch, 0, 0.15f * (float) n.vel / 127.0f, true }; break; }
                    break;
                }
        }
        playhead = from;
        expected = start + span;
        internalPos = std::fmod(expected, total);
    }
    else { internalPos = 0; expected = -1; playhead = 0; }

    // Sonido de prueba: seno para notas, ruido corto para percusión.
    for (auto& v : voices)
    {
        if (v.amp < 0.001f) continue;
        const float step = (float) (juce::MidiMessage::getMidiNoteInHertz(juce::jmax(0, v.pitch)) / rate);
        const float decay = v.ch == 10 ? 0.998f : (v.held ? 0.99999f : 0.995f);
        for (int i = 0; i < size; ++i)
        {
            const float x = v.ch == 10 ? noise.nextFloat() * 2.0f - 1.0f
                                       : std::sin(v.phase * juce::MathConstants<float>::twoPi);
            for (int c = 0; c < audio.getNumChannels(); ++c) audio.addSample(c, i, x * v.amp);
            v.phase += step; if (v.phase >= 1.0f) v.phase -= 1.0f;
            v.amp *= decay;
        }
    }
}

void RitmosProcessor::getStateInformation(juce::MemoryBlock& data)
{
    auto state = params.copyState();
    juce::String text;
    {
        const juce::SpinLock::ScopedLockType sl(lock);
        for (auto& n : notes)
            text << n.start << ' ' << n.len << ' ' << n.pitch << ' ' << n.vel << ' ' << n.track << ';';
    }
    state.setProperty("notes", text, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary(*xml, data);
}

void RitmosProcessor::setStateInformation(const void* data, int size)
{
    auto xml = getXmlFromBinary(data, size);
    if (xml == nullptr || ! xml->hasTagName(params.state.getType())) return;
    auto state = juce::ValueTree::fromXml(*xml);
    ritmos::Notes loaded;
    for (auto& item : juce::StringArray::fromTokens(state["notes"].toString(), ";", ""))
    {
        auto f = juce::StringArray::fromTokens(item, " ", "");
        if (f.size() != 5) continue;
        ritmos::Note n { f[0].getDoubleValue(), f[1].getDoubleValue(), f[2].getIntValue(),
                         f[3].getIntValue(), juce::jlimit(0, 8, f[4].getIntValue()) };
        ritmos::clampNote(n, total);
        loaded.push_back(n);
    }
    params.replaceState(state);
    const juce::SpinLock::ScopedLockType sl(lock);
    notes = loaded;
    history = {};
}

juce::AudioProcessorEditor* RitmosProcessor::createEditor() { return new RitmosEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RitmosProcessor(); }
