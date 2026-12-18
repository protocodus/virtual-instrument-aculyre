// Aculyre: an experimental physically modelled lyre.
//
// Every string is open (one pitch per string, no frets). Each is a pair of
// stiff-string waveguides, one per polarisation, and all of them end on one
// rigid bridge bar standing on a modal soundbox: the bar's heave and rock
// carry the strings' motion normal to the soundboard, its sway the motion
// parallel to it. Idle strings stay in the junction, so they ring in
// sympathy. The soundbox radiates through its plate modes and its air
// resonance into a small room; a piezo strip under the bar picks up the
// force the bar presses into the top.
//
// This is a feasibility prototype (README, Known gaps), not a product: setup
// calls allocate nothing but are not real-time safe; process(), the note
// calls and setControls() are.

#pragma once

#include <array>
#include <cstdint>
#include <memory>

namespace aculyre
{

inline constexpr int maxStrings = 28;
inline constexpr int maxModes = 512;

struct StringMaterial
{
    const char* name;
    double density;       // kg/m^3
    // Young's modulus at the string's stress sigma (Pa), E' = youngModulus
    // + modulusPerStress * sigma: polymer strings stiffen under tension.
    double youngModulus;  // Pa
    double modulusPerStress;
    // Loss angle constant over the audio band: dislocation in steel
    // (constantLossSection).
    double constantLoss;
    // Loss modulus E'' of the bending stiffness, EI(1 + i E''/E')
    // (bendingLossSection).
    double lossModulus;   // Pa
    // Air damping by Woodhouse and Lynch-Aird's fit to measured polymer and
    // gut strings rather than Valette's law.
    bool measuredAirDamping;
    // A wound string's dry friction between its turns, a constant loss angle
    // on its tension, and its bending loss factor in place of the plain
    // wire's E''/E' (AculyreEngine::setInstrument).
    double windingFriction { 0.0 };
    double woundBendingLoss { 0.0 };
};

struct StringSpec
{
    int midiNote;
    double length;    // speaking length, bridge to the yoke, m
    double diameter;  // m
    // The player's force on this string as a share of the instrument's
    // pluckForce: the microphone-baseline player's touch, independent of
    // capture selection (AculyrePresets.h).
    double touch { 1.0 };
    // A wound string: its maker's unit weight (kg/m), and the core diameter
    // (m) that sets its bending stiffness and carries its tension, the wrap
    // adding mass but almost no stiffness. Zero for plain wire.
    double woundMass { 0.0 };
    double coreDiameter { 0.0 };
};

struct WoodSpec
{
    double density;      // kg/m^3
    double eAlong;       // Pa, along the grain (the strings' direction)
    double eAcross;      // Pa
    double shear;        // Pa, G_LR
    double poisson;      // nu_LR
    // Material loss factors along the grain, across it and in shear (LR),
    // where a measurement gives them; 0 where none does, and the body's mode
    // damping is then the wooden-box statistics alone (AculyreEngine.cpp,
    // woodQ).
    double lossAlong { 0.0 };
    double lossAcross { 0.0 };
    double lossShear { 0.0 };
};

struct BodySpec
{
    double topLength;      // soundboard along the strings, m
    double topWidth;       // across the strings, m
    double topThickness;   // m
    WoodSpec wood;
    double cavityVolume;   // m^3
    double holeRadius;     // m; 0 for a closed box
    double bridgeAlong;    // bridge line from the lower edge, fraction of topLength
    double bridgeFrom;     // bridge span across the width, fractions
    double bridgeTo;
    double bridgeHeight;   // string height above the soundboard, m
    double bridgeMass;     // kg
    // The bar's wood: a solid section bridgeHeight tall, as wide as its mass
    // needs; it sets how the bar bends.
    WoodSpec bridgeWood;
    double backThickness;  // m; 0 for a back too thick to move (a carved box)
    WoodSpec backWood;
    // The soundhole's centre, along the top from its lower edge (a fraction
    // of topLength), centred across the width: where the box's standing
    // waves press on the air in the hole.
    double holeAlong { 0.5 };
};

enum class Technique
{
    Finger,
    Nail,
    Plectrum
};

struct InstrumentSpec
{
    const char* name;
    StringMaterial material;
    int stringCount;
    std::array<StringSpec, maxStrings> strings;
    BodySpec body;
    // How the instrument is played by default; setInstrument() starts its
    // PlayingControls from these.
    Technique technique;
    double pluckPosition;  // fraction of the length from the bridge
    double normalShare;    // share of the pluck's energy normal to the top
    double pluckForce;     // N held before release at full velocity
    double room;           // room send, 0-1
    double outputGain;     // digital full scale per pascal at the microphones
    double piezoGain;      // digital full scale per newton on the piezo
    // The finger's force as a share of pluckForce, which the nail and the
    // plectrum take whole (AculyrePresets.h).
    double fingerForce;
    // The touch of the lever note each string sounds raised a semitone, as
    // StringSpec's touch is for the string (AculyrePresets.h). Zero for a
    // string with no lever note, the next string a semitone above it.
    std::array<double, maxStrings> leverTouch {};
};

// What a player and the room change while the instrument sounds. Every
// field takes effect in real time: the plucking fields at the next pluck,
// the rest at once.
struct PlayingControls
{
    Technique technique { Technique::Finger };
    double pluckPosition { 0.25 };  // fraction of the speaking length from the bridge
    double normalShare { 0.25 };    // share of the pluck's energy normal to the top
    // How a string sounds on after its key is let go: 0, the playing hand
    // stops it (an amplitude time constant of 30 ms); 1, it rings until it
    // dies away by itself.
    double release { 0.0 };
    // A palm resting across every string, 0-1.
    double mute { 0.0 };
    // 1, strings nobody has plucked ring in sympathy; 0, a resting hand
    // keeps them still.
    double sympathy { 1.0 };
    double room { 0.35 };       // room send, 0-1
    double width { 1.0 };       // stereo width, 0 (mono) to 2
    // The pickup: 0, the microphones; 1, the piezo under the bridge bar
    // alone; between, a blend of the two. The piezo hears no room.
    double piezo { 0.0 };
    // The piezo element wired the other way round: its signal changes sign,
    // so in a blend it cancels the microphones in the low mids where it
    // otherwise adds to them. Alone it sounds the same.
    bool piezoInverted { false };
    double volume { 1.0 };      // gain on the instrument's outputGain
    double pitchBend { 0.0 };   // semitones, on every string
    // Sharping levers at the yoke follow the notes played: a note a semitone
    // above a string's own raises that string's lever, shortening it; its
    // own note lowers the lever again.
    bool levers { false };
};

// Runtime/setup configuration toggles isolating each physical-model upgrade
// (C, D, E, F) or enabling all four together (B, the default) against the
// 1.0.0 baseline (A, baseline()).
struct PhysicalRealismConfig
{
    // Mechanism C: Chadefaux rolling stick-slip PickRelease velocity pulse +
    // passive nonlinear acute-angle tie-bar longitudinal tension coupling.
    bool chadefauxReleaseAndTieBar { true };
    // Mechanism D: Physically scaled 27-string harp soundbox & bridge-bar span
    // at setup time + physical string-compliance/tension pp finger slip law.
    bool scaledSoundboxAndComplianceSlip { true };
    // Mechanism E: Engaged sharping-lever cam/pin unilateral Hunt-Crossley
    // contact (UnilateralFretObstacle), active strictly when a lever is raised.
    bool sharpingLeverPinContact { true };
    // Mechanism F: Physical 17 cm stereo studio cardioid microphone capsules +
    // proximity & rigid-sphere near-field cues on the mic path (piezo dry).
    bool studioMicrophoneCapture { true };

    static constexpr PhysicalRealismConfig allEnabled() noexcept { return {}; }
    static constexpr PhysicalRealismConfig baseline() noexcept
    {
        return { false, false, false, false };
    }
    constexpr bool operator==(const PhysicalRealismConfig& other) const noexcept
    {
        return chadefauxReleaseAndTieBar == other.chadefauxReleaseAndTieBar
            && scaledSoundboxAndComplianceSlip == other.scaledSoundboxAndComplianceSlip
            && sharpingLeverPinContact == other.sharpingLeverPinContact
            && studioMicrophoneCapture == other.studioMicrophoneCapture;
    }
    constexpr bool operator!=(const PhysicalRealismConfig& other) const noexcept
    {
        return !(*this == other);
    }
};

class AculyreEngine
{
public:
    AculyreEngine();
    ~AculyreEngine();
    // Electrical antialiasing delay; microphones/room are aligned to it.
    static constexpr int latencySamples = 7;
    // How much of each pluck's held force the piezo hears come off, the
    // thump under 100 Hz since 0.13.12: half of it since 0.13.17 (owner).
    static constexpr double piezoThumpShare = 0.5;

    // Setup: designs the strings, the body and the room. Not real-time.
    void prepare(double sampleRate);
    // Reuse a sibling preset's room calibration at the same engine rate.
    void prepare(double sampleRate, const AculyreEngine* prepared);
    void setInstrument(const InstrumentSpec& instrument);
    void reset() noexcept;

    // The string tuned to midiNote plays (with levers, also the string a
    // semitone below, its lever raised). A key past the strings, A0 to C8,
    // stretches the lowest or the highest string to its own pitch (one key
    // at a time at each end); a note between strings with the levers off,
    // or past C8 or below A0, is ignored (a lyre has no frets). Overlapping
    // Note Ons of the current pitch each own a press, up to 65535; every
    // press needs its Note Off. A different pitch taking the same physical
    // string replaces that ownership. Nonpositive/NaN velocities are ignored.
    void noteOn(int midiNote, float velocity) noexcept;
    // A fresh owner replaces the previous key presses on its physical string.
    enum class PressResult { ignored, fresh, repeated };
    PressResult tryNoteOn(int midiNote, float velocity) noexcept;
    // The playing hand damps the string (PlayingControls::release), unless
    // sustain holds it; overlapping presses release only on their last Off.
    void noteOff(int midiNote) noexcept;
    void setSustain(bool down) noexcept;
    void setDamp(bool down) noexcept;
    void setControls(const PlayingControls& controls) noexcept;
    [[nodiscard]] const PlayingControls& controls() const noexcept { return controls_; }
    // Ablation for listening: the hard pluck's pitch glide.
    void setTensionModulation(bool enabled) noexcept { tensionModulation_ = enabled; }
    void setRealismEnhancements(bool enabled) noexcept;
    [[nodiscard]] bool realismEnhancements() const noexcept { return realismEnhancements_; }
    void setPhysicalRealism(const PhysicalRealismConfig& config);
    [[nodiscard]] const PhysicalRealismConfig& physicalRealism() const noexcept { return physicalRealism_; }

    void process(float* left, float* right, int numSamples) noexcept;

    [[nodiscard]] const InstrumentSpec& instrument() const noexcept;
    // The string whose own (lever down) note is midiNote, or -1.
    [[nodiscard]] int stringForNote(int midiNote) const noexcept;
    // The string's smoothed mean squared wave velocity, (m/s)^2: an observer.
    [[nodiscard]] double stringEnergy(int string) const noexcept;
    struct StringActivity
    {
        double energy;  // as stringEnergy()
        bool held;      // its key is down or sustain holds it
        bool plucked;   // played, and still sounding from that pluck
        bool raised;    // its sharping lever is up
    };
    [[nodiscard]] StringActivity stringActivity(int string) const noexcept;
    // Diagnostic of the phase-equivalent point contact, in current samples.
    // A shorter realised than requested separation exposes the lumped
    // loop's limit at extreme bends/positions (StringContact.h).
    struct ContactReport
    {
        double point, period, requestedSeparation, outgoingAge, returningAge, share;
        int latestAge;
        double incomingWaveVelocity; // m/s, before the bridge junction
    };
    [[nodiscard]] ContactReport contactReport(int string, bool parallel = false) const noexcept;
    // Asleep: everything has died away below -140 dBFS, so process() writes
    // silence without running the strings, the body or the room until the
    // next pluck.
    [[nodiscard]] bool idle() const noexcept;
    [[nodiscard]] int stringCount() const noexcept { return stringCount_; }
    [[nodiscard]] double sampleRate() const noexcept { return sampleRate_; }

    struct StringReport
    {
        int midiNote;
        double frequency;    // designed open pitch, Hz
        double tension;      // N
        double impedance;    // kg/s
        double inharmonicity;
        double stress;       // Pa
        double intrinsicT60; // s, fundamental, string losses alone
        double dispersion;   // first-order allpass coefficient
        int dispersionStages;
        int dispersionPairs;    // second-order sections fitted past the 12th partial
        double dispersionCents; // worst partial below 5 kHz (to H12 at most where
                                // first-order sections alone fit) against the stiff-string law
    };
    [[nodiscard]] StringReport stringReport(int string) const noexcept;

    // The last pluck as drawn around the playing controls.
    struct PluckReport
    {
        double position;     // fraction of the speaking length from the bridge
        double force;        // N, held before the release
        double normalShare;  // share of the pluck's energy normal to the top
        double release;      // s, the held force's unloading time
    };
    [[nodiscard]] PluckReport lastPluck() const noexcept;

    struct ModeReport
    {
        double frequency;
        double q;
        double heave;       // bridge participation, unit modal mass
        double monopole;    // net volume per unit modal displacement, m^2
        double airShare;    // kinetic energy share of the air in the hole
    };
    [[nodiscard]] int modeCount() const noexcept;
    [[nodiscard]] ModeReport modeReport(int mode) const noexcept;
    // Driving-point mobility of the bridge at a lever arm u (-1 bass end,
    // +1 treble end), normal to the top, m/s/N. Includes the bridge bar and
    // soundbox; excludes the strings' load (a structural diagnostic).
    [[nodiscard]] double bridgeMobilityMagnitude(double frequency, double lever) const noexcept;

private:
    struct State;
    void applyPitch(int string, bool raised, int extensionKey = -1) noexcept;
    void updateDamping(int string) noexcept;
    void sleep() noexcept;
    // process()'s body, defined and used only in AculyreEngine.cpp.
    inline void processSamples(float* left, float* right, int numSamples, bool fused) noexcept;
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(ACULYRE_DISABLE_AVX2)
    void processFused(float* left, float* right, int numSamples) noexcept;
#endif

    std::unique_ptr<State> state_;
    PlayingControls controls_ {};
    double sampleRate_ { 48000.0 };
    int stringCount_ { 0 };
    bool tensionModulation_ { true };
    bool realismEnhancements_ { true };
    PhysicalRealismConfig physicalRealism_ {};
};

} // namespace aculyre
