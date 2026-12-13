#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

MusicTheoryToolsProcessor::MusicTheoryToolsProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "MTT", createLayout())
{
    pInternal = params.getRawParameterValue ("internal");
    pMidiOut  = params.getRawParameterValue ("midiOut");
    pVolume   = params.getRawParameterValue ("volume");
    pChannel  = params.getRawParameterValue ("channel");
    pDrumCh   = params.getRawParameterValue ("drumChannel");
    pending.reserve (8192);
    due.reserve (8192);
}

juce::AudioProcessorValueTreeState::ParameterLayout MusicTheoryToolsProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<AudioParameterBool>  (ParameterID { "internal", 1 }, "Built-in sound", true));
    l.add (std::make_unique<AudioParameterBool>  (ParameterID { "midiOut", 1 },  "MIDI out", true));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "volume", 1 },   "Volume", 0.0f, 1.0f, 0.8f));
    l.add (std::make_unique<AudioParameterInt>   (ParameterID { "channel", 1 },  "MIDI channel", 1, 16, 1));
    l.add (std::make_unique<AudioParameterInt>   (ParameterID { "drumChannel", 1 }, "Drum MIDI channel", 1, 16, 10));
    return l;
}

bool MusicTheoryToolsProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void MusicTheoryToolsProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    synth.prepare (sampleRate);
    generated.ensureSize ((size_t) juce::jmax (512, samplesPerBlock) * 8);
}

/* ---------- from the web UI (message thread) ---------- */

void MusicTheoryToolsProcessor::enqueueNotes (const juce::var& events)
{
    auto* arr = events.getArray();
    if (arr == nullptr) return;

    const double now = juce::Time::getMillisecondCounterHiRes();
    std::lock_guard<std::mutex> lk (queueLock);

    for (auto& e : *arr)
    {
        if (pending.size() > 8000) break; /* never let a stalled host grow the queue forever */
        const int note = juce::jlimit (0, 127, (int) e.getProperty ("note", 60));
        const bool drum = (bool) e.getProperty ("drum", false);
        const double delay = juce::jlimit (0.0, 30.0, (double) e.getProperty ("delay", 0.0));
        const double dur   = juce::jlimit (0.02, 30.0, (double) e.getProperty ("dur", 0.5));
        const float vel    = juce::jlimit (0.05f, 1.0f, (float) (double) e.getProperty ("vel", 0.8));
        const double onMs  = now + delay * 1000.0;
        pending.push_back ({ onMs, note, vel, true, drum });
        pending.push_back ({ onMs + dur * 1000.0, note, 0.0f, false, drum });
    }
}

void MusicTheoryToolsProcessor::setParamFromUI (const juce::String& id, float value)
{
    if (auto* p = params.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (value));
}

juce::var MusicTheoryToolsProcessor::getUIState() const
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("internal", pInternal->load() > 0.5f);
    o->setProperty ("midiOut",  pMidiOut->load() > 0.5f);
    o->setProperty ("volume",   pVolume->load());
    o->setProperty ("channel",  (int) pChannel->load());
    o->setProperty ("drumChannel", (int) pDrumCh->load());
    return juce::var (o);
}

/* ---------- audio thread ---------- */

void MusicTheoryToolsProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    generated.clear();

    const double sr = getSampleRate() > 0 ? getSampleRate() : 44100.0;
    const double now = juce::Time::getMillisecondCounterHiRes();
    const double blockMs = n * 1000.0 / sr;
    const int ch  = juce::jlimit (1, 16, (int) pChannel->load());
    const int dch = juce::jlimit (1, 16, (int) pDrumCh->load());

    due.clear();
    {
        std::unique_lock<std::mutex> lk (queueLock, std::try_to_lock);
        if (lk.owns_lock() && ! pending.empty())
        {
            const double limit = now + blockMs;
            for (auto& e : pending)
                if (e.timeMs < limit) due.push_back (e);
            pending.erase (std::remove_if (pending.begin(), pending.end(),
                                           [limit] (const Scheduled& e) { return e.timeMs < limit; }),
                           pending.end());
        }
    }

    if (! due.empty())
    {
        std::sort (due.begin(), due.end(), [] (const Scheduled& a, const Scheduled& b)
                   { if (a.timeMs < b.timeMs) return true; if (b.timeMs < a.timeMs) return false; return ! a.on && b.on; });

        /* reference-count held notes so a repeated note isn't cut off by the previous note's off */
        for (auto& e : due)
        {
            const int offset = juce::jlimit (0, n - 1, (int) std::floor ((e.timeMs - now) * sr / 1000.0));
            const int channel = e.drum ? dch : ch;
            auto& count = held[e.drum ? 1 : 0][(size_t) e.note];
            if (e.on)
            {
                if (count > 0)  /* retrigger: end the sounding one first */
                    generated.addEvent (juce::MidiMessage::noteOff (channel, e.note), offset);
                count = (juce::uint8) juce::jmin (255, count + 1);
                generated.addEvent (juce::MidiMessage::noteOn (channel, e.note, e.vel), offset);
            }
            else
            {
                if (count > 1) { --count; continue; }
                count = 0;
                generated.addEvent (juce::MidiMessage::noteOff (channel, e.note), offset);
            }
        }
    }

    /* built-in sound */
    synth.setDrumChannel (dch);
    auto* left = buffer.getWritePointer (0);
    if (pInternal->load() > 0.5f)
    {
        int pos = 0;
        for (const auto meta : generated)
        {
            const int at = juce::jlimit (0, n, meta.samplePosition);
            if (at > pos) { synth.render (left + pos, at - pos); pos = at; }
            synth.handle (meta.getMessage());
        }
        if (pos < n) synth.render (left + pos, n - pos);

        const float vol = pVolume->load();
        for (int i = 0; i < n; ++i)
            left[i] = std::tanh (left[i] * vol * 1.4f);
    }
    else
    {
        synth.handle (juce::MidiMessage::allSoundOff (1));
    }
    for (int c = 1; c < buffer.getNumChannels(); ++c)
        buffer.copyFrom (c, 0, buffer, 0, 0, n);

    /* MIDI out: incoming MIDI passes through, plus the notes from the tools */
    if (pMidiOut->load() > 0.5f)
        midi.addEvents (generated, 0, n, 0);
}

/* ---------- state ---------- */

void MusicTheoryToolsProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = params.copyState();
    state.setProperty ("page", lastPage, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void MusicTheoryToolsProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        if (state.hasType (params.state.getType()))
        {
            lastPage = state.getProperty ("page", lastPage).toString();
            params.replaceState (state);
        }
    }
}

juce::AudioProcessorEditor* MusicTheoryToolsProcessor::createEditor()
{
    return new MusicTheoryToolsEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MusicTheoryToolsProcessor();
}
