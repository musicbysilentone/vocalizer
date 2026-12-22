#pragma once
#include <juce_core/juce_core.h>
#include <array>
#include <atomic>
#include <mutex>

// ------------------------------------------------------------------------------------------------
// Mix fit link between a VOCALIZER on the vocal and a VOCALIZER in "Link" mode on the beat.
//
// All instances of the plugin that a DAW loads into the same process share this registry
// (it is a static inside the plugin binary). The beat instance claims a slot; the vocal instance
// writes its band levels and the Mix fit settings into that slot every block; the beat instance
// reads them and ducks itself. Everything the audio threads touch is atomic; only the name and
// slot ownership use the mutex (message thread).
// ------------------------------------------------------------------------------------------------
namespace nv::link
{
inline constexpr int maxSlots = 32;
inline constexpr int numBands = 10;
inline constexpr float bandCentres[numBands] = { 50.f, 100.f, 200.f, 350.f, 600.f, 1000.f, 1700.f, 2800.f, 4600.f, 8000.f };

// Mix fit bands the user edits: 1..8 bands that split the whole spectrum (1 band = the whole beat)
inline constexpr int maxFit = 8;

struct Slot
{
    std::atomic<int> used { 0 };
    std::atomic<int> id { 0 };            // unique id of the Link (beat) instance
    char name[64] {};                      // guarded by Registry::mutex

    // written by the vocal instance (audio thread)
    std::atomic<double> vocalStamp { 0 }; // Time::getMillisecondCounterHiRes() of the last update
    std::atomic<int> enabled { 0 };
    std::atomic<int> count { 4 };                                // number of bands
    std::array<std::atomic<float>, maxFit - 1> xover {};          // crossover frequencies (Hz)
    std::array<std::atomic<float>, maxFit> vocalLvlDb {};         // vocal level per band (dBFS)
    std::array<std::atomic<float>, maxFit> vocalActDb {};         // relative to the vocal's normal level
    std::array<std::atomic<float>, maxFit> limitDb {};            // max. gain reduction per band
    std::atomic<int> onMask { 0xfe };                             // bit per band: duck this band
    std::atomic<int> muteMask { 0 }, soloMask { 0 };              // listening aids (not saved)
    std::atomic<float> thr { -4.f }, ratio { 2.f }, atk { 80.f }, rel { 400.f };

    // written by the Link instance (audio thread), shown in the vocal's UI
    std::array<std::atomic<float>, maxFit> reductionDb {};        // GR per band
    std::array<std::atomic<float>, maxFit> beatLvlDb {};
    std::array<std::atomic<float>, numBands> beatBandDb {};       // fixed analysis grid (auto-tune)
    std::atomic<double> linkStamp { 0 };
};

struct Info { int id; juce::String name; };

class Registry
{
public:
    static Registry& get()
    {
        static Registry r;
        return r;
    }

    int newInstanceId() { return nextId.fetch_add (1); }

    // returns slot index or -1 if full
    int claim (int instanceId, const juce::String& name)
    {
        std::lock_guard<std::mutex> lock (mutex);
        for (int i = 0; i < maxSlots; ++i)
            if (slots[(size_t) i].used.load() == 0)
            {
                auto& s = slots[(size_t) i];
                s.id.store (instanceId);
                setNameLocked (s, name);
                s.enabled.store (0);
                s.vocalStamp.store (0);
                for (auto& r : s.reductionDb) r.store (0.f);
                s.used.store (1);
                return i;
            }
        return -1;
    }

    void release (int index)
    {
        if (index < 0 || index >= maxSlots) return;
        std::lock_guard<std::mutex> lock (mutex);
        slots[(size_t) index].used.store (0);
        slots[(size_t) index].id.store (0);
        slots[(size_t) index].enabled.store (0);
    }

    void rename (int index, const juce::String& name)
    {
        if (index < 0 || index >= maxSlots) return;
        std::lock_guard<std::mutex> lock (mutex);
        setNameLocked (slots[(size_t) index], name);
    }

    std::vector<Info> list()
    {
        std::lock_guard<std::mutex> lock (mutex);
        std::vector<Info> out;
        for (auto& s : slots)
            if (s.used.load() != 0)
                out.push_back ({ s.id.load(), juce::String::fromUTF8 (s.name) });
        return out;
    }

    int indexOf (int instanceId)
    {
        if (instanceId <= 0) return -1;
        for (int i = 0; i < maxSlots; ++i)
            if (slots[(size_t) i].used.load() != 0 && slots[(size_t) i].id.load() == instanceId)
                return i;
        return -1;
    }

    int indexOfName (const juce::String& name)
    {
        std::lock_guard<std::mutex> lock (mutex);
        for (int i = 0; i < maxSlots; ++i)
            if (slots[(size_t) i].used.load() != 0 && juce::String::fromUTF8 (slots[(size_t) i].name) == name)
                return i;
        return -1;
    }

    Slot& slot (int index) { return slots[(size_t) index]; }

private:
    static void setNameLocked (Slot& s, const juce::String& name)
    {
        std::fill (std::begin (s.name), std::end (s.name), 0);
        name.copyToUTF8 (s.name, sizeof (s.name) - 1);
    }

    std::mutex mutex;
    std::array<Slot, maxSlots> slots;
    std::atomic<int> nextId { 1 };
};
} // namespace nv::link
