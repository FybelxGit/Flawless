#pragma once
#include "Pictures.h"
#include "Processor.h"
namespace fl
{
constexpr float kW = 1440, kH = 900; juce::String keyName (int midi);
struct Skin : juce::LookAndFeel_V4 { Skin(); juce::Font getPopupMenuFont() override { return juce::Font (juce::FontOptions (face)).withPointHeight (14.5f); } juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override { return face; } juce::Typeface::Ptr face; };
class Editor : public juce::AudioProcessorEditor, public juce::TooltipClient, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    enum Key { kNone, kPart, kSlice = kPart + kKeys, kWave = kSlice + kMost, kCutMark, kPrev, kPreset, kNext, kSound, kToOne, kToSlice, kBuild, kBack, kPlay, kDrag, kVolume, kWay, kOrder, kBars, kHold, kTone, kSlicePrev, kSliceNext, kDrumHit, kEnd };
    explicit Editor (Processor&); ~Editor() override; void paint (juce::Graphics&) override; void resized() override; void step (float dt); juce::String getTooltip() override; bool isInterestedInFileDrag (const juce::StringArray&) override; void fileDragEnter (const juce::StringArray&, int, int) override { dropping = true; repaint(); } void fileDragExit (const juce::StringArray&) override { dropping = false; repaint(); } void filesDropped (const juce::StringArray&, int, int) override; bool keyPressed (const juce::KeyPress&) override;
    void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { over = kNone; repaint(); } void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    juce::Rectangle<float> box (int key) const; bool close() const { return view > .5f; } void go (bool inside); float zoomed() const { return view; } bool running = true; std::function<int (const juce::PopupMenu&)> answer; Pictures& pictures() { return *pics; } juce::String message; float cutX (int border) const; void load (const juce::File&); std::function<void (const juce::File&)> handOut;
private:
    void timerCallback() override; juce::Font font (float px, bool bold = false) const; void words (juce::Graphics&, const juce::String&, juce::Rectangle<float>, float px, juce::Colour, juce::Justification = juce::Justification::centredLeft, bool bold = false) const; float wide (const juce::String&, float px, bool bold = false) const;
    void hall (juce::Graphics&, float scale); void inside (juce::Graphics&, float scale); void machine (juce::Graphics&, int view, float scale); void slider (juce::Graphics&, juce::Rectangle<float> track, float v, bool hot, float common = -1); void button (juce::Graphics&, int key, const juce::String&, bool lit); void header (juce::Graphics&); void sliceControls (juce::Graphics&, float a); void oneControls (juce::Graphics&, float a); void rightColumn (juce::Graphics&); void wave (juce::Graphics&, juce::Rectangle<float>, bool whole); void choice (juce::Graphics&, int key, const juce::String& name, const juce::String& value);
    int keyAt (juce::Point<float>) const; void menu (int key); void show (juce::PopupMenu, std::function<void (int)>, juce::Rectangle<float>); float shown (int part) const; void put (int part, float v); juce::RangedAudioParameter* param (int key) const; void press (int note, bool down); void flip (const char* id); int slice() const { return juce::jlimit (0, juce::jmax (0, count() - 1), juce::roundToInt (proc.value ("slice")) - 1); } int count() const { return sound ? sound->cut.n : 0; } void say (const juce::String&); void give();
    Processor& proc; juce::SharedResourcePointer<Pictures> pics; Skin skin; juce::Typeface::Ptr face[2]; std::unique_ptr<juce::Drawable> logo; Sound::Ptr sound; std::unique_ptr<juce::FileChooser> chooser; std::unique_ptr<juce::TooltipWindow> tips;
    float view = 0, goal = 0, scaleNow = 0, loud = 0, drum = 0, cutter = 0, turbine = 0, shut = 0, fly = 0, talk = 0, clock = 0, beat = 0; std::array<float, kKeys> seen {}; std::array<float, kMost> hop {}; std::array<int, kMost> heard {}; std::array<float, 32> glow {}; int dotSeen = 0, cutHeld = 0, noteDown = -1; std::vector<float> fine; int fineSlice = -1; const Sound* fineSound = nullptr; juce::Image from, into; bool dropping = false, moved = false; int over = kNone, held = kNone; juce::Point<float> lastAt, downAt; juce::uint32 lastTick = 0; mutable int overCut = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Editor)
};
}
