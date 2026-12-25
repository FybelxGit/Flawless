#include "Processor.h"
#ifndef FL_NO_EDITOR
 #include "Editor.h"
#endif
namespace fl
{
using namespace juce;
static AudioProcessorValueTreeState::ParameterLayout layout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> p; static const float start[kKeys] { 45, 55, 12, 0, 50, 75, 15, 5, 25, 50, 50 }; for (int k = 0; k < kKeys; ++k) p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { partId[k], 1 }, partName[k], NormalisableRange<float> (0, 100), start[k], AudioParameterFloatAttributes().withStringFromValueFunction ([k] (float v, int) { return partText (k, v * .01f); })));
    auto list = [&] (const char* i, const char* n, const StringArray& c, int d) { p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { i, 1 }, n, c, d)); }; auto sw = [&] (const char* i, const char* n) { p.push_back (std::make_unique<AudioParameterBool> (ParameterID { i, 1 }, n, false)); };
    list ("mode", "Mode", { "Slice", "One Shot" }, 0); p.push_back (std::make_unique<AudioParameterInt> (ParameterID { "slice", 1 }, "Slice", 1, kMost, 1)); sw ("tone", "Tone"); sw ("play", "Play loop"); sw ("hold", "Hold"); list ("order", "Order", { "Straight", "Backward", "Shuffled" }, 0); list ("bars", "Loop length", { "Auto", "1/2 bar", "1 bar", "2 bars", "4 bars", "8 bars" }, 0); p.push_back (std::make_unique<AudioParameterInt> (ParameterID { "seed", 1 }, "Shuffle", 1, 999, 1));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "volume", 1 }, "Volume", NormalisableRange<float> (0, 100), 70.0f, AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)); }))); return { p.begin(), p.end() };
}
Processor::Processor() : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "FLAWLESS", layout())
{
    for (int k = 0; k < kKeys; ++k) pp[(size_t) k] = apvts.getRawParameterValue (partId[k]); auto g = [&] (const char* i) { return apvts.getRawParameterValue (i); }; oneShot = g ("mode"); slice = g ("slice"); tone = g ("tone"); play = g ("play"); hold = g ("hold"); order = g ("order"); bars = g ("bars"); seed = g ("seed"); volume = g ("volume"); choose (0);
}
Settings Processor::settings() const
{
    Settings s; for (size_t k = 0; k < kKeys; ++k) { s.all[k] = pp[k]->load() * .01f; for (size_t i = 0; i < kMost; ++i) s.own[i][k] = own[i][k].load(); } s.oneShot = *oneShot > .5f; s.slice = roundToInt (slice->load()) - 1; s.tone = *tone > .5f; s.play = *play > .5f; s.hold = *hold > .5f; s.order = roundToInt (order->load()); s.bars = roundToInt (bars->load()); s.seed = (unsigned) roundToInt (seed->load()); s.volume = *volume * .01f; return s;
}
void Processor::prepareToPlay (double r, int n) { engine.prepare (r, n); }
void Processor::processBlock (AudioBuffer<float>& b, MidiBuffer& m)
{
    ScopedNoDenormals nd; const int n = b.getNumSamples(); b.clear(); if (n == 0 || b.getNumChannels() < 2) return; Clock c; if (auto* ph = getPlayHead()) if (const auto q = ph->getPosition()) { c.playing = q->getIsPlaying(); if (const auto x = q->getBpm(); x && *x > 1) c.bpm = *x; if (const auto x = q->getPpqPosition()) { c.beats = *x; c.known = true; } } bpm = c.bpm; engine.process (b.getWritePointer (0), b.getWritePointer (1), n, settings(), c, m); m.clear();
}
void Processor::set (const String& i, float v) { if (auto* q = apvts.getParameter (i)) { const float n = q->convertTo0to1 (v); if (std::abs (q->getValue() - n) > 1e-7f) q->setValueNotifyingHost (n); } }
// ---------------------------------------------------------------- sounds
/** One file is cut into slices, of several each becomes one. The parts stay as they are, so the new sample goes through the same machine at once. */
String Processor::openSounds (const Array<File>& f) { if (f.isEmpty()) return "Nothing to open."; if (way == kBySample) way = kTransients; const auto e = f.size() == 1 ? engine.open (f[0], way) : engine.openAll (f); if (e.isEmpty()) { if (f.size() > 1) way = kBySample; missing = {}; past.clear(); set ("slice", 1); } return e; }
void Processor::eject() { set ("play", 0); engine.hush(); engine.take (nullptr); missing = {}; way = kTransients; past.clear(); }
void Processor::clearOwn (int k) { for (auto& v : own[(size_t) k]) v = 0; } bool Processor::isOwn (int k) const { for (auto& v : own[(size_t) k]) if (std::abs (v.load()) > .004f) return true; return false; }
File Processor::bounce()
{
    auto x = engine.sound(); if (! x) return {}; const auto s = settings(); const auto b = Engine::bounce (x, s, 48000, bpm, ! s.oneShot); auto d = Engine::shelf().getChildFile ("Loops"); d.createDirectory(); auto f = d.getNonexistentChildFile (File::createLegalFileName (x->name + (s.oneShot ? " one shot" : " " + String (roundToInt (bpm)) + " bpm")), ".wav"); auto o = f.createOutputStream(); if (! o) return {}; WavAudioFormat w; std::unique_ptr<AudioFormatWriter> q (w.createWriterFor (o.release(), 48000, 2, 24, {}, 0)); if (! q || ! q->writeFromAudioSampleBuffer (b, 0, b.getNumSamples())) return {}; return f;
}
// ---------------------------------------------------------------- new combinations
void Processor::remember() { Past p; for (size_t k = 0; k < kKeys; ++k) { p.all[k] = pp[k]->load(); for (size_t i = 0; i < kMost; ++i) p.own[i][k] = own[i][k].load(); } p.seed = roundToInt (seed->load()); p.order = roundToInt (order->load()); past.push_back (p); if (past.size() > 64) past.erase (past.begin()); }
bool Processor::undo() { if (past.empty()) return false; const auto p = past.back(); past.pop_back(); for (size_t k = 0; k < kKeys; ++k) { set (partId[k], p.all[k]); for (size_t i = 0; i < kMost; ++i) own[i][k] = p.own[i][k]; } set ("seed", (float) p.seed); set ("order", (float) p.order); return true; }
/** Moves the parts of one slice. The further a part may go, the more of the character it carries; the tuning only takes steps that stay in the chord. */
void Processor::vary (Random& r, int k, float amount)
{
    static const float reach[kKeys] { .42f, .32f, .38f, .40f, 0, .45f, .35f, .0f, .22f, .5f, .42f }; auto& o = own[(size_t) k]; for (int i = 0; i < kKeys; ++i)
    {
        if (locked[(size_t) i]) continue; const float base = pp[(size_t) i]->load() * .01f; float v = 0; if (i == kPitch) { static const int st[] { 0, 0, 0, 0, 7, 12, -12, -5, 12, 5 }; v = (float) st[r.nextInt (10)] / 48 * (r.nextFloat() < amount ? 1.0f : 0.0f); } else if (i == kFlaw) v = r.nextFloat() < .4f ? r.nextFloat() * .55f * amount : 0; else if (i == kDrift) v = r.nextFloat() < .3f * amount ? -base : r.nextFloat() < .25f * amount ? (r.nextFloat() - .5f) * .3f : 0; else if (i == kFilter) v = r.nextFloat() < .35f ? (r.nextFloat() - .6f) * .7f * amount : 0; else v = (r.nextFloat() + r.nextFloat() - 1) * 1.6f * reach[i] * amount; o[(size_t) i] = jlimit (0.0f, 1.0f, base + v) - base;
    }
}
void Processor::build (int k) { remember(); if (k >= 0) vary (rnd, k, 1); else { for (int i = 0; i < kMost; ++i) vary (rnd, i, .85f); if (roundToInt (order->load()) == 2) set ("seed", (float) (1 + rnd.nextInt (999))); } }
void Processor::shuffle() { remember(); set ("order", 2); set ("seed", (float) (1 + rnd.nextInt (999))); }
// ---------------------------------------------------------------- presets: a set of parts and one way to vary it. A sound of your own stays where it is.
const std::vector<Preset>& factory()
{
    static const std::vector<Preset> v {
        { "First shift", "Loops", "size=62 density=62 spray=8 shape=72 space=26 volume=78 vary=35:4" },
        { "Conveyor", "Loops", "size=66 density=70 spray=0 shape=70 space=10 order=2 seed=14 volume=87 vary=30:9" },
        { "Loose screws", "Loops", "size=44 density=68 spray=14 flaw=32 shape=36 space=22 order=2 seed=77 volume=87 vary=70:21" },
        { "Night shift", "Loops", "size=58 density=48 spray=26 flaw=12 pitch=25 shape=80 space=52 filter=34 order=2 seed=31 release=45 volume=81 vary=45:2" },
        { "Quality control", "Loops", "size=48 density=66 spray=10 shape=66 space=30 order=1 volume=83 vary=55:12" },
        { "Spare parts", "Loops", "size=36 density=52 spray=30 flaw=22 shape=52 space=46 order=2 seed=205 volume=96 vary=75:6" },
        { "Rust and air", "Loops", "size=70 density=50 spray=36 flaw=16 shape=84 space=48 order=2 seed=9 volume=81 vary=60:15" },
        { "Assembly pad", "Pads", "mode=1 size=78 density=58 spray=44 shape=100 space=64 attack=62 release=72 drift=6 volume=74 vary=0" },
        { "Glass roof", "Pads", "mode=1 size=84 density=56 spray=62 shape=100 space=76 attack=70 release=78 drift=8 volume=75 vary=0" },
        { "Frozen shift", "Pads", "mode=1 size=74 density=62 spray=22 shape=100 space=70 attack=58 release=74 drift=0 filter=38 volume=78 vary=0" },
        { "Choir of machines", "Pads", "mode=1 size=66 density=68 spray=30 flaw=10 pitch=25 shape=94 space=58 attack=56 release=66 drift=12 filter=44 volume=90 vary=0" },
        { "Soldering iron", "Leads", "mode=1 tone=1 size=26 spray=4 shape=78 space=34 attack=8 release=38 drift=4 volume=76 vary=0" },
        { "Polished steel", "Leads", "mode=1 tone=1 size=48 spray=10 shape=88 space=44 attack=12 release=46 drift=10 volume=75 vary=0" },
        { "Bent copper", "Leads", "mode=1 size=40 density=72 spray=6 flaw=6 shape=62 space=36 attack=4 release=40 drift=30 volume=75 vary=0" },
        { "Freight lift", "Bass", "mode=1 tone=1 pitch=25 size=30 spray=0 shape=80 space=4 attack=4 release=30 drift=2 filter=30 volume=75 vary=0" },
        { "Press hydraulics", "Bass", "mode=1 tone=1 pitch=0 size=14 spray=6 flaw=8 shape=58 space=6 attack=2 release=28 drift=8 filter=36 volume=72 vary=0" },
        { "Dust in the light", "Textures", "mode=1 size=24 density=56 spray=88 flaw=30 pitch=75 shape=60 space=82 attack=50 release=80 drift=14 volume=76 vary=0" },
        { "Out of order", "Textures", "mode=1 size=52 density=44 spray=70 flaw=72 shape=78 space=60 attack=30 release=62 drift=40 volume=76 vary=0" } }; return v;
}
static bool kept (const String& i) { return i == "play" || i == "hold" || i == "bars" || i == "slice"; }
void Processor::choose (int i)
{
    const auto& f = factory()[(size_t) jlimit (0, getNumPrograms() - 1, i)]; StringPairArray v; for (auto& t : StringArray::fromTokens (f.values, " ", "")) v.set (t.upToFirstOccurrenceOf ("=", false, false), t.fromFirstOccurrenceOf ("=", false, false)); for (auto* q : getParameters()) if (auto* r = dynamic_cast<RangedAudioParameter*> (q)) { const auto id = r->getParameterID(); if (kept (id)) continue; const float n = v.containsKey (id) ? r->convertTo0to1 (v[id].getFloatValue()) : r->getDefaultValue(); if (std::abs (r->getValue() - n) > 1e-7f) r->setValueNotifyingHost (n); }
    const auto was = locked; locked = {}; Random r (v["vary"].fromFirstOccurrenceOf (":", false, false).getIntValue()); const float a = v["vary"].upToFirstOccurrenceOf (":", false, false).getFloatValue() * .01f; for (int k = 0; k < kMost; ++k) if (a > 0) vary (r, k, a); else clearOwn (k); locked = was; past.clear(); program = i; name = f.name;
}
File Processor::presetFolder() { return Engine::shelf().getChildFile ("Presets"); } Array<File> Processor::userPresets() const { auto a = presetFolder().findChildFiles (File::findFiles, false, "*.flawless"); a.sort(); return a; }
bool Processor::save (const File& f) { f.getParentDirectory().createDirectory(); auto t = tree(); for (auto* i : { "sound", "cut", "parts" }) t.removeProperty (i, nullptr); if (auto x = t.createXml(); x && x->writeTo (f)) { name = f.getFileNameWithoutExtension(); return true; } return false; }
bool Processor::load (const File& f) { auto x = parseXML (f); if (! x || ! x->hasTagName ("FLAWLESS")) return false; take (ValueTree::fromXml (*x), false); name = f.getFileNameWithoutExtension(); return true; }
void Processor::step (int by) { const auto u = userPresets(); const int n = getNumPrograms(), sum = n + u.size(); int at = program; for (int i = 0; i < u.size(); ++i) if (u[i].getFileNameWithoutExtension() == name) at = n + i; at = ((at + by) % sum + sum) % sum; if (at < n) { program = -1; choose (at); } else load (u[at - n]); }
// ---------------------------------------------------------------- what the song keeps
ValueTree Processor::tree()
{
    auto t = apvts.copyState(); if (auto s = engine.sound()) { t.setProperty ("sound", s->file.getFullPathName(), nullptr); StringArray c; for (int i = 0; i <= s->cut.n; ++i) c.add (String (s->cut.at[(size_t) i])); t.setProperty ("cut", c.joinIntoString (" "), nullptr); if (s->parts.n > 0) { c.clear(); for (int i = 0; i <= s->parts.n; ++i) c.add (String (s->parts.at[(size_t) i])); t.setProperty ("parts", c.joinIntoString (" "), nullptr); } } else if (missing.isNotEmpty()) t.setProperty ("sound", missing, nullptr); StringArray o; for (auto& a : own) for (auto& v : a) o.add (String (roundToInt (v.load() * 10000))); t.setProperty ("own", o.joinIntoString (" "), nullptr); t.setProperty ("way", way, nullptr); String l; for (bool b : locked) l << (b ? "1" : "0"); t.setProperty ("locked", l, nullptr); return t;
}
void Processor::take (const ValueTree& t, bool whole)
{
    for (auto c : t) { const auto i = c["id"].toString(); if (auto* q = apvts.getParameter (i); q && c.hasProperty ("value") && (whole || ! kept (i) || i == "slice")) { const float v = c["value"]; if (std::isfinite (v)) q->setValueNotifyingHost (q->convertTo0to1 (v)); } }
    if (whole)
    {   // a song brings its sample along, a preset never touches the one that is there
        way = jlimit (0, 4, (int) t.getProperty ("way", 0)); const String path = t["sound"].toString(); const auto leaf = path.fromLastOccurrenceOf ("/", false, false).fromLastOccurrenceOf ("\\", false, false); File f = File::isAbsolutePath (path) ? File (path) : File(); if (! f.existsAsFile() && leaf.isNotEmpty()) f = Engine::shelf().getChildFile ("Sounds").getChildFile (leaf); missing = {};
        if (f.existsAsFile() && engine.open (f, way == kBySample ? kTransients : way).isEmpty())
        {
            const int size = engine.sound()->b.getNumSamples(); auto read = [&] (const char* what, Cut& k) { const auto c = StringArray::fromTokens (t[what].toString(), " ", ""); k.n = jlimit (0, kMost, c.size() - 1); for (int i = 0; i <= k.n; ++i) { k.at[(size_t) i] = c[i].getIntValue(); if (k.at[(size_t) i] > size || k.at[(size_t) i] < 0 || (i && k.at[(size_t) i] <= k.at[(size_t) i - 1])) return false; } return k.n > 0; }; Cut a, b; if (read ("parts", b)) engine.setParts (b); else if (way == kBySample) way = kTransients; if (read ("cut", a)) engine.setCut (a);
        }
        else { engine.take (nullptr); way = kTransients; if (leaf.isNotEmpty() && ! path.startsWith ("factory:")) missing = path; }
    }
    const auto o = StringArray::fromTokens (t["own"].toString(), " ", ""); for (int i = 0; i < kMost * kKeys; ++i) own[(size_t) (i / kKeys)][(size_t) (i % kKeys)] = jlimit (-1.0f, 1.0f, o.size() == kMost * kKeys ? (float) o[i].getIntValue() * .0001f : 0.0f); const auto l = t["locked"].toString(); for (int i = 0; i < kKeys; ++i) locked[(size_t) i] = l[i] == '1'; past.clear();
}
void Processor::getStateInformation (MemoryBlock& m) { auto t = tree(); t.setProperty ("size", width, nullptr); t.setProperty ("name", name, nullptr); t.setProperty ("program", program, nullptr); MemoryOutputStream o (m, false); t.writeToStream (o); }
void Processor::setStateInformation (const void* d, int n) { const auto t = ValueTree::readFromData (d, (size_t) n); if (! t.isValid() || ! t.hasType ("FLAWLESS")) return; take (t, true); width = jlimit (720, 2880, (int) t.getProperty ("size", 1200)); program = jlimit (0, getNumPrograms() - 1, (int) t.getProperty ("program", 0)); name = t.getProperty ("name", factory()[(size_t) program].name).toString(); }
#ifndef FL_NO_EDITOR
AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
#else
AudioProcessorEditor* Processor::createEditor() { return nullptr; }
#endif
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new fl::Processor(); }
