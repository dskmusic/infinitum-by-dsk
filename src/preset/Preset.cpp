#include "Preset.h"
#include "../PluginProcessor.h"
#include "../Lang.h"

namespace gx
{
const juce::StringArray& categories()
{
    static const juce::StringArray c { "Cinematic", "Ambient", "Meditation", "Dark", "Sci-Fi", "Ethereal", "Oceanic", "Nostalgia", "Epic", "Forest", "Desert", "Sleep", "Fairytale", "Film Score" };
    return c;
}
const juce::StringArray& subcategories (const juce::String& cat)
{
    static const std::map<juce::String, juce::StringArray> m {
        { "Cinematic", { "Epic", "Wonder", "Tension", "Neo-Noir", "Derelict" } },
        { "Ambient", { "Drift", "Glow", "Haze" } },
        { "Meditation", { "Calm", "Breath", "Healing" } },
        { "Dark", { "Abyss", "Ritual", "Night" } },
        { "Sci-Fi", { "Deep Space", "Machine", "Alien" } },
        { "Ethereal", { "Angelic", "Celestial", "Dreamland" } },
        { "Oceanic", { "Shoreline", "Deep Blue", "Tidal" } },
        { "Nostalgia", { "Lo-Fi Memory", "Tape Dream", "Golden Hour" } },
        { "Epic", { "Trailer", "Heroes", "Battlefield" } },
        { "Forest", { "Ancient Woods", "Morning Dew", "Fireflies" } },
        { "Desert", { "Dunes", "Mirage", "Caravan" } },
        { "Sleep", { "Deep Sleep", "Lullaby", "Night Rain" } },
        { "Fairytale", { "Music Box", "Enchanted", "Once Upon" } },
        { "Film Score", { "Main Theme", "Heartfelt", "Adventure" } },
    };
    static const juce::StringArray none;
    auto it = m.find (cat);
    return it == m.end() ? none : it->second;
}
juce::String categoryLabel (const juce::String& c)
{
    if (c == "Cinematic") return L ("Cine", "Cinematic");
    if (c == "Meditation") return L ("Meditación", "Meditation");
    if (c == "Dark") return L ("Oscuro", "Dark");
    if (c == "Ethereal") return L ("Etéreo", "Ethereal");
    if (c == "Oceanic") return L ("Océano", "Oceanic");
    if (c == "Epic") return L ("Épico", "Epic");
    if (c == "Forest") return L ("Bosque", "Forest");
    if (c == "Fairytale") return L ("Cuento", "Fairytale");
    if (c == "Film Score") return L ("Banda sonora", "Film Score");
    if (c == "Desert") return L ("Desierto", "Desert");
    if (c == "Sleep") return L ("Dormir", "Sleep");
    return c;
}
const juce::StringArray& characterTags()
{
    static const juce::StringArray t { "Dark", "Bright", "Warm", "Cold", "Evolving", "Static", "Airy", "Shimmering", "Granular",
                                       "Windy", "Sparkling", "Deep", "Calm", "Tense", "Wide", "Lush", "Frozen", "432 Hz",
                                       "Analog", "Noir", "Haunted", "Ocean", "Vinyl", "Choir", "Nostalgic" };
    return t;
}

Preset::Preset()
{
    for (auto& d : paramDefs()) params.push_back (d.def);
    meta.uuid = juce::Uuid().toString();
    meta.created = meta.modified = juce::Time::getCurrentTime();
}

juce::var Preset::toVar (bool includeMeta) const
{
    auto* root = new juce::DynamicObject();
    root->setProperty ("format", "infinitum");
    root->setProperty ("version", kPresetFormatVersion);
    root->setProperty ("app", INFINITUM_VERSION);
    if (includeMeta)
    {
        auto* m = new juce::DynamicObject();
        m->setProperty ("uuid", meta.uuid);
        m->setProperty ("name", meta.name);
        m->setProperty ("category", meta.category);
        m->setProperty ("subcategory", meta.subcategory);
        m->setProperty ("author", meta.author);
        m->setProperty ("notes", meta.notes);
        juce::Array<juce::var> tags;
        for (auto& t : meta.tags) tags.add (t);
        m->setProperty ("tags", tags);
        m->setProperty ("favorite", meta.favorite);
        m->setProperty ("rating", meta.rating);
        m->setProperty ("created", meta.created.toISO8601 (true));
        m->setProperty ("modified", meta.modified.toISO8601 (true));
        root->setProperty ("meta", juce::var (m));
    }
    const auto& defs = paramDefs();
    auto* prm = new juce::DynamicObject();
    for (size_t i = 0; i < defs.size(); ++i)
        prm->setProperty (defs[i].id, defs[i].kind == pkFloat ? juce::var (params[i]) : juce::var ((int) std::lround (params[i])));
    root->setProperty ("params", juce::var (prm));
    return juce::var (root);
}

Preset Preset::fromVar (const juce::var& v)
{
    Preset p;
    if (auto* m = v.getProperty ("meta", {}).getDynamicObject())
    {
        p.meta.uuid = m->getProperty ("uuid").toString();
        if (p.meta.uuid.isEmpty()) p.meta.uuid = juce::Uuid().toString();
        p.meta.name = m->getProperty ("name").toString();
        p.meta.category = m->getProperty ("category").toString();
        p.meta.subcategory = m->getProperty ("subcategory").toString();
        p.meta.author = m->getProperty ("author").toString();
        p.meta.notes = m->getProperty ("notes").toString();
        if (auto* t = m->getProperty ("tags").getArray()) for (auto& x : *t) p.meta.tags.add (x.toString());
        p.meta.favorite = (bool) m->getProperty ("favorite");
        p.meta.rating = (int) m->getProperty ("rating");
        p.meta.created = juce::Time::fromISO8601 (m->getProperty ("created").toString());
        p.meta.modified = juce::Time::fromISO8601 (m->getProperty ("modified").toString());
    }
    const auto& defs = paramDefs();
    if (auto* prm = v.getProperty ("params", {}).getDynamicObject())
        for (auto& nv : prm->getProperties())
        {
            const int i = paramIndex (nv.name.toString());
            if (i >= 0) p.params[(size_t) i] = defs[(size_t) i].range.snapToLegalValue ((float) (double) nv.value);
        }
    return p;
}

juce::String Preset::toJson() const { return juce::JSON::toString (toVar(), false); }

bool Preset::fromJson (const juce::String& json, Preset& out)
{
    juce::var v;
    if (juce::JSON::parse (json, v).failed() || v.getProperty ("format", "").toString() != "infinitum") return false;
    out = fromVar (v);
    return true;
}

bool Preset::saveTo (const juce::File& f) const
{
    f.getParentDirectory().createDirectory();
    juce::TemporaryFile tmp (f);
    if (! tmp.getFile().replaceWithText (toJson())) return false;
    return tmp.overwriteTargetFileWithTemporary();
}

bool Preset::loadFrom (const juce::File& f, Preset& out)
{
    if (! f.existsAsFile() || f.getSize() > 8 * 1024 * 1024) return false;
    if (! fromJson (f.loadFileAsString(), out)) return false;
    out.meta.file = f;
    return true;
}

Preset Preset::capture (InfinitumProcessor& proc)
{
    Preset p;
    for (int i = 0; i < P::numParams; ++i) p.params[(size_t) i] = proc.getParam (i);
    p.meta = proc.currentMeta;
    return p;
}

void Preset::applyTo (InfinitumProcessor& proc) const
{
    proc.beginPresetSwitch();
    for (int i = 0; i < P::numParams; ++i) proc.setParamPlain (i, params[(size_t) i]);
    proc.currentMeta = meta;
    proc.syncProgramFromMeta();
}

float Preset::similarity (const Preset& o) const
{
    const auto& defs = paramDefs();
    double diff = 0; int n = 0;
    for (size_t i = 0; i < defs.size(); ++i)
    {
        if (i == (size_t) P::seed || i == (size_t) P::master) continue;
        const float a = defs[i].range.convertTo0to1 (params[i]), b = defs[i].range.convertTo0to1 (o.params[i]);
        diff += std::abs (a - b) * (defs[i].kind == pkChoice || defs[i].kind == pkBool ? 2.0 : 1.0);
        ++n;
    }
    return (float) juce::jlimit (0.0, 1.0, 1.0 - 8.0 * diff / juce::jmax (1, n));
}
}
