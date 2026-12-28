#include "PluginEditor.h"
#include "BinaryData.h"

using namespace juce;

namespace
{
    String mimeFor (const String& file)
    {
        if (file.endsWith (".html")) return "text/html; charset=utf-8";
        if (file.endsWith (".js"))   return "text/javascript; charset=utf-8";
        if (file.endsWith (".svg"))  return "image/svg+xml; charset=utf-8";
        if (file.endsWith (".png"))  return "image/png";
        if (file.endsWith (".css"))  return "text/css";
        return "application/octet-stream";
    }

    var makeObject (std::initializer_list<std::pair<const char*, var>> props)
    {
        auto* o = new DynamicObject();
        for (auto& p : props) o->setProperty (p.first, p.second);
        return var (o);
    }
}

ChordLensEditor::ChordLensEditor (ChordLensProcessor& p)
    : AudioProcessorEditor (p), proc (p), web (makeOptions())
{
    addAndMakeVisible (web);
    setResizable (true, true);
    setResizeLimits (820, 540, 2600, 1700);
    setSize (1280, 800);
    reloadPage();
    startTimerHz (40);
}

ChordLensEditor::~ChordLensEditor()
{
    stopTimer();
}

void ChordLensEditor::reloadPage()
{
    web.goToURL (WebBrowserComponent::getResourceProviderRoot());
}

void ChordLensEditor::paint (Graphics& g) { g.fillAll (Colour (0xff0d0f12)); }
void ChordLensEditor::resized() { web.setBounds (getLocalBounds()); }

WebBrowserComponent::Options ChordLensEditor::makeOptions()
{
    auto kind = String (CL_MIDI_FX ? "midifx" : "instrument");
    auto o = WebBrowserComponent::Options{}
        .withBackend (WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options (WebBrowserComponent::Options::WinWebView2{}
                                     .withUserDataFolder (ChordLensProcessor::appDataFolder().getChildFile ("WebView2"))
                                     .withBackgroundColour (Colour (0xff0d0f12))
                                     .withStatusBarDisabled())
        .withNativeIntegrationEnabled()
        .withKeepPageLoadedWhenBrowserIsHidden()
        .withResourceProvider ([this] (const String& url) { return getResource (url); })
        .withInitialisationData ("plugin", makeObject ({ { "kind", kind },
                                                         { "host", PluginHostType().getHostDescription() },
                                                         { "version", JucePlugin_VersionString } }))
        .withInitialisationData ("project", proc.projectStore.isEmpty() ? String ("{}") : proc.projectStore)
        .withInitialisationData ("global", proc.loadGlobalStore())
        .withEventListener ("cl", [this] (const var& e) { handleEvent (e); })
        .withNativeFunction ("saveFile", [this] (const Array<var>& a, WebBrowserComponent::NativeFunctionCompletion c) { saveFile (a, std::move (c)); })
        .withNativeFunction ("openURL", [] (const Array<var>& a, WebBrowserComponent::NativeFunctionCompletion c)
        {
            const URL u (a.size() > 0 ? a[0].toString() : String());
            const bool ok = u.getScheme() == "https" && (u.getDomain().endsWith ("github.io") || u.getDomain().endsWith ("github.com"));
            c (ok && u.launchInDefaultBrowser());
        })
        .withNativeFunction ("midiPorts", [] (const Array<var>&, WebBrowserComponent::NativeFunctionCompletion c) { c (ChordLensProcessor::listMidiPorts()); })
        .withNativeFunction ("openFile", [this] (const Array<var>&, WebBrowserComponent::NativeFunctionCompletion c) { openFile (std::move (c)); });
    return o;
}

std::optional<WebBrowserComponent::Resource> ChordLensEditor::getResource (const String& url)
{
    auto path = url.upToFirstOccurrenceOf ("?", false, false);
    auto file = path == "/" || path.isEmpty() ? String ("index.html") : path.fromLastOccurrenceOf ("/", false, false);

    for (int i = 0; i < CLData::namedResourceListSize; ++i)
    {
        if (file != CLData::originalFilenames[i]) continue;
        int size = 0;
        auto* data = CLData::getNamedResource (CLData::namedResourceList[i], size);
        if (data == nullptr) break;
        WebBrowserComponent::Resource r;
        r.data.resize ((size_t) size);
        std::memcpy (r.data.data(), data, (size_t) size);
        r.mimeType = mimeFor (file);
        return r;
    }
    return std::nullopt;
}

void ChordLensEditor::handleEvent (const var& e)
{
    const auto t = e.getProperty ("t", "").toString();
    if (t == "on")
        proc.uiNoteOn ((int) e.getProperty ("n", 60), (float) (double) e.getProperty ("v", 0.8), (int) e.getProperty ("i", 0));
    else if (t == "off")
        proc.uiNoteOff ((int) e.getProperty ("n", 60), (int) e.getProperty ("i", 0));
    else if (t == "alloff")
        proc.uiAllOff();
    else if (t == "set")
    {
        const auto k = e.getProperty ("k", "").toString();
        const auto v = e.getProperty ("v", var());
        if (k == "vol")        proc.setVolumeDb ((float) (double) v);
        else if (k == "verb")  proc.setReverb ((float) (double) v);
        else if (k == "mute")  proc.setMuted ((int) v != 0);
        else if (k == "out")   proc.setOutputMode (v.toString());
        else if (k == "patch") proc.setPatch (v.toString());
        else if (k == "keysport") proc.setKeysPort (v.toString());
    }
    else if (t == "store")
    {
        const auto json = e.getProperty ("json", "{}").toString();
        if (e.getProperty ("which", "").toString() == "project")
        {
            proc.projectStore = json;
            proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
        }
        else
            proc.saveGlobalStore (json);
    }
    else if (t == "prep")
    {
        MemoryOutputStream bytes;
        if (Base64::convertFromBase64 (bytes, e.getProperty ("b64", "").toString()))
        {
            auto folder = ChordLensProcessor::appDataFolder().getChildFile ("Drag");
            folder.createDirectory();
            auto name = File::createLegalFileName (e.getProperty ("name", "ChordLens.mid").toString());
            dragFile = folder.getChildFile (name);
            dragFile.replaceWithData (bytes.getData(), bytes.getDataSize());
        }
    }
    else if (t == "drag")
    {
        if (dragFile.existsAsFile())
            performExternalDragDropOfFiles ({ dragFile.getFullPathName() }, false, this);
    }
}

void ChordLensEditor::saveFile (const Array<var>& args, WebBrowserComponent::NativeFunctionCompletion done)
{
    const auto name = File::createLegalFileName (args.size() > 0 ? args[0].toString() : String ("ChordLens"));
    auto bytes = std::make_shared<MemoryOutputStream>();
    if (args.size() < 2 || ! Base64::convertFromBase64 (*bytes, args[1].toString())) { done ("error"); return; }

    auto start = File::getSpecialLocation (File::userDocumentsDirectory).getChildFile (name);
    chooser = std::make_unique<FileChooser> ("Save " + name, start, "*." + name.fromLastOccurrenceOf (".", false, false));
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
                          [bytes, done] (const FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              if (f == File()) { done ("cancel"); return; }
                              done (f.replaceWithData (bytes->getData(), bytes->getDataSize()) ? "ok" : "error");
                          });
}

void ChordLensEditor::openFile (WebBrowserComponent::NativeFunctionCompletion done)
{
    chooser = std::make_unique<FileChooser> ("Open a MIDI file", File::getSpecialLocation (File::userDocumentsDirectory), "*.mid;*.midi");
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                          [done] (const FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              MemoryBlock mb;
                              if (f == File() || ! f.loadFileAsData (mb)) { done (var()); return; }
                              done (makeObject ({ { "name", f.getFileName() }, { "b64", Base64::toBase64 (mb.getData(), mb.getSize()) } }));
                          });
}

void ChordLensEditor::timerCallback()
{
    hostMidi.clear();
    proc.popHostMidi (hostMidi);
    if (! hostMidi.empty())
    {
        Array<var> list;
        for (auto& m : hostMidi)
            list.add (Array<var> { m[0], m[1], m[2] });
        web.emitEventIfBrowserIsVisible ("midi", makeObject ({ { "e", list } }));
    }

    const auto bpm = proc.getHostBpm();
    const auto playing = proc.isHostPlaying();
    if (std::abs (bpm - lastBpm) > 0.01 || playing != lastPlaying || ++hostTick % 40 == 0)
    {
        lastBpm = bpm; lastPlaying = playing;
        web.emitEventIfBrowserIsVisible ("host", makeObject ({ { "bpm", bpm }, { "playing", playing } }));
    }
}
