#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

class MusicTheoryToolsEditor : public juce::AudioProcessorEditor,
                               private juce::Timer
{
public:
    explicit MusicTheoryToolsEditor (MusicTheoryToolsProcessor&);
    ~MusicTheoryToolsEditor() override;

    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff0b0c10)); }

private:
    void timerCallback() override;
    void sendState();
    juce::WebBrowserComponent::Options makeOptions();

    MusicTheoryToolsProcessor& proc;
    juce::WebBrowserComponent browser;
    juce::String lastStateJson;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MusicTheoryToolsEditor)
};
