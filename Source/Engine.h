// The sound of Flawless. A sound is cut into slices. Every note takes one of them and builds it anew out of grains: short windows of the
// original, thrown out one after the other. What a grain looks like is decided by seven parts (kParts), each slice has its own set of them.
#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <array>
#include <atomic>
namespace fl
{
constexpr int kMost = 16, kFirst = 36, kKeys = 11; enum Part { kSize, kDensity, kSpray, kFlaw, kPitch, kShape, kSpace, kAttack, kRelease, kDrift, kFilter }; extern const char* const partName[kKeys]; extern const char* const partId[kKeys];
/** one set of parts, everything 0..1 */
using Set = std::array<float, kKeys>;
float grainMs (float v); float grainRate (float v); float semitones (float v); float attackMs (float v); float releaseMs (float v); float driftOf (float v); juce::String partText (int part, float v);
struct Cut { std::array<int, kMost + 1> at {}; int n = 0; };                     // the borders of the slices, in samples
struct Sound : juce::ReferenceCountedObject { using Ptr = juce::ReferenceCountedObjectPtr<Sound>; juce::AudioBuffer<float> b; double rate = 48000; float root = 60; juce::File file; juce::String name; Cut cut, parts; bool even() const { return parts.n > 1 && parts.n == cut.n && parts.at == cut.at; }      /* single samples: the loop sets them on eighths instead of one behind the other */ std::array<float, kMost> roots {}, loud {}; std::array<int, 512> peak {}; };
/** what the host can move, plus what every slice adds to it */
struct Settings { Set all {}; std::array<Set, kMost> own {}; bool oneShot = false, tone = false, play = false, hold = false; int slice = 0, bars = 0, order = 0; unsigned seed = 1; float volume = .7f; };
Set mixed (const Settings&, int slice);
struct Clock { bool playing = false, known = false; double beats = 0, bpm = 120; };
struct Live { std::atomic<float> loud { 0 }, where { 0 }, grains { 0 }; std::array<std::atomic<int>, kMost> hits {}; std::atomic<int> last { -1 }, voices { 0 }, step { -1 }; std::array<std::atomic<float>, 32> dots {}; std::atomic<int> dot { 0 }; };
enum Way { kTransients, kFour, kEight, kSixteen, kBySample };      // the last one: several samples were dropped, each of them is a slice
class Engine
{
public:
    Engine(); ~Engine(); void prepare (double rate, int block); void process (float* l, float* r, int n, const Settings&, const Clock&, const juce::MidiBuffer&); void hush() { quiet = true; }
    juce::String open (const juce::File&, int way); juce::String openAll (const juce::Array<juce::File>&); void take (Sound::Ptr); Sound::Ptr sound() const { const juce::SpinLock::ScopedLockType sl (lock); return mine; }
    static Sound::Ptr make (juce::AudioBuffer<float>, double rate, const juce::String& name, int way); static Cut cut (const juce::AudioBuffer<float>&, double rate, int way); void recut (int way); void moveCut (int border, int sample); void setCut (const Cut&); void setParts (const Cut&);
    static float pitchOf (const juce::AudioBuffer<float>&, double rate, int from, int to); static juce::File shelf(); static double bars (const Sound&, double bpm, int wanted);
    static juce::AudioBuffer<float> bounce (Sound::Ptr, Settings, double rate, double bpm, bool loop);      // a loop that closes on itself, or one long note
    static int orderAt (const Settings&, int step, int n);
    void press (int note, bool down) { ui[(size_t) (uiAt++ & 63)] = note | (down ? 256 : 0) | 512; } Live live;
private:
    struct Voice; struct Grain; struct Room; struct Tables; struct Rng { unsigned s = 1; float operator()() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s & 0xffffff) / 16777216.0f; } } rng;
    void note (int n, float vel, bool on, const Settings&, int delay = 0, int seq = -1); void begin (int slice, int key, float vel, float semis, int id, const Settings&, int delay, double len); void letGo (int id); void spawn (Voice&, const Set&, const Settings&, int offset);
    double sr = 48000; std::unique_ptr<Voice[]> voices; std::unique_ptr<Grain[]> grains; std::unique_ptr<Room> room; const Tables* tables; Sound::Ptr mine, now; mutable juce::SpinLock lock; juce::ReferenceCountedArray<Sound> bin;
    std::array<std::atomic<int>, 64> ui {}; std::atomic<int> uiAt { 0 }; int uiRead = 0; std::atomic<bool> quiet { false }; int stamp = 0, lastStep = -1; double own = 0; bool ran = false, held = false; float gain = .5f; std::vector<float> dry[2], wet[2], out[2]; const Sound* was = nullptr;
};

}
