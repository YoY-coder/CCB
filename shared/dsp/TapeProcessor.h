#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

namespace ccb
{

/** Brique DSP "bande magnetique" de la suite CCB.

    Aucune dependance a l'interface graphique : elle peut etre utilisee
    telle quelle dans CCB Tape, dans les tests, et plus tard dans CCB Rack.

    Contrat commun a toutes les briques CCB :
      - addParameters()  : declare ses parametres (IDs prefixes "tape_")
      - attach()         : se branche sur l'AudioProcessorValueTreeState de l'hote
      - prepare()/reset()/process()/getLatencySamples()
*/
class TapeProcessor
{
public:
    //==========================================================================
    // Identifiants des parametres : STABLES A VIE, ne jamais les renommer.
    struct IDs
    {
        static constexpr const char* drive        = "tape_drive";
        static constexpr const char* speed        = "tape_speed";
        static constexpr const char* tone         = "tape_tone";
        static constexpr const char* wow          = "tape_wow";
        static constexpr const char* flutter      = "tape_flutter";
        static constexpr const char* wowRate      = "tape_wowRate";
        static constexpr const char* stereoDrift  = "tape_stereoDrift";
        static constexpr const char* hiss         = "tape_hiss";
        static constexpr const char* autoGain     = "tape_autoGain";
        static constexpr const char* oversampling = "tape_oversampling";
        static constexpr const char* mix          = "tape_mix";
        static constexpr const char* output       = "tape_output";
        static constexpr const char* bypass       = "tape_bypass";
    };

    enum class Speed { ips7_5 = 0, ips15 = 1, ips30 = 2 };
    enum class Oversampling { x1 = 0, x2 = 1, x4 = 2 };

    /** Reglages "en clair". Utilises par les tests (sans hote) et remplis
        depuis les parametres de l'hote quand la brique est attachee. */
    struct Settings
    {
        float drive        = 0.35f;   // 0..1
        Speed speed        = Speed::ips15;
        float tone         = 0.0f;    // -1..+1
        float wow          = 0.2f;    // 0..1
        float flutter      = 0.15f;   // 0..1
        float wowRate      = 0.8f;    // Hz
        float stereoDrift  = 0.3f;    // 0..1
        float hiss         = 0.0f;    // 0..1
        bool  autoGain     = true;
        Oversampling oversampling = Oversampling::x2;
        float mix          = 1.0f;    // 0..1
        float outputDb     = 0.0f;    // dB
        bool  bypass       = false;
    };

    //==========================================================================
    /** Ajoute les parametres de la brique au layout de l'hote. */
    static void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout);

    /** Recupere les pointeurs vers les valeurs des parametres de l'hote.
        A appeler une fois, apres la creation de l'AudioProcessorValueTreeState. */
    void attach (juce::AudioProcessorValueTreeState& state);

    /** Fixe les reglages directement (tests, ou hote sans APVTS). */
    void setSettings (const Settings& s) noexcept { manual = s; }

    //==========================================================================
    void prepare (double sampleRate, int maximumBlockSize);
    void reset();
    void process (juce::AudioBuffer<float>& buffer) noexcept;

    /** Latence fixe de la brique, identique quel que soit l'oversampling
        choisi : l'hote n'a pas a se recaler quand on change de mode. */
    int getLatencySamples() const noexcept { return latencySamples; }

private:
    Settings readSettings() const noexcept;

    struct Attached
    {
        std::atomic<float>* drive = nullptr;
        std::atomic<float>* speed = nullptr;
        std::atomic<float>* tone = nullptr;
        std::atomic<float>* wow = nullptr;
        std::atomic<float>* flutter = nullptr;
        std::atomic<float>* wowRate = nullptr;
        std::atomic<float>* stereoDrift = nullptr;
        std::atomic<float>* hiss = nullptr;
        std::atomic<float>* autoGain = nullptr;
        std::atomic<float>* oversampling = nullptr;
        std::atomic<float>* mix = nullptr;
        std::atomic<float>* output = nullptr;
        std::atomic<float>* bypass = nullptr;
    };

    Attached params;
    bool isAttached = false;
    Settings manual;

    double sampleRate = 44100.0;
    int maxBlockSize = 512;
    int latencySamples = 0;
};

} // namespace ccb
