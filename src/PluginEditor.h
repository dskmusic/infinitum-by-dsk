#pragma once
#include "PluginProcessor.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include "ui/Pages.h"

namespace gx::ui { class GeneratorPage; }

// On-screen keyboard with optional sticky keys: a clicked key stays held (so chords can be built
// with the mouse, one key at a time) until it is clicked again. Independent of Chord Mode.
class StickyKeyboard : public juce::MidiKeyboardComponent
{
public:
    StickyKeyboard (juce::MidiKeyboardState& s, Orientation o) : juce::MidiKeyboardComponent (s, o), kbdState (s) {}
    bool sticky = false;
    void setSticky (bool on) { sticky = on; if (! on) releaseLatched(); }
    void releaseLatched()
    {
        for (int n = 0; n < 128; ++n)
            if (latched[(size_t) n]) { latched[(size_t) n] = false; if (kbdState.isNoteOn (getMidiChannel(), n)) kbdState.noteOff (getMidiChannel(), n, 0.0f); }
    }
    void mouseUpOnKey (int note, const juce::MouseEvent&) override   // base class has just sent the noteOff
    {
        if (! sticky || note < 0 || note > 127) return;
        if (latched[(size_t) note]) latched[(size_t) note] = false;  // second click: release stands
        else { latched[(size_t) note] = true; kbdState.noteOn (getMidiChannel(), note, 0.8f); }
    }
private:
    juce::MidiKeyboardState& kbdState;
    std::array<bool, 128> latched {};
};

// Library shared by every plugin instance in the process (one index.json writer).
struct LibraryHolder
{
    LibraryHolder();
    gx::Library library;
};

class InfinitumEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, private juce::Timer
{
public:
    explicit InfinitumEditor (InfinitumProcessor&);
    ~InfinitumEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void parentHierarchyChanged() override;
    float initialScale() const;
    bool keyPressed (const juce::KeyPress&) override;

    static constexpr int kDesignW = 1280, kDesignH = 800;
    void showPage (int index);
    void setUiScale (float s);
    void toast (const juce::String& msg);
    void advanceFrames (double dt);   // used by the screenshot tool
    gx::ui::GeneratorPage& generatorPage() { return *generator; }
    void rebuildUi();                 // language switch (also exercised by InfinitumTool screenshot)
    void openFullscreen();
    void closeFullscreen();
    void videoFrame() { stopTimer(); timerCallback(); } // InfinitumTool video: one UI frame on the virtual clock

private:
    void timerCallback() override;
    void refreshAll();
    void toggleAB();
    void buildUi();

    struct Root : public juce::Component
    {
        void paint (juce::Graphics& g) override { g.fillAll (gx::ui::col::bg); }
    };

    InfinitumProcessor& proc;
    gx::ui::LookAndFeel lnf;
    juce::SharedResourcePointer<LibraryHolder> libHolder;
    gx::ui::Settings settings;
    gx::ui::UndoStack undo;
    gx::ui::Context ctx;
    Root root;
    std::unique_ptr<gx::ui::Header> header;
    std::unique_ptr<gx::ui::LandscapePage> landscapePage;
    std::unique_ptr<gx::ui::SoundPage> soundPage;
    std::unique_ptr<gx::ui::GeneratorPage> generator;
    std::unique_ptr<gx::ui::PresetsPage> presets;
    std::unique_ptr<gx::ui::ExportPage> exportPage;
    std::unique_ptr<gx::ui::HelpPage> helpPage;
    std::unique_ptr<gx::ui::SettingsPage> settingsPage;
    std::unique_ptr<gx::ui::AboutOverlay> about;
    std::unique_ptr<gx::ui::FullscreenView> fullscreenView;
    StickyKeyboard keyboard;
    juce::Label toastLabel;
    std::unique_ptr<juce::TooltipWindow> tooltips;
    std::vector<gx::ui::Page*> pages;
    int currentPage = 0;
    gx::ui::FrameSource frames;
    gx::ui::Frame frame;
    double lastTime = 0, toastUntil = 0, undoPollAt = 0, slowTickAt = 0;
    int lastPresetGen = -1;
    std::array<gx::Preset, 2> abSlots;
    std::array<bool, 2> abValid { false, false };
    int abActive = 0;
    bool pendingRebuild = false, sizedInWindow = false;
    juce::ComponentBoundsConstrainer constrainer;
};
