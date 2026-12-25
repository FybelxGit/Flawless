// The hall and its moving parts. All of them are photographs of one 3D scene: the empty stage twice (from afar and close up), and every part of
// the machine in every position it can take. They lie in one file (tools/pack.py), are opened when they are needed and kept at the size of the window.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <map>
namespace fl
{
enum Show { kDrum, kRing, kCutter, kWasher, kIris, kSpring, kTurbine, kScale, kLens, kBowl, kShows };      // the parts from left to right; drawn from right to left
class Pictures
{
public:
    Pictures(); struct Item { juce::Image image; int x = 0, y = 0; };      // x, y: where it belongs, in pixels of the current size
    Item part (int view, int which, int frame); Item slice (int index, bool hot); const juce::Image& plate (int view); int frames (int view, int which) const; juce::Point<float> centre (int view, int which) const; juce::Rectangle<float> sliceBox (int index) const;
    void scale (float s); float scale() const { return now; } bool ahead (int view, double ms); bool complete() const { return index.size() > 235; } int size() const { return (int) index.size(); } size_t held() const { return bytes; }
private:
    struct Entry { int x, y, w, h, at, len, alphaAt, alphaLen; }; Item get (const juce::String& key); juce::Image open (const Entry&); std::map<juce::String, Entry> index; std::map<juce::String, Item> cache; std::map<juce::String, std::vector<float>> places; juce::StringArray todo[2]; juce::Image plates[2]; const char* data = nullptr; float now = 0; size_t bytes = 0;
};
}
