// Feeds note events into the processor the way the web UI does and checks MIDI + audio output.
#include "../Source/PluginProcessor.h"
#include <cstdio>
#include <thread>

static juce::var ev (int note, bool drum, double delay, double dur)
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("note", note); o->setProperty ("drum", drum);
    o->setProperty ("delay", delay); o->setProperty ("dur", dur); o->setProperty ("vel", 0.8);
    return juce::var (o);
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    MusicTheoryToolsProcessor p;
    p.setPlayConfigDetails (0, 2, 48000.0, 480);
    p.prepareToPlay (48000.0, 480);

    juce::Array<juce::var> list { ev (60, false, 0.0, 0.08), ev (64, false, 0.0, 0.08), ev (60, false, 0.05, 0.08), ev (36, true, 0.02, 0.1) };
    p.enqueueNotes (juce::var (list));

    juce::AudioBuffer<float> buf (2, 480);
    int ons = 0, offs = 0, ch1 = 0, ch10 = 0; double energy = 0;
    for (int b = 0; b < 40; ++b)              // 40 blocks x 10 ms
    {
        juce::MidiBuffer midi;
        p.processBlock (buf, midi);
        for (const auto m : midi)
        {
            auto msg = m.getMessage();
            if (msg.isNoteOn()) ++ons; if (msg.isNoteOff()) ++offs;
            if (msg.getChannel() == 1) ++ch1; if (msg.getChannel() == 10) ++ch10;
            std::printf ("block %2d @%3d  %s\n", b, m.samplePosition, msg.getDescription().toRawUTF8());
        }
        energy += buf.getRMSLevel (0, 0, 480) + buf.getRMSLevel (1, 0, 480);
        std::this_thread::sleep_for (std::chrono::milliseconds (10));
    }
    std::printf ("note-ons %d, note-offs %d, ch1 %d, ch10 %d, audio energy %.3f\n", ons, offs, ch1, ch10, energy);
    const bool ok = ons == 4 && offs == 4 && ch10 == 2 && energy > 0.05;

    // built-in sound off + MIDI off → silence and no MIDI
    p.setParamFromUI ("internal", 0); p.setParamFromUI ("midiOut", 0);
    p.enqueueNotes (juce::var (juce::Array<juce::var> { ev (67, false, 0.0, 0.05) }));
    double e2 = 0; int m2 = 0;
    for (int b = 0; b < 10; ++b) { juce::MidiBuffer midi; p.processBlock (buf, midi); m2 += midi.getNumEvents(); e2 += buf.getRMSLevel (0, 0, 480); std::this_thread::sleep_for (std::chrono::milliseconds (10)); }
    std::printf ("with both off: midi %d, energy %.4f\n", m2, e2);

    // state round trip
    juce::MemoryBlock mb; p.lastPage = "en/mode-mixer.html"; p.getStateInformation (mb);
    MusicTheoryToolsProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
    std::printf ("restored page %s, internal %d\n", q.lastPage.toRawUTF8(), (int) q.getUIState()["internal"]);

    const bool ok2 = m2 == 0 && e2 < 1e-6 && q.lastPage == "en/mode-mixer.html";
    std::printf (ok && ok2 ? "PASS\n" : "FAIL\n");
    return ok && ok2 ? 0 : 1;
}
