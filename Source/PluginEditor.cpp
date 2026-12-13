#include "PluginEditor.h"
#include "BinaryData.h"
#include <cstring>

namespace
{
    /* web/<lang>/<file> is embedded as "<lang>__<file>" */
    std::optional<juce::WebBrowserComponent::Resource> getResource (const juce::String& url)
    {
        auto path = url.upToFirstOccurrenceOf ("?", false, false)
                       .upToFirstOccurrenceOf ("#", false, false)
                       .trimCharactersAtStart ("/");
        if (path.isEmpty()) path = "index.html";
        const auto flat = path.replace ("/", "__");

        for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
        {
            const char* name = BinaryData::namedResourceList[i];
            if (flat != BinaryData::getNamedResourceOriginalFilename (name))
                continue;

            int size = 0;
            const char* data = BinaryData::getNamedResource (name, size);
            if (data == nullptr) return std::nullopt;

            juce::WebBrowserComponent::Resource r;
            r.data.resize ((size_t) size);
            std::memcpy (r.data.data(), data, (size_t) size);
            r.mimeType = flat.endsWith (".js") ? "text/javascript" : "text/html";
            return r;
        }
        return std::nullopt;
    }
}

juce::WebBrowserComponent::Options MusicTheoryToolsEditor::makeOptions()
{
    using Opts = juce::WebBrowserComponent::Options;
    return Opts{}
        .withBackend (Opts::Backend::webview2)
        .withWinWebView2Options (Opts::WinWebView2{}
            .withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory)
                                     .getChildFile ("MusicTheoryToolsWebView")))
        .withNativeIntegrationEnabled()
        .withKeepPageLoadedWhenBrowserIsHidden()
        .withResourceProvider ([] (const juce::String& url) { return getResource (url); })
        .withEventListener ("notes", [this] (const juce::var& v)
        {
            proc.enqueueNotes (v.getProperty ("events", juce::var()));
        })
        .withEventListener ("param", [this] (const juce::var& v)
        {
            proc.setParamFromUI (v.getProperty ("id", "").toString(),
                                 (float) (double) v.getProperty ("value", 0.0));
        })
        .withEventListener ("page", [this] (const juce::var& v)
        {
            const auto path = v.getProperty ("path", "").toString();
            if (path.isNotEmpty()) proc.lastPage = path;
            lastStateJson = {};   /* new page: always resend state */
            sendState();
        });
}

MusicTheoryToolsEditor::MusicTheoryToolsEditor (MusicTheoryToolsProcessor& p)
    : AudioProcessorEditor (&p), proc (p), browser (makeOptions())
{
    addAndMakeVisible (browser);
    setResizable (true, true);
    setResizeLimits (820, 560, 2600, 1800);
    setSize (1180, 780);
    browser.goToURL (juce::WebBrowserComponent::getResourceProviderRoot() + proc.lastPage);
    startTimerHz (5);
}

MusicTheoryToolsEditor::~MusicTheoryToolsEditor()
{
    stopTimer();
}

void MusicTheoryToolsEditor::resized()
{
    browser.setBounds (getLocalBounds());
}

void MusicTheoryToolsEditor::sendState()
{
    const auto state = proc.getUIState();
    const auto json = juce::JSON::toString (state, true);
    if (json == lastStateJson) return;
    lastStateJson = json;
    browser.emitEventIfBrowserIsVisible ("state", state);
}

/* keeps the top bar in sync when the host changes or automates the parameters */
void MusicTheoryToolsEditor::timerCallback()
{
    sendState();
}
