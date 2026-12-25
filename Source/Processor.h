#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
namespace fl
{
struct Preset { const char* name; const char* kind; const char* values; }; const std::vector<Preset>& factory();
class Processor : public juce::AudioProcessor
{
public:
    Processor(); void prepareToPlay (double, int) override; void releaseResources() override {} bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override; void processBlockBypassed (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override { b.clear(); }
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return "Flawless"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 8; } void reset() override { engine.hush(); }
    int getNumPrograms() override { return (int) factory().size(); } int getCurrentProgram() override { return program; } void setCurrentProgram (int i) override { if (i != program && i >= 0 && i < getNumPrograms()) choose (i); } const juce::String getProgramName (int i) override { return i >= 0 && i < getNumPrograms() ? factory()[(size_t) i].name : ""; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;
    float value (const juce::String& p) const { return apvts.getRawParameterValue (p)->load(); } void set (const juce::String&, float); Settings settings() const;
    // sounds
    juce::String openSounds (const juce::Array<juce::File>&); juce::String openSound (const juce::File& f) { return openSounds ({ f }); } void eject(); juce::String missing;      // the sample of this song that is not where it was
    int way = kTransients; void recut (int w) { way = w; engine.recut (w); }
    // the parts of one slice: what you see is the common value plus its own share
    float part (int slice, int which) const { return mixed (settings(), slice)[(size_t) which]; } void setPart (int slice, int which, float v) { own[(size_t) slice][(size_t) which] = v - value (partId[which]) * .01f; } void clearOwn (int slice); bool isOwn (int slice) const;
    // new combinations
    void build (int slice); void shuffle(); bool undo(); bool canUndo() const { return ! past.empty(); } void remember(); std::array<bool, kKeys> locked {};
    void choose (int preset); static juce::File presetFolder(); juce::Array<juce::File> userPresets() const; bool save (const juce::File&); bool load (const juce::File&); juce::String presetName() const { return name; } void step (int by);
    juce::File bounce(); double bpm = 120;
    juce::AudioProcessorValueTreeState apvts; Engine engine; int width = 1200; juce::String name; int program = 0; juce::Random rnd;
private:
    struct Past { std::array<float, kKeys> all; std::array<Set, kMost> own; int seed, order; }; std::vector<Past> past; void vary (juce::Random&, int slice, float amount); juce::ValueTree tree(); void take (const juce::ValueTree&, bool whole);
    std::array<std::array<std::atomic<float>, kKeys>, kMost> own {}; std::array<std::atomic<float>*, kKeys> pp; std::atomic<float>*oneShot, *slice, *tone, *play, *hold, *order, *bars, *seed, *volume; JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Processor)
};
}
