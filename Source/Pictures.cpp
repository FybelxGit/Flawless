#include "Pictures.h"
#include "FlawlessData.h"
namespace fl
{
using namespace juce; static const char* const what[kShows] { "drum", "o1", "cutter", "washer", "iris", "spring", "turbine", "scale", "lens", "bowl" };
Pictures::Pictures()
{
    // the file: eight characters with the length of the table, the table, the pictures
    data = FlawlessData::hall_pack; const int head = String (CharPointer_ASCII (data), 8).getIntValue(); const auto t = JSON::parse (String::fromUTF8 (data + 8, head)); data += 8 + head;
    if (auto* o = t["frames"].getDynamicObject()) for (auto& q : o->getProperties()) { auto& a = *q.value.getArray(); index[q.name.toString()] = { a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7] }; } if (auto* o = t["places"].getDynamicObject()) for (auto& q : o->getProperties()) { std::vector<float> v; for (auto& x : *q.value.getArray()) v.push_back ((float) (double) x); places[q.name.toString()] = v; }
    for (auto& e : index) { if (e.first.startsWith ("w_") || e.first.startsWith ("s")) todo[0].add (e.first); else if (e.first.startsWith ("c_")) todo[1].add (e.first); }
}
Image Pictures::open (const Entry& e)
{
    const int x0 = roundToInt ((float) e.x * now / 2), y0 = roundToInt ((float) e.y * now / 2), W = jmax (1, roundToInt ((float) (e.x + e.w) * now / 2) - x0), H = jmax (1, roundToInt ((float) (e.y + e.h) * now / 2) - y0); auto c = ImageFileFormat::loadFrom (data + e.at, (size_t) e.len); if (! c.isValid()) return {}; if (c.getWidth() != W || c.getHeight() != H) c = c.rescaled (W, H, now < 1.4f ? Graphics::highResamplingQuality : Graphics::mediumResamplingQuality);
    if (e.alphaLen == 0) return c.convertedToFormat (Image::RGB); auto a = ImageFileFormat::loadFrom (data + e.alphaAt, (size_t) e.alphaLen); if (! a.isValid()) return {}; if (a.getWidth() != W || a.getHeight() != H) a = a.rescaled (W, H, Graphics::mediumResamplingQuality); a = a.convertedToFormat (Image::RGB); c = c.convertedToFormat (Image::RGB); Image r (Image::ARGB, W, H, false); const Image::BitmapData p (c, Image::BitmapData::readOnly), q (a, Image::BitmapData::readOnly); Image::BitmapData o (r, Image::BitmapData::writeOnly);
    for (int y = 0; y < H; ++y) { const uint8* s = p.getLinePointer (y); const uint8* m = q.getLinePointer (y); auto* d = o.getLinePointer (y); for (int x = 0; x < W; ++x) { const auto* z = (const PixelRGB*) (s + x * p.pixelStride); int v = ((const PixelRGB*) (m + x * q.pixelStride))->getGreen(); v = v < 6 ? 0 : v > 249 ? 255 : v; auto* out = (PixelARGB*) (d + x * o.pixelStride); out->setARGB ((uint8) v, z->getRed(), z->getGreen(), z->getBlue()); out->premultiply(); } } return r;
}
Pictures::Item Pictures::get (const String& k) { if (const auto c = cache.find (k); c != cache.end()) return c->second; const auto i = index.find (k); if (i == index.end()) return {}; Item t; t.x = roundToInt ((float) i->second.x * now / 2); t.y = roundToInt ((float) i->second.y * now / 2); t.image = open (i->second); bytes += (size_t) t.image.getWidth() * (size_t) t.image.getHeight() * 4; cache[k] = t; return t; }
Pictures::Item Pictures::part (int v, int w, int f) { const int n = jmax (1, frames (v, w)); return get (String (v ? "c_" : "w_") + what[w] + "_" + String (((f % n) + n) % n)); } Pictures::Item Pictures::slice (int i, bool hot) { return get ("s" + String (i) + (hot ? "_1" : "_0")); }
int Pictures::frames (int v, int w) const { const auto i = places.find (String (v ? "c_" : "w_") + what[w]); return i == places.end() ? 0 : roundToInt (i->second[2]); } Point<float> Pictures::centre (int v, int w) const { const auto i = places.find (String (v ? "c_" : "w_") + what[w]); return i == places.end() ? Point<float>() : Point<float> (i->second[0], i->second[1]); }
Rectangle<float> Pictures::sliceBox (int k) const { const auto i = index.find ("s" + String (k) + "_0"); return i == index.end() ? Rectangle<float>() : Rectangle<float> ((float) i->second.x, (float) i->second.y, (float) i->second.w, (float) i->second.h) * .5f; }
const Image& Pictures::plate (int v) { auto& p = plates[v]; if (! p.isValid()) if (const auto i = index.find (v ? "plate_c" : "plate_w"); i != index.end()) p = open (i->second); return p; }
void Pictures::scale (float s) { if (std::abs (s - now) < .001f) return; now = s; cache.clear(); bytes = 0; plates[0] = plates[1] = {}; }
/** opens a few pictures before they are needed; false when there is nothing left to do */
bool Pictures::ahead (int v, double ms) { if (now <= 0) return false; const double end = Time::getMillisecondCounterHiRes() + ms; for (auto& k : todo[v]) if (cache.find (k) == cache.end()) { get (k); if (Time::getMillisecondCounterHiRes() > end) return true; } return false; }
}
