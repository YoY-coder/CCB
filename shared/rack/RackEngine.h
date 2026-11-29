#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/FilterProcessor.h"
#include "dsp/DistortionProcessor.h"
#include "dsp/TapeProcessor.h"
#include "dsp/CompProcessor.h"
#include "dsp/CrushProcessor.h"
#include "dsp/NoiseProcessor.h"
#include "dsp/DelayProcessor.h"
#include "dsp/ReverbProcessor.h"
#include "dsp/EqProcessor.h"
#include "dsp/MultibandProcessor.h"
#include "dsp/XyProcessor.h"
#include "util/Randomizer.h"
#include "util/ScopeTap.h"
#include <array>
#include <atomic>
#include <optional>
#include <vector>

namespace ccb
{

/** Les 11 emplacements de la chaine de CCB Rack : 8 modules + 3 utilitaires. */
enum class RackSlot : int
{
    filter = 0, distortion, tape, comp, crush, noise, delay, reverb,   // modules (tranches)
    eq1, eq2, multiband,                                               // utilitaires (pastilles)
    count
};

constexpr int numRackSlots = (int) RackSlot::count;
constexpr int numRackModules = 8;
inline bool isModule (RackSlot s) noexcept { return (int) s < numRackModules; }

using RackOrder = std::array<RackSlot, numRackSlots>;

/** Informations fixes d'un emplacement (nom, cle de sauvegarde, parametres ON / Mix). */
struct RackSlotInfo
{
    const char* key;        // "filter", "eq1"... (sauvegarde : ne jamais changer)
    const char* name;       // "FILTER"
    const char* onID;       // parametre de marche (inverse = bypass pour les modules)
    bool onIsBypass;        // true : le parametre est un bypass (ON = 0)
    const char* mixID;      // nullptr pour les utilitaires
};
const RackSlotInfo& rackSlotInfo (RackSlot s) noexcept;

/** Moteur audio de CCB Rack : toutes les briques, la chaine reordonnable, le pad XY et
    les reglages globaux. Sans interface : utilise par le plugin et par les tests.

    Chaine : Input -> [11 emplacements dans l'ordre choisi] -> pad XY -> Mix general
    (sec compense en latence) -> Output -> Bypass general (fondu, sec compense).
    Un changement d'ordre (glisser-deposer, RND) se fait par un court fondu. */
class RackEngine
{
public:
    struct IDs
    {
        static constexpr const char* input     = "rack_input";
        static constexpr const char* output    = "rack_output";
        static constexpr const char* mix       = "rack_mix";
        static constexpr const char* bypass    = "rack_bypass";
        static constexpr const char* rndAmount = "rack_rndAmount";
        /** Parametres des panneaux de module (vue detaillee), communs a tous. */
        static constexpr const char* moduleRndAmount = "ccb_rndAmount";
        static constexpr const char* compMeterSource = "ccb_meterSource";
        static constexpr const char* filterAnalyzer  = "ccb_analyzer";
    };

    RackEngine();

    static void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout);
    void attach (juce::AudioProcessorValueTreeState& state);

    void prepare (double sampleRate, int maximumBlockSize);
    void reset();
    /** bpm : tempo de l'hote s'il est connu. */
    void process (juce::AudioBuffer<float>& buffer, std::optional<double> bpm, NoiseProcessor::Transport transport) noexcept;
    int getLatencySamples() const noexcept { return latency.load (std::memory_order_relaxed); }

    //==========================================================================
    // Ordre de la chaine (depuis le fil de l'interface ; applique en douceur par le fil audio)
    static RackOrder defaultOrder() noexcept;
    void setOrder (const RackOrder& order) noexcept;
    RackOrder getOrder() const noexcept { return unpack (requestedOrder.load (std::memory_order_relaxed)); }
    static juce::String orderToString (const RackOrder&);
    /** Lit un ordre sauvegarde ; les emplacements manquants ou en double sont corriges. */
    static RackOrder orderFromString (const juce::String&);
    static bool isValidOrder (const RackOrder&) noexcept;

    //==========================================================================
    // Mesures pour l'interface (crete, lineaire)
    float getSlotLevel (RackSlot s) const noexcept { return slotLevel[(size_t) s].load (std::memory_order_relaxed); }
    float getInputLevel() const noexcept  { return inLevel.load (std::memory_order_relaxed); }
    float getOutputLevel() const noexcept { return outLevel.load (std::memory_order_relaxed); }
    bool hasHostTempo() const noexcept { return hostTempo.load (std::memory_order_relaxed); }

    //==========================================================================
    // Briques (les panneaux de la vue detaillee et les afficheurs les lisent)
    FilterProcessor filter;
    DistortionProcessor distortion;
    TapeProcessor tape;
    CompProcessor comp;
    CrushProcessor crush;
    NoiseProcessor noise;
    DelayProcessor delay;
    ReverbProcessor reverb;
    EqProcessor eq1 { "eq1_" }, eq2 { "eq2_" };
    MultibandProcessor multiband;
    XyProcessor xy;

    /** Copies de sortie pour les ecrans de la vue detaillee (Distortion, Tape). */
    ScopeTap distortionTap, tapeTap;

    /** Randomiseur d'un module (plages de sa brique), pour le RND global et la vue detaillee. */
    static void addModuleRandomRanges (RackSlot s, Randomizer& r);

private:
    static uint64_t pack (const RackOrder&) noexcept;
    static RackOrder unpack (uint64_t) noexcept;
    void processSlot (RackSlot s, juce::AudioBuffer<float>& b) noexcept;
    int computeLatency() const noexcept;

    std::atomic<uint64_t> requestedOrder;
    uint64_t activeOrder = 0;
    enum class Fade { none, out, in } fade = Fade::none;

    std::atomic<float>* pInput = nullptr, *pOutput = nullptr, *pMix = nullptr, *pBypass = nullptr;
    juce::SmoothedValue<float> inSm, outSm, mixSm, bypassSm;

    double fs = 48000.0;
    int maxBlock = 0;
    juce::AudioBuffer<float> dryBuf;
    std::vector<float> dryRing[2];
    int ringMask = 0, ringWrite = 0;

    std::atomic<int> latency { 0 };
    std::array<std::atomic<float>, numRackSlots> slotLevel {};
    std::atomic<float> inLevel { 0.0f }, outLevel { 0.0f };
    std::atomic<bool> hostTempo { false };
};

} // namespace ccb
