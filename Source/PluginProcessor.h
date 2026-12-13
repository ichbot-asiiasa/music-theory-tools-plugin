#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <mutex>
#include <vector>
#include <array>
#include <atomic>
#include "SimpleSynth.h"

class MusicTheoryToolsProcessor : public juce::AudioProcessor
{
public:
    MusicTheoryToolsProcessor();
    ~MusicTheoryToolsProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Music Theory Tools"; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    /* Called on the message thread by the editor. */
    void enqueueNotes (const juce::var& events);
    void setParamFromUI (const juce::String& id, float value);
    juce::var getUIState() const;

    juce::String lastPage { "zh/theory-lab.html" };
    juce::AudioProcessorValueTreeState params;

private:
    struct Scheduled
    {
        double timeMs;
        int note;
        float vel;
        bool on, drum;
    };

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    std::mutex queueLock;
    std::vector<Scheduled> pending, due;
    juce::MidiBuffer generated;
    std::array<std::array<juce::uint8, 128>, 2> held {};   /* [melodic|drum][note] */
    SimpleSynth synth;
    std::atomic<float>* pInternal = nullptr;
    std::atomic<float>* pMidiOut  = nullptr;
    std::atomic<float>* pVolume   = nullptr;
    std::atomic<float>* pChannel  = nullptr;
    std::atomic<float>* pDrumCh   = nullptr;
    std::atomic<bool> panic { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MusicTheoryToolsProcessor)
};
