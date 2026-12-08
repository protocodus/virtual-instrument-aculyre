# Decisions

Accepted choices and listening verdicts, newest first. A direction chosen by
ear is recorded as chosen by ear.

## 2026-12-08: stiff-string pick bending compliance (0.13.21), owner's choice on an A/B/C set

**What was decided.** Whether to ship the Wave 2 engine (`0.13.20`) and whether
to add Woodhouse's stiff-string static compliance `q_n / q_n,flex = 1 / (1 + B n^2)`
at fixed applied force (*Acta Acustica* 90 (2004), §3.1) to Aculyre's point
pluck release (`Source/DSP/PickBendingProfile.h`, `Source/DSP/PluckRelease.h`).

| Letter | Version / Ref | Description |
| --- | --- | --- |
| A | `0.13.17` (`cda1d52`) | Pre-Wave-2 shipping engine immediately before `External/ProtocodusDSP` (legacy room, legacy piezo preamp, local SIMD/decimator, `OutputStage` with `±0.6 dB` reserve). |
| B | `0.13.20` (`fb40beb`) | Wave 2 engine (`ProtocodusDSP v0.25.0`: shared `LongCaptureRoom`, `PiezoPreamp`, `Double2`, `IntegerFactorDecimator`, `OutputStage` at `-1.5 dBFS` without `±0.6 dB` reserve). |
| C | `0.13.21` (`B` + `PickBendingProfile`) | `B` with Woodhouse `1 / (1 + B n^2)` stiff-string static compliance integrated over each travelling velocity cell (`PickBendingProfile.h`, `PluckRelease.h::applyStiffBending`, and `releaseUnloading()` receiving the `t = 0` periodic one-pole offset). The listening test rendered the `sigma = 1e-9` substepped form; shipping `0.13.21` replaces that with the closed-form periodic Laplace (`sigma = 0`) cell integral so note-on stays O(count) with no U12 CPU spike. |

Because `A -> B` changes the Wave 2 engine while `B -> C` isolates only the
Woodhouse `1 / (1 + B n^2)` pick-bending compliance ("Change one thing"), the
`C` choice over `B` rests on the `B <-> C` comparison (while `C` over `A`
additionally accepts `B`'s Wave 2 changes). Because Aculyre already solves the
full 10-DOF coupled bridge bar against `ModeBank` and all `2 x 27` string ports
(`immediateMobility`, `stringImpedance`, `solve`, `saddleRotation`), no
`bridgeAdmittance`/`bridgeFeedback` approximation or unmeasured bridge-coupling
constants were added.

Rendered through each version's shipping `aculyre::Performer` at `48000 Hz`,
`oversampling = 1`, `blockSize = 64`, fixed PRNG seed, 24-bit stereo WAV, on
Preset `0` (**Lyre Harp**, steel wire, `B` in `[1.4e-4, 2.75e-4]`) with Bright
Nail Harp playing controls (`Technique::Nail`, `levers = true`,
`pluckPosition = 0.19`, `normalShare = sin^2(35 deg)`, `release = 0.8`,
`mute = 0.0`, `sympathy = 1.0`, `room = 0.30`, `width = 1.10`, `piezo = 0.0`,
`volume = 1.0`) over a 10.000 s phrase (bass plucks, high steel plucks, rapid
re-plucks, and a sustain-held arpeggio), matched on whole-file RMS to `B`
(`-20.1112 dBFS`):

| Letter | Raw RMS (dBFS) | Raw Peak (dBFS) | Trim Applied | Matched Peak (dBFS) | Null vs `B` RMS / Peak (dBFS) |
| --- | --- | --- | --- | --- | --- |
| A | `-20.6129` | `-2.1000` | `+0.5018 dB` | `-1.5982` | `-34.9315` / `-16.9683` |
| B | `-20.1112` | `-1.5011` | `+0.0000 dB` | `-1.5011` | — |
| C | `-20.1074` | `-1.5293` | `-0.0038 dB` | `-1.5331` | `-59.3929` / `-22.2683` |

**What the measurements said.** `Aculyre.RealismPhysics` verifies that across
`B in {0.0, 0.00025, 0.002}` and `tau in {0.0, 0.5, 4.0}`, stiff-string bending
introduces no DC velocity (`|dc| < 1e-11`), preserves bridge-force continuity
at release (`|wave[0] + unloading.first - high| < 1e-5` for `tau > 0`), and
matches the Woodhouse `1 / (1 + B n^2)` harmonic screening law across
harmonics `1..12` within `< 5.0e-5`. On the level-matched listening phrase,
`C` trims `12–20 kHz` energy by `-0.189 dB` on high steel plucks and subtly
rounds the sharpest high-partial transient edge on bass attacks and rapid
re-plucks (`-22.27 dBFS` null peak vs `B`). With the closed-form periodic
Laplace integration, `Aculyre.CpuBudget` passes with zero U12 warnings
(worst blocks `6.5%`, `6.6%`, `4.5%` on the steel, nylon, and gut stress
phrases, under the `10%` ceiling). All 20 CTest suites (`unit`, `audio`, `perf`)
and `AculyreDSPCxx17` (`-fno-exceptions -fno-rtti -fno-builtin`, zero
`<cmath>`/`<complex>`/libm symbols) pass.

**Verdict.** The owner listened to the A/B/C set and chose **C** by ear
(2026-12-08).

**What it licenses.** Shipping the Wave 2 engine (`LongCaptureRoom`,
`PiezoPreamp`, and the `-1.5 dBFS` `kTruePeakLimiter` ceiling without the
`±0.6 dB` reserve, closing the pending listening review on `0.13.20` below)
together with Woodhouse `1 / (1 + B n^2)` stiff-string pick-bending compliance
(`PickBendingProfile.h`, `PluckRelease.h::applyStiffBending`) in `0.13.21`. The
choice among A, B, and C is by ear (with `B <-> C` isolating the bending
addition); it adds no fitted constants beyond the `sigma = 0` point-pluck
geometry already inherent to Aculyre.

## 2026-12-07: retire the 0.12.5 ±0.6 dB output reserve in favour of kTruePeakLimiter (0.13.20 candidate)

**What was decided.** Retired the explicit `+0.6 dB` pre-stage trim and
`-0.6 dB` post-stage reserve introduced in `0.12.5` (`2026-11-08: final
digital output reserve`) around `OutputStage.h`, allowing the shared
4x-upsampled true-peak limiter (`kTruePeakLimiter`) to enforce the `-1.5 dBFS`
ceiling directly. Because `0.12.5` predated `kTruePeakLimiter`, the reciprocal
trims lowered the final sample ceiling from `-1.5` to `-2.1 dBFS` and drove
the compressor and limiter `0.6 dB` earlier; removing them raises the sample
ceiling back to `-1.5 dBFS` so loud chords peak up to `0.6 dB` hotter while
quiet playing keeps its nominal unity gain.

**Measured.** Independent 8x and 32x Kaiser (`beta = 8.6`, 32 samples per side)
polyphase reconstructions (`AculyreEngineTests`) on the worst-case condition
from the `0.12.5` audit (`22.05 kHz` at `2x` oversampling, steel pickup,
plectrum all-string stress at `volume = 4.0`) measure `-1.6879 dBFS` sample
peak, `-1.4864 dBTP` at `8x`, and `-1.4863 dBTP` at `32x` (below the
`-1.0 dBTP` test guard and well below `0 dBTP`), confirming the extra
`0.6 dB` sample reserve is no longer needed.

**Status.** Adopted under the Wave 2 migration request (`ProtocodusDSP v0.25.0`
and `kTruePeakLimiter` cleanup), pending owner listening review of the hotter
loud-chord ceiling (`-1.5 dBFS` vs `-2.1 dBFS`).

## 2026-11-23: the piezo hears half the thump (0.13.17), the owner's request

The owner, on the A/B of the Shop version (0.13.5) against 0.13.16: "lower the
new bass-y thump by 50% - it seems too loud". `AculyreEngine::piezoThumpShare`
is 0.5: at each pluck the engine queues the other half of the held force the
piezo rests on, and adds it back to the element force when the released wave
reaches the bridge (position of half a period), eased in by two 500 Hz
one-poles and let go over 2 s. At the thump's frequencies the piezo meets a
step of half the held force; above them the release is the string's own.

Measured on the default patch's demo phrase at Piezo 100% through the Rack
device: the piezo's third-octaves fall 6.2 dB at 5 Hz, 5.6 dB at 40 Hz,
4.6 dB at 63 Hz, 3.1 dB at 100 Hz, 2.0 dB at 125 Hz and under 0.05 dB from
160 Hz up; under 100 Hz its RMS is 0.52 and its peak 0.58 of 0.13.16's. The
piezo stays silent until the wave arrives (Aculyre.CapturePhysics). The meter
read the gut lyre's piezo 1.1 dB under its microphones, past the 1 dB bound,
so its piezoGain comes up 0.2 dB (0.481265475 to 0.492471108); the harps stay
inside it unchanged.

## 2026-11-17: a 60 dB soundbox mode cut with the dropped modes' stiffness (0.13.15), owner's choice on an A/B set

**What was decided.** Whether the 60 dB cut the owner first chose (above)
should ship once corrected for what it failed. A is the shipping engine
(`bd6cbce`, `0.13.14`, the 70 dB cut: 188 of the harps' 289 modes kept, 198
of the gut lyre's 219). B keeps only the modes within 60 dB (145 and 156)
and puts back what the dropped modes do at the strings below their
resonances: their static compliance, `sum P P^T / omega^2` over the dropped
modes (mass-normalized), as a spring at the bridge beside the kept modes,
taken as a first difference `C fs (1 - z^-1)`. Taken bilinear, like the
modes, that spring's mobility is unbounded at Nyquist, and the steel harp
then never fell asleep after a phrase. The steel A5's touch (`0.56` to
`0.63`) and the F#6 lever note's (`0.35` to `0.40`) take what the even-touch
check reports. Rendered by `RenderAculyreDemo` through the Performer, 48 kHz,
24 bit, `--tail 1.2`, each preset's own controls, identical MIDI:

| Set | Preset | Phrase (`Docs/audio/midi/`) | Trim on B | Null B-A re A | Null peak |
| --- | --- | --- | --- | --- | --- |
| 1 | Lyre Harp | `more/01-single-notes.mid` | `+0.063 dB` | `-29.5 dB` | `-38.7 dBFS` |
| 2 | Nylon Lyre Harp | `02-nylon-lyre-harp.mid` | `-0.028 dB` | `-27.4 dB` | `-37.1 dBFS` |
| 3 | Gut Lyre | `03-gut-lyre.mid` | `-0.001 dB` | `-47.8 dB` | `-42.0 dBFS` |
| 4 | Lyre Harp | `01-lyre-harp.mid` | `+0.011 dB` | `-26.4 dB` | `-35.7 dBFS` |

B was trimmed to A's whole-file RMS; A is untouched.

**What the measurements said.** With the spring the steel B2 reads `-5.50`
cents at 2.5 s (A `-4.75`, the 60 dB cut alone `-6.25`, the check under 6);
every steel string sits within `0.69 dB` of the even-touch line and every
lever note within `0.80 dB`; each instrument falls asleep after a phrase
when A does (29.0, 23.5 and 10.5 s). Every unit and audio test passes. The
chord-linearity residual is `-124.2 dB`. Median 64-frame callback of steady
`dense` playing, Reason-like build, 4-core Xeon development machine, three
alternating rounds: A `75.9 / 50.0 µs`, B `70.7 / 47.5 µs` on the steel
harp and the gut lyre (`-6.8% / -4.9%`; against 0.13.13's 80 dB cut,
`79.7 / 51.4 µs`, `-11.3% / -7.6%`). Retired instructions over 0.3 s:
`-4.5% / -3.8%` against A.

**Verdict.** The owner listened and wrote "candidate b is ok" (2026-11-17):
chosen by ear. The set and its key are in the project files
(`aculyre/2026-11-17-mode-cut-corrected-ab/`).

**What it licenses.** Leaving modes more than 60 dB (`< 1e-3`) under the
strongest, by either measure, out of the real-time junction and `ModeBank`,
on the condition that their static compliance stays at the bridge as above;
and the two re-evened touches. It does not license the 60 dB cut without
the spring, or present the spring as more than the dropped modes'
low-frequency limit: above a dropped mode's resonance the spring is not
what that mode would do, which the checks above bound but do not remove.

## 2026-11-17: a 70 dB soundbox mode cut (0.13.14), the owner's choice after the 60 dB cut failed a tuning check

**What was decided.** How far under the strongest soundbox mode a mode may
sit, in peak bar mobility `(Q / omega) * ||P||^2` or peak radiated pressure
`Q * ||P|| * max(|rL|, |rR|)`, and still stay in the real-time junction and
`ModeBank`; 0.13.7 drops those more than 80 dB under (2026-11-14). One set per
preset against the shipping engine (A, `claude/project-thread-19xadq` at
`1c6c0e9`, `0.13.13`), rendered by `RenderAculyreDemo` through the Performer
at 48 kHz, 24 bit, `--tail 1.2`, each preset's own controls and identical
MIDI; only the floor differs, for both measures:

| Letter | Floor | Modes kept, harps / gut lyre |
| --- | --- | --- |
| A | 80 dB (`1e-4`) | 224 of 289 / 211 of 219 |
| B | 60 dB (`1e-3`) | 145 / 156 |
| C | 70 dB (`10^-3.5`) | 188 / 198 |

| Set | Preset | Phrase (`Docs/audio/midi/`) | Trim on B | Trim on C | Null B-A re A | Null C-A re A |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | Lyre Harp | `more/01-single-notes.mid` | `+0.060 dB` | `-0.001 dB` | `-29.4 dB` | `-50.8 dB` |
| 2 | Nylon Lyre Harp | `02-nylon-lyre-harp.mid` | `-0.040 dB` | `-0.002 dB` | `-27.3 dB` | `-54.4 dB` |
| 3 | Gut Lyre | `03-gut-lyre.mid` | `-0.000 dB` | `+0.000 dB` | `-47.8 dB` | `-65.2 dB` |

B and C were trimmed to A's whole-file RMS; A is untouched. Every mode still
sets the strings' tuning, the piezo's mount and the reports, as in A.

**What the measurements said.** Median 64-frame callback of steady `dense`
playing in the Reason-like build, on a 4-core Xeon development machine, three
alternating rounds: A `79.7 / 51.4 µs` on the steel harp and the gut lyre, B
`70.7 / 46.9 µs` (`-11.3% / -8.8%`), C `75.7 / 50.3 µs` (`-5.0% / -2.1%`);
retired instructions over 0.3 s fall `9.7% / 6.9%` for B and `4.0% / 1.2%`
for C. The nylon harp shares the steel harp's soundbox and saves as it does.

After the choice below, `AculyreEngineTests` on B failed two checks:

- The steel harp's B2 reads `-6.25` cents at 2.5 s, where A reads `-4.75` and
  the check holds it under 6; a second after the pluck, where the strings
  are tuned, both read `-0.25`. Of the 144 modes B drops, all but one go for
  weak peak mobility, nearly all far above B2; together they carry up to
  0.9% of the bridge's reactance at B2 on one coordinate, and the plane the
  body drains least, which is what sounds late in the decay, moves with it.
- The steel A5 sits `1.06 dB` and the F#6 lever note `1.08 dB` off the
  even-touch line, where the check allows 1 dB (they report touches of
  `0.63` and `0.40`, from `0.56` and `0.35`).

C reads as A on both: B2 `-4.75` cents, every steel string within `0.74 dB`
of the line and every lever note within `0.81 dB`.

**Verdict.** The owner listened to the three sets and wrote "i hear no major
diff between a b c" (2026-11-17), then chose B on a decision card. When B
failed the checks above, the owner chose "Ship C now, then try fixing B". So
the cut itself, against A, is chosen by ear; C over B was settled by the
tuning check, not by ear. The set and its key stay in the project files
(`aculyre/2026-11-16-mode-cut-abc/`).

**What it licenses.** Leaving modes more than 70 dB (`< 10^-3.5`) under the
strongest, by either measure, out of the real-time junction and `ModeBank`,
while setup, tuning, the piezo's mount and the reports keep every mode. It
does not license the 60 dB floor as it was heard, which the tuning check
rejects: a 60 dB cut corrected for what its dropped modes do at the strings
is a new candidate and needs its own A/B. Nor does it make the soundbox's
modes measured.

## 2026-11-16: the piezo begins each pluck with the held force resting on it (0.13.12), owner's choice on an A/B set

**What was decided.** Whether the piezo should keep opening every pluck as
0.13.11 did. `noteOn` gives the soundbox the finger's held force as its
static deflection, but the piezo's seat and preamp were left at rest, so on
the piezo the whole held force arrived as a step at the note-on, before the
released wave had reached the bridge. That step is a modelling error, not a
candidate: the question put to the owner was whether the corrected piezo,
which also hears the held force come off the strip, should ship. One
listening set against the shipping engine (A, `main` at `b711603`,
`0.13.11`), rendered by `RenderAculyreDemo` through the Performer with its
output stage at 48 kHz, `--room 1.0 --tail 1.2`, identical MIDI and controls,
24-bit stereo WAV:

| Set | Material | Pickup | Trim on B | 20-100 Hz re the file's RMS, A / B |
| --- | --- | --- | --- | --- |
| 1 | Lyre Harp, `Docs/audio/midi/more/01-single-notes.mid` | half piezo (the Rack's default) | `+0.19 dB` | `-53.1 / -24.6 dB` |
| 2 | Lyre Harp, `more/03-dynamics.mid` | piezo alone | `+0.26 dB` | `-36.1 / -15.1 dB` |
| 3 | Gut Lyre, `03-gut-lyre.mid` | half piezo | `+0.23 dB` | `-41.2 / -23.6 dB` |
| 4 | Gut Lyre, `03-gut-lyre.mid` | piezo alone | `+0.34 dB` | `-37.7 / -19.9 dB` |

A is the shipping engine, untouched. B gives the seat and the preamp's input
the held force as resting on them and re-pins each `piezoGain`, and is
trimmed to A's whole-file RMS.

**What the measurements said** (before choosing). On A the piezo reached the
held force's plateau within three samples of the note-on (steel D3, velocity
110: -0.19, -0.50, -0.63, then about -0.40), 0.9 ms before the wave arrives,
and that step's overshoot was the note's loudest sample. On B the piezo is
exactly silent until the wave arrives, and the wave then rides on an
offset the size of the held force that decays with the preamp's 5 ms
coupling: the thump in the table. The microphones are bit-identical in A and B. Typical
finger playing by the piezo alone rose `0.55 / 0.60 / 1.92 dB` (steel /
nylon / gut) on the meter with the thump, the gut lyre's past the 1 dB the
piezo is held to against its microphones.

**Verdict.** The owner chose B on the set's decision card (2026-11-16). The
set and its key stay in the project files
(`aculyre/2026-11-16-piezo-pluck-ab/`).

**The piezo's gains.** Each `piezoGain` comes down by the thump's rise on the
meter (`0.744327071 / 0.851306602 / 0.600530` to `0.699058973 / 0.794668506
/ 0.481265475`), so each piezo reads where 0.13.11's did against its
microphones for typical finger playing (`+0.20 / +0.28 / 0.00 dB`). That is
the 2026-11-08 protocol applied again, not a second verdict: B was heard
with these gains.

**What it licenses.** The piezo's seat and preamp starting every pluck with
the held force at rest on them, and the re-pinned piezo gains. It does not
license reading the thump's size as measured: the strip is rigid in the
model, the preamp is the documented guitar reference, and a plectrum's
shorter push is taken as long held like a finger's (README, Known gaps).

## 2026-11-15: the hardest finger pluck slips 0.2 mm, chosen by ear, and the finger plays at 80% (0.13.8 to 0.13.10), owner's choice and owner's level

**What was decided.** Whether the hardest Finger pluck should keep letting
go like a nail. The owner had found the Finger "too loud, too harsh". One
listening set against the shipping engine (A, `main` at `c1bc946`,
`0.13.7`), only the hardest Finger slip changed, rendered through the
Performer with its output stage at 48 kHz in 64-frame blocks, latency
trimmed, identical MIDI, seeds and controls, 24-bit stereo WAV:

| Material | Letters | Levels |
| --- | --- | --- |
| two 9.6 s phrases, each a melody at velocity 88-112, one note at velocity 70, 90, 110 and 127, a rolled chord at 100 and a struck chord at 115: steel lyre harp at the Rack's Lyre Harp patch (`E5-G4`, `C3-C5`, `F3-A4`) and gut lyre at its Gut Lyre patch (`A4-D4`, D chords) | A the hardest slip 0.04 mm (the lab's slip); B 0.2 mm (the shortest slip ten harpists played in music, Chadefaux, Le Carrou and Fabre, JASA 133 (2013) 2444, Table V); C 0.5 mm (the lower edge of where most musical slips fell). The softest slip stays 0.8 mm and the geometric law between the two ends is unchanged in all three | whole-file stereo RMS matched to A (steel `-22.26 dBFS`, gut `-23.83 dBFS`): B `+0.05 / +0.15 dB`, C `+0.12 / +0.45 dB` |

**What the measurements said** (against A, before choosing). With the
release velocity at its 5 m/s ceiling, A's hardest finger let go in
0.008 ms. On the steel harp, every other string alone, first 50 ms, the
Finger sat within 0.5 dB of the Nail below 4 kHz at velocity 100 and in
every band at 127. B left it 3.5 to 3.9 dB under the Nail from 2 to 16 kHz
at velocity 100 and 1.7 to 3.4 dB at 127; C 5.4 to 7.4 dB and 4.7 to
5.4 dB. Single notes (K-weighted level over 400 ms, 4-8 kHz share of the
first 50 ms) against A: B `-0.4 / -2.7 dB` at velocity 100 and
`-0.3 / -2.1 dB` at 127; C `-1.3 / -4.1 dB` and `-0.9 / -4.2 dB`. At
velocity 70 B slips 0.37 mm where A slips 0.15 mm. Nulls against A: B
`-18.8 dB` (steel) and `-15.4 dB` (gut), C `-12.3 dB` and `-9.2 dB`. A
bisect over the releases found no recent change that made the Finger
louder or brighter: it had played this way since 0.10.0.

**Verdict.** The owner chose B by ear: "ok lets go with B" (2026-11-15),
after weighing B against C. The set and its key stay in the project files
(`aculyre/2026-11-15-finger-release-abc/`).

**The finger's level.** With B the owner asked to "lower the overall finger
pick volume to 80%", and Nail and Pick were to stay as they are. Typical
finger playing reads 80% of the `-9 VU` the gains were pinned to,
`-10.94 / -10.97 / -10.92 VU` on the microphones (steel / nylon / gut),
where 0.13.7 read `-9.23 / -8.74 / -8.91`. That is the owner's level, not a
listening verdict and not a measured force.

- 0.13.8 re-pinned the output and piezo gains for the new slip and plucked
  the finger at 0.8 of the force. That also raised the nail and the
  plectrum `0.93 / 0.42 / 0.73 dB` and left the Rack's Damped Steel Pick
  piezo 1.51 dB under its microphones, past that device's 1.5 dB bound.
- 0.13.9 returns the gains to 0.13.7's values and gives the finger its own
  share of the force, `fingerForce` = 0.8 times the re-pinned gain's ratio
  (`0.891 / 0.840 / 0.870`). The finger plays on the microphones as
  0.13.8's did, and typical nail and plectrum playing reads what 0.13.7
  read at the defaults to the thousandth of a dB on both pickups, save the
  gut plectrum's microphones, `0.29 dB` quieter through a re-evened touch.
- The slower slip also left the gut lyre's finger `0.83 dB` under its
  microphones by the piezo (`0.57` in 0.13.7), and the Rack's full-room Gut
  Lyre patch `1.91 dB` under (`1.26`), past the same bound. 0.13.10 re-pins
  the gut lyre's piezo gain (`0.5456` to `0.6005`) to put its finger's piezo
  on its microphones' level, as the 2026-11-08 protocol set the gains; its
  nail and plectrum then read `0.54` and `0.83 dB` louder by the piezo than
  0.13.7's. The harps' piezos sit `0.20` and `0.28 dB` over their
  microphones and keep 0.13.7's gains.

**What it licenses.** A hardest Finger slip of 0.2 mm, the shortest musical
slip, with the touches it re-evened; and typical finger playing at 80% of
the level the gains were pinned to, through the finger's share of the force.
It does not license
reading the slip's course with velocity as measured (the geometric law
between 0.2 and 0.8 mm stays authored), presenting `fingerForce` as a
measured finger force, or changing Nail and Pick, which this set did not
test.

## 2026-11-14: 80 dB weak-mode cut, single-precision Float4 modal bank, and touch-scaled soft-pluck release (0.13.7), owner's selection

**What was decided.** Three listening sets, each against the shipping engine
(A, `main` at `599fa5c`, `0.13.6`), one mechanism changed per set, rendered
through the Performer at its default controls, 48 kHz (`1x`, 64-frame blocks,
`Performer::latency()` trimmed, identical MIDI and PRNG seeds, 24-bit stereo
WAV):

| Question | Material | Letters | Levels |
| --- | --- | --- | --- |
| May modes more than 80 dB below the strongest in peak mobility or peak radiation leave the real-time soundbox? | 9.600 s phrase across all three presets: steel Dorian arpeggios and 4-voice chords (`C3-G5`), nylon counterpoint and rolled sixths/sevenths (`C3-G5`), gut archaic fifth/octave cadence (`D3-E5`), Finger | A all 797 designed modes below 20 kHz (`289 / 289 / 219`) in the junction and `ModeBank`; B modes with peak bar mobility `(Q / omega) * \|\|P\|\|^2` or peak radiated pressure `Q * \|\|P\|\| * max(\|rL\|, \|rR\|)` under `1e-4` of the strongest pruned from `immediateMobility` and `ModeBank` (`232 / 232 / 216` padded slots kept; full `s.modes` retained for setup `portLoad`, `tuneByEar`, piezo mount conductance and reports) | unmatched A and B both `-19.869 dBFS` RMS / `-2.100 dBFS` peak; whole-file RMS trim `-0.0001 dB` on B |
| May `ModeBank` store scaled shapes in `float` (`17 KB`) and accumulate four modes a vector around `double` resonators? | the same 9.600 s three-instrument phrase | A `ModeBank::shape` (`34 KB`) in `double`, two modes a vector (`Pair`), lossless unit-circle bridge/radiation poles at idle; B `ModeBank::shape` (`16,960 B`) and `Group::s1Float` in `float`, four modes a vector (`Float4`, `alignof(ModeBank) == 8`), resonators `(a1, a2, s1, s2)` and radiation `(left, right)` kept in `double`, with a `2.5 Hz` post-string Nyquist pole bleed below `idleEnergy` (`-130 dB`) | unmatched A and B both `-19.869 dBFS` RMS / `-2.100 dBFS` peak; whole-file RMS trim `+0.0000 dB` on B |
| Should soft Finger plucks below velocity 64 follow each string's calibrated `touch` in their slip release? | 9.600 s delicate `pp-mp` phrase (velocity `31-36`, Finger) across all three presets: gut stepwise melody and fifth/octave arpeggio (`D3-F5`), steel treble/mid melody and chord (`G3-A5`), nylon lyrical cadence (`A3-E5`) | A Finger release scales with MIDI velocity `v` alone; B below `v = 0.5` (`velocity 64`), the clamped release velocity factor scales by `min(max(touch, 0.05)^-1.2, 3.2)^min(1, (0.5 - v) / 0.19)` (`touch^-1.2` capped at `3.2` for `v <= 0.31`, smoothly `1.0` from `v = 0.5` up) | unmatched A `-37.779 dBFS` RMS / `-19.133 dBFS` peak, unmatched B `-42.517 dBFS` RMS; whole-file RMS trim `+4.7383 dB` on B (delivered `B.wav` `-37.779 dBFS` RMS / `-18.367 dBFS` peak) |

**What the measurements said** (each against A before choosing, plus the
integrated `0.13.7` build).

- **Weak-mode cut (`01`):** null (`B - A`) is `-77.39 dBFS` RMS both before
  and after 24-bit quantization (`-57.52 dB` relative to A's whole-file RMS,
  max sample difference `4.784e-03`). Solo `1.0 s dense` retired instructions
  drop `-7.50% / -7.45% / -0.93%` in the Rack-like build (`-6.59% / -6.48% /
  -0.79%` natively) on steel / nylon / gut.
- **Single-precision `Float4` modal bank (`02`):** null (`B - A`) is
  `-111.38 dBFS` RMS pre-quantization and `-111.37 dBFS` on the 24-bit WAVs
  (`-91.51 dB` relative to A's whole-file RMS, max sample difference
  `1.526e-05` / `-96.3 dBFS`). Solo `1.0 s dense` retired instructions drop
  `-10.79% / -10.72% / -2.90%` in the Rack-like build (`-6.84% / -6.76% /
  -0.86%` natively). Integrated together in `0.13.7` (keeping the bar bends'
  DC spring pole exact at `z = +1` during the post-string Nyquist bleed so
  silent static preload never discharges into fast-decaying high nylon tails),
  `01` + `02` cut `1.0 s dense` retired instructions by `-16.17% / -15.95% /
  -3.59%` in the Rack-like build (`-11.85% / -11.73% / -1.64%` natively) and
  median `1x dense` calling-thread callback time by `-17.77% / -18.84% /
  -3.63%` in Rack-like (`-16.42% / -17.64% / -6.82%` natively).
- **Touch-scaled soft-pluck release (`03`):** null (`B - A`) is `-42.80 dBFS`
  RMS unmatched (`-5.02 dB` relative to A, max sample difference `6.284e-02`)
  and `-44.01 dBFS` RMS after whole-file RMS matching (`-6.23 dB` relative to
  `A.wav`). At `velocity = 32` (Finger, `20-300 ms` window, 8-take mean), the
  gut lyre's 6-neighbour spread halves from `2.37` to `1.30 dB rms` (worst
  outlier `5.06 -> 3.06 dB`, mean `-42.93 -> -46.80 dBFS`), while the steel
  and nylon harps — whose `touch` carries an 8:1 bass-to-treble soundbox slope
  (`1.00 -> 0.11`) — release slower and warmer in the treble (`1.42 ->
  1.75 dB rms`, worst `5.77 -> 5.64 dB`, mean `-45.02 -> -51.69 dBFS` on
  steel; `1.38 -> 1.84 dB rms`, worst `5.21 -> 5.11 dB`, mean `-44.52 ->
  -51.04 dBFS` on nylon). Velocity `64-127`, the `velocity 90` scale-line
  calibration, Nails and Plectrum are untouched; per-sample CPU impact is
  `0.0%`.

**Verdict.** The owner chose all three candidates: `"approvel all b and push"`
(2026-11-14). As with 2026-11-09, the reply does not state a blind listening
score, so this records the owner's selection. The frozen sets and keys stay in
the project files (`aculyre/01-weak-mode-pruning-80db/`,
`aculyre/02-float4-modal-bank/`, `aculyre/03-touch-scaled-pluck-release/`).

**What it licenses.** Leaving modes strictly more than 80 dB (`< 1e-4`) below
the strongest in peak resonant bar mobility or peak resonant radiated pressure
out of the real-time bridge junction and `ModeBank` while retaining the full
mode set in setup, tuning, piezo conductance and structural reports; storing
`ModeBank::shape` in single precision and accumulating bar-force and bar-pull
dot products four modes per vector (`Float4`) around 64-bit `double` modal
resonators and radiation; and scaling soft Finger release below velocity 64 by
`touch^-1.2` (capped at `3.2`), accepting the harps' warmer soft treble in
exchange for halving the gut lyre's soft-velocity unevenness. It does not
license pruning modes above `-80 dB`, moving the recursive modal resonators to
single precision, or presenting either the assumed soundbox modes or the soft
touch-release coupling as measured on a physical lyre.

## 2026-11-09: the causal pluck release and the slip law for soft plucks (0.13.1), owner's selection

**What was decided.** Two listening sets, each against the shipping engine
(A, `main` at `7a18016`), one mechanism changed per set, rendered through
the Performer at its default controls, 48 kHz, identical MIDI and seeds:

| Question | Material | Letters | Levels |
| --- | --- | --- | --- |
| Does the body feel the finger's whole held force as the string slips off? | soft plucks (velocity 32-40) in the upper register, a dyad and a held note: steel G5-G6, gut E4-E5 | A the body starts from the periodic wave's first cell; B the causal release, the full held force unloading over the slip | common gain steel +16.0, gut +11.0 dB; then B -0.18 and -0.17 dB on whole-file RMS |
| Does a soft pluck follow the slip law? | a velocity ladder (12 to 127) on steel A4 and gut D4, then a G-major arpeggio at velocity 18-28 | A the release clamp on the product of the velocity and slip laws; B the clamp on the release velocity alone | B +0.38 and +0.24 dB on whole-file RMS; the soft notes' level is part of what is judged |

**What the measurements said** (each against A, before choosing).

- **Release:** wherever the slip is slow against the period, A's body took
  only part of the held force: 0.72 at A4 for a soft pluck, 0.21 at G6,
  0.08 at C8. B reproduces the slip model's causal response within 1e-9.
  Plucked alone at velocity 32, the first 20 ms of steel E5 to G6 rise by up
  to 4.8 dB (F6), gut by up to 2.6 dB (B4), almost all below 1 kHz; at
  velocity 89 and 127 within 0.2 dB, and above 8 kHz at every onset within
  0.15 dB.
- **Soft plucks:** A's clamp is reached by every pluck under velocity 49,
  which all let go alike (a bare steel A4's attack centroid 489 to 490 Hz
  from velocity 10 to 44). With B on the 0.13.1 branch, through the
  Performer, the steel A4 is 19.1 dB quieter at velocity 12, 5.4 at 24 and
  3.6 at 36, its first 50 ms' centroid 1392 to 669 Hz at velocity 12;
  velocity 49 to 109 is unchanged,
  harder plucks move under 0.4% in brightness. The 2026-10-28 verdict had
  licensed the velocity law within that clamp; the slip law added on
  2026-10-29 went inside it.

**Verdict.** The owner chose the candidates: "take candidate and push to
origin/main" (2026-11-09). The reply does not say whether the sets were
heard, so this records the owner's selection, not a listening score. The
sets stay in the project files (`aculyre/2026-11-09-pluck-release-ab/`,
`aculyre/2026-11-09-soft-velocity-ab/`), each with its key.

**What it licenses.** The causal unloading of the held force for every
release with a slip, and the release velocity held within the harpists'
0.2 to 5 m/s with the slip's 0.04 to 0.8 mm law outside that clamp. It does
not license reading the slip's geometric course with velocity as measured,
or a softest slip beyond 0.8 mm.

## 2026-11-08 — owner accepts the physical-model review candidates

The owner instructed: “use all candidates” after receiving the private
20-pair A/B review for Acustra, Aculele, Aculyre and Acukoto. This accepts
the B mechanisms in that review, including the combined physical/circuit,
output-calibration and stability fixes. It is the owner's selection, not an
inferred listening score or a claim of complete physical-model accuracy.

For this instrument the accepted combined DSP snapshot is `e793ef52de6450c7c97a55da46945937fd03ae9a`.
Existing isolated A/B files and their separate keys remain frozen. Earlier
integration clips do not roll the engine back to their intermediate pins.
The rejected axial-FIR prototypes and analytical ADAA alternative were never
part of the listening candidates. Full axial-source anti-aliasing is a new
investigation; its numerical accuracy and runtime still require validation.

## 2026-11-08: final digital output reserve (0.12.5 candidate)

The owner requested ordinary output levels without final overload. The
unchanged 0.12.4 signal path passed its sample-peak checks, but a 612-case
output sweep found +0.040 dB on an independent 8x reconstruction at the
supported 22.05 kHz/2x setting: steel pickup, repeated all-string MIDI chords,
at unity master volume. A 32x reconstruction with longer kernels converged
to +0.090 dB. The sample peak itself stayed below -1.5 dBFS.

The authorized correction is a final 0.6 dB reserve, providing about 0.5 dB
of measured margin and a -2.1 dBFS sample ceiling. Explicit +0.6 dB digital
calibration before the shared stage preserves nominal quiet level and the
unity master control. These gains surround the shared stage after physical
and circuit observations. They do not alter excitation, body gains, pickup
component values, microphone geometry, the shared stage or latency.

The existing normal/hard level bounds are retained and remeasured through
the production Performer and actual Reason patches. A supplemental maximum-
control reading above 0 VU is not itself digital clipping and did not set the
correction. Physical preamp saturation remains intentional circuit behavior.
Reconstructed-peak results are finite-case estimates, not a certified meter
or a universal true-peak guarantee. The isolated review audio preserves the
shipping baseline and native levels separately from RMS-matched listening
files. No publication or listening verdict has been received.

## 2026-11-08: piezo circuit through overload (0.12.4 candidate)

The owner explicitly requested proper circuit and physical modeling of the
piezo. The former 31 Hz-only electrical path was adequate for ordinary playing
but its blanket linearity assumption did not cover valid extremes: a baseline
gut six-string hard chord reached 13.63 N after the resonant seat and drove
the gain stage 0.45 dB beyond its positive rail. Larger simultaneous chords
also exceed the rails. The seat force, not the raw bridge force, must drive
the electrical element.

`PiezoCircuit.h` extracts Acustra's documented component-derived electrical
model, without a second saddle filter. It takes newtons on the element,
computes voltages, diode charge and amplifier limiting, and divides out the
fixed small-signal 0.251306 V/N only at the output. The existing digital
pickup gain remains outside. Microphone/room observations are delayed by the
same seven samples as the antialiasing pipeline; the Performer rounds that
delay up to whole host samples before decimation and reports it.

Independent node-circuit DC, AC, harmonic, overload and recovery fixtures,
plus latency, reset and block-partition checks, validate the approximation.
The circuit's physical constants remain the documented guitar reference.
The mechanical seat is still one-way; electrical backreaction's small bound
(below 0.11% stiffness here) does not establish a reciprocal seat model. No
new body calibration or unspecified circuit constants are introduced.

The candidate has separate ordinary/extreme one-change review audio. No
listening verdict or permission to publish has been received.

## 2026-11-08: capture does not change the player's force (0.12.3 candidate)

The owner requested physical energy-routing corrections and separate review
audio before publication. The microphone-baseline touch is now the physical
player's touch for every capture setting. PIEZO and its polarity change only
the observer; native and lever excitation, wave states and sympathy remain
bit-identical across microphone, blended and pickup capture.

The former pickup-specific force tables were presentation voicing. A steel
A4 at velocity 0.7 changed force from 0.352 to 1.169 N when only PIEZO changed
from zero to one. That feedback from recording choice into performer work is
removed. Historical tables remain source-compatible metadata and are ignored.
Their old per-pickup even-touch test is replaced by capture invariance; the
microphone touch and its evenness requirements remain.

Only fixed digital pickup gains are rebalanced: 0.744327071 / 0.851306602 /
0.545578595 for steel / nylon / gut, using the existing median-VU protocol on
native notes and chords at velocities 70/90/110. These are output trims,
not new body physics, string losses or measured sensor sensitivity. No
per-note output EQ is introduced. A one-change comparison is prepared
off-tree; no listener preference has been received.

## 2026-11-08: damping contact coordinates follow propagation (0.12.2 candidate)

The physical audit found native bass return taps clipped against the explicit
delay line, and stale taps after a bend shortened that line. The owner
authorized a bounded correction and a separate listening comparison, with no
publication before review. This entry records implementation, not a listening
verdict; no preference has been received.

`StringContact.h` uses the shorter mirror-equivalent separation of the current
full phase period. Both fractional kernels fit inside the live delay. Reading
and scattering use adjoint weights, so the contact removes wave energy. The
independent standing-wave/node and stored-wave-norm checks, plus engine checks
at 44.1, 48 and 96 kHz through two-semitone and octave bends, are in
`ContactPhysicsTests.cpp`. This does not claim an exact distributed stiff-string
contact, or resolve the separately documented polarization and bend-mechanism
limitations. See [validation](validation/contact-routing-2026-11-08.md).

## 2026-11-07: strings are tuned to what sounds a second after the pluck (0.11.0)

**What was decided.** Each string's two planes are tuned together so that
their mix, weighted by the power each puts into the body one second after
the pluck, sits on the note (`tuneByEar`, AculyreEngine.cpp). This is not a
listening verdict but an authored convention, recorded here because the
second is a chosen number: about when a player tuning by ear judges the
note and a tuner's reading has settled. The physics it stands in for is a
player's tuning pin, which the model had lacked: the loop was tuned to its
normal plane's open pitch, and with the one-diameter end correction (0.10.0)
the parallel plane, 2 to 5 cents flat and the one that sustains in the
treble once the heave has drained the normal plane, pulled the sounding note
flat. 0.7.7 had hidden the same flat by cutting the end correction to 0.12
diameters, at the price of every string's early decay.

**What was measured.** Every string and lever note of the three presets at
velocities 64 and 127, idle strings held (a resting hand, so no sympathetic
partial colours the reading), the strongest peak within 60 cents of the note
over 0.35-1.35 s, rms over the notes in cents (steel / nylon / gut, velocity
64): before, 1.71 / 2.30 / 1.35; power weighted at one second, 0.80 / 1.44 /
1.03; amplitude weighted at one second, 0.85 / 1.62 / 1.36; power weighted
at half a second, 1.01 / 1.58 / 1.04; amplitude at half a second, 1.01 /
1.67 / 1.34. The first candidate was kept by these numbers. The worst
strings after it: the steel F#4 lever note 3.0 cents flat, the nylon G#3
lever note 4.9 sharp (under the 205 Hz air mode), the gut E4 2.3 flat. A
weighting by the power each plane radiates over the whole note (no time
constant) was tried first and moved nothing (0.2 cents), since the normal
plane puts ten times the energy into the body and is gone in a tenth of a
second: the ear does not tune to it. With the idle strings ringing, their
partials near the note move the reading by up to 5 cents more (the nylon
A4 reads +5.7 against the A3's second partial), as a harp's do.

## 2026-11-07: the lyre harps' top is 3 mm spruce (0.10.0), chosen by ear

**What was decided.** The owner chose, by ear, a 3 mm spruce top for both
lyre harps (`lyreHarpBody`; the gut lyre is unchanged), over the 6 mm top
that 0.7.2 had chosen by the DR lyre harp's third-octave shape as a
stand-in for bracing. 3 mm is the thickness the sampled lyre harps are built
with. Its first top mode falls from 821 to 434 Hz and the air mode from 225
to 205 Hz (`RenderAculyreDemo --report 0`). Touch is evened again on it and
the gains re-levelled (the thinner top is louder).

**The listening test.** The steel README demo through the shipping path,
the same MIDI, seed, block size and controls for every letter,
level-matched on whole-file RMS to A (B +0.55 dB, C -6.14, D -5.59, E
-3.75; C to E not evened by touch). A was 0.9.0; B the one-diameter end
correction alone (the entry below); C B with a 3 mm spruce top; D and E B
with a 4 and a 5 mm Honduras mahogany top (Wood Handbook values). The owner
chose C.

**What the measurements said.** They did not settle it. On the DR harp's 16
strings (fundamentals' decay / partials 2-6, log2 rms; third-octave shape
over 0-0.3 / 0.3-1.5 s): A 1.63 / 0.75 / 5.0, 5.8 dB; B 0.92 / 0.61 / 4.9,
4.9; C 0.99 / 0.78 / 5.1, 5.5; D 2.24 / 0.72 / 4.7, 5.5; E 2.01 / 0.71 / 4.3,
5.7. On the Lyre Lyre's medium layer (eleven naturals G3-C5), partials 2-6
A 0.84, B 0.68, C 0.71, D 0.40, E 0.39; shape over 0-0.3 s A 10.9, B 10.9, C
5.6, D 6.5, E 8.7 dB; the sustain's spread over the naturals (the
recording's 2.5 dB) A 4.6, B 3.9, C 2.3, D 3.0, E 3.3 dB. So C moves the
body's colour and the evenness toward both recordings and scatters the DR
harp's per-string decays. D and E drop the top's first mode to 480-610 Hz,
and the strings near G5 lose their coupling (8 dB/s against the recording's
60): rejected. After evening, the shipped engine reads 1.02 / 0.81 / 5.1,
5.5 on the DR harp's 16 strings and 1.76 / 0.69 / 5.0, 5.5 on all 27 (A#4
rising on a two-plane beat), G3 at 11.2 dB/s against the recording's 8.9.

**What it licensed.** The 3 mm thickness, a dimension of the instrument,
not a fitted constant. The re-pluck test now reads 5 ms after the re-pluck,
not 25: the 434 Hz mode sits on A4 and by 25 ms returns the loud note's
energy to the stopped string (finger 2.45 at 5 ms, 3.54 at 25), which
measured the body rather than the finger.

## 2026-11-07: the parallel plane's end correction returns to one diameter (0.10.0), measured

**What was decided.** The plane parallel to the soundboard is again one
string diameter longer at the pins, Woodhouse's measured end correction
(Acta Acustica 90 (2004) 945, Sec. 4.3) that Acustra also ships. The 0.7.7
value of 0.12 diameters was drawn only to hold the sustained pitch within
half a cent of the normal plane's, a tuning target rather than a
measurement, and is withdrawn. With the planes that nearly degenerate, a
plucked string's two polarisations locked together and the early decay of
every string halved.

**What the measurements said.** Against the DR Plucked Lyre Harp on the
recording's 16 strings (`compare_lyre_harp_samples.py`, `--strings 55,81`),
decay rms log2(model/recording) of the fundamentals over 0.08-0.6 s was
0.98 at 0.7.5, 1.89 at 0.7.7 and 1.63 at 0.9.0; one diameter on 0.9.0 gives
0.92, partials 2-6 0.75 to 0.61, third-octave shape 5.0 / 5.8 to 4.9 / 4.9
dB. On all 27 strings the fundamentals move from 2.01 to 1.21, partials
0.72 to 0.58, shape 4.2 / 6.5 to 4.2 / 5.8. Per note (dB/s, recording /
before / after): G3 8.9 / 3.4 / 4.6, C5 46 / 7.0 / 13.6, F5 50 / 6.8 /
19.2, G5 60 / 19.6 / 50.7. Tuning still passes (worst 0.76 cents on the
steel harp, spread 0.36). The owner's Lyre Lyre library (a 10-string lyre
harp, three dynamic layers, `compare_lyre_lyre_samples.py`) agrees: partials
2-6 0.84 to 0.68 on the medium layer, and every natural G3-C5 decays faster
and nearer the recording; its fundamentals' rms is dominated by one note,
A4, caught rising on a two-plane beat. Ablations rule out the other 0.7.7
changes (the arched saddle removed: 1.67; the 4.1-cent tuning spread: 1.64)
and the 0.7.9 and 0.8.0 body changes (no back: 1.75; the soundhole at 0.5:
1.62). A braced top's lighter mass (a mass thickness of 3.5-4 mm on the 6 mm
top's stiffness) made it worse (2.66-2.75) and is rejected.

**What it did not license.** A braced top's lighter mass is rejected (above).
The Lyre Lyre's absolute brightness and level depend on its capture and
license no change. The top's thickness was left to a listening test (the
next entry).

## 2026-11-07: pluck strength is not fitted per string to the DR lyre harp's pitch, measured

**What was decided.** The owner chose to fit each steel string's pluck
strength to how sharp the DR lyre harp's notes start, the pitch glide that
tension modulation gives a harder pluck, and then to re-even the levels.

**What the measurements said.** Over the recording's three takes of sixteen
notes (G3-G#5), the fundamental's pitch from 20 to 80 ms against its pitch at
0.8-1.2 s ranges from -6.1 c (G#3) and -4.1 c (C4) to +14.8 c (G#4), and each
note repeats its own offset from take to take within 0.32 c (median SD).
Tension modulation can only start a string sharp, and its glide falls
monotonically with the string's energy, so offsets of both signs that repeat
note for note are the pull of the body's and the other strings' modes, not
the pluck's strength. The model shows the same kind of offset that force does
not move (G5 -11.5 c at pluck force 2, 4 and 6; A#3 -8.8 c at 2). Its
force-dependent part is small: from force 2 to 6 the 20-80 ms offset rises
by 4 c at G3 and C4 and by under 1 c at G4-A#4. Reaching the recording's
+8.1 c at G4 by force alone would take a force near 19 and 20 dB more level,
and the bass, where the recording never starts sharp, would need less than
it has. No per-string force is consistent with the recording, so none is
fitted and nothing ships.

**What it measured but did not license.** The recording's early pitch varies
from take to take by 0.32 c and the model's by 0.03 c (0.13 c at force 4,
0.25 c at 6). The recording's level over 30-330 ms rises about 9 dB from bass
to treble, where the evened model falls about 6 dB; a sample library's
per-note gain and microphone are unknown, so neither licenses a change.

## 2026-11-07: a re-pluck plays on the ringing string, and a plectrum tremolo alternates (0.9.0), chosen by default

**What was decided.** The owner asked that repeated plucks and tremolo on
one string sound natural and never repeat, respecting the instrument's
physics. A re-pluck had stopped the whole wave (finger, nail) or kept 0.3 of
it everywhere (plectrum). Now the contact acts at the pluck point, as the
hand's dashpot does: partial n keeps exp(-hold (1 - cos 2 pi n x)), the hold
for a finger the shortest Chadefaux et al. measured (56 ms, less when the
string was plucked more recently) in units of Laurson et al.'s 10 ms, for a
plectrum 2.15, which keeps Acustra's 0.3 on average. A plectrum re-striking a
sounding string alternates strokes, its upstroke's parallel plane flipped
as Acustra's strummed upstroke is. A letter-coded set (A 0.8.1, B 0.9.0;
steel finger and plectrum, gut finger and nylon nail tremolos on one string;
RMS-matched) was sent; B ships by the project's standing rule unless the
owner prefers A. The engine test's finger limit (1.5 times a fresh pluck)
assumed the whole wave stopped and now compares the finger with the plectrum.

**What it measured but did not license.** Over the DR lyre harp's three
takes of eight notes, the share of each attack's first 50 ms that does not
repeat from take to take is 0.19 at 3-8 kHz and 0.73 at 8-16 kHz, where the
model's fresh plucks give 0.07 and 0.52 (1-3 kHz 0.061 against 0.025, below 1 kHz 0.008 against 0.003). The
takes' pluck points scatter by 0.009 of the length (median), as the model's
do, so the gap is not where the finger lands. A finger's contact noise could
fill it, but no measurement gives its spectrum or level, so nothing ships.

## 2026-11-07: the player's body loss from Acustra (0.8.1), the owner's choice over the A-Z limit

**What was decided.** The owner pointed at Acustra's held-player body loss
for Aculyre. Its two strengths and four corners are authored (Acustra
Docs/decisions.md, 2026-10-22: shipped by ear over the A-Z limit as the
owner's product decision); the mechanism is supported by Le Carrou, Pate and
Chomette, JASA 146 (2019), and applies here because woodQ comes from a guitar
measured free. A letter-coded set (A 0.8.0, B with the loss; the three preset
demos and the steel single notes; RMS-matched, B trimmed +0.1 to +0.2 dB) was
sent. The candidate wins by the project's standing rule unless the owner
objects. On the DR lyre harp's notes the fundamentals' decay moves from 2.03
to 2.01 (log2 rms), the rest unchanged.

**What it licensed.** `playerLoss` in AculyreEngine.cpp, copied unchanged
from Acustra's PlayerBodyLoading.h, and the touch evened again. Nothing here
establishes the coefficients as player or lyre data.

## 2026-11-07: the box's standing waves, the air's mass, spruce's grain damping and a resting hand at a point (0.8.0), chosen by default

**What was decided.** Whether four changes, each grounded in published
physics rather than a fitted number, should ship: the cavity's standing
waves coupled to the plates (Morse and Ingard's rigid rectangular box), the
outside air's accession to inertia on each plate mode below coincidence,
spruce's loss by grain direction (Viala, Placet and Cogan, Journal of
Cultural Heritage 2020: 0.73 % along, 1.7 % across, 1.2 % shear, Picea
abies), and the sympathy hand as a dashpot at a point. A letter-coded set
(A 0.7.10, B the candidate; the three preset demos and the steel single
notes; RMS-matched, B trimmed -1.0 to +0.5 dB) was sent to the owner. The
project's standing rule takes the candidate unless the owner says otherwise,
so B ships by default, not by ear. On the DR lyre harp's notes the
fundamentals' decay moves from 2.11 to 2.03 (log2 rms, model over
recording), partials 2-6 from 0.84 to 0.73, the third-octave shape from
4.2 / 6.7 to 4.3 / 6.5 dB rms (first 0.3 s / after).

**What it licensed.** `WoodSpec` loss factors for spruce only (maple has
none published in all three directions), `BodySpec::holeAlong` (assumed
0.70 on the lyre harps), the cavity modes up to 4 kHz in the coupled
system, and the touch evened again. Nothing else: the candidates without a
measured number (a palm's width, the yoke's and the player's body's
damping, gauges inferred from the samples) were left out.

## 2026-11-03: the lyre harps' back is a vibrating 4 mm plate (0.7.9), chosen by ear

**What was decided.** Whether the lyre harps' soundbox back, rigid until now,
should be a plate that moves with the air in the box. A letter-coded
listening test (A the 0.7.8 engine, B a 4 mm clamped maple back, C a 3 mm
one; single notes and the shared phrase on the steel harp, the phrase on the
nylon harp; level-matched on whole-file RMS; touches re-evened for B and C)
was heard by the owner, who first kept B or C and called the difference
between them not big, and after listening again chose B. The direction and
the 4 mm are the owner's ear; the DR lyre harp agrees with 4 mm over 3 mm:
third-octave shape 4.72 / 5.03 dB rms against 5.90 / 6.45, and 4.55 / 5.15 for
the rigid back; the lyre harp phrase 11.5 against 12.4 (11.2 rigid)
([benchmark](validation/lyre-recordings-benchmark-2026-10-30.md)).

**What it licensed.** The back plate in `setInstrument` (`BodySpec`
`backThickness`, `backWood`; zero for the gut lyre's carved back), with the
touch evened again and the gains re-levelled to 0.7.8's level. Nothing
else: the recordings neither asked for the back nor ruled it out, and the
strings' long ring, which the owner also remarked on, is not the back's:
the steel and nylon fundamentals from B2 to G3 decay the same to 0.2 dB/s
with it, and the median over all strings moves from 7.4 to 7.7 dB/s
(0.6 to 2.5 s).

## 2026-11-03: the touch evened again for the 0.7.7 body (0.7.8), measured

**What was decided.** The even touch (README, Level) puts each string's first
300 ms on the straight line through every string's level, microphones and
piezo each by their own touch. The 0.7.7 arched saddle moved the body under
it, and the touch it shipped with had drifted to 0.94 / 0.76 dB (steel,
microphones / piezo), 0.87 / 0.56 (nylon) and 0.71 / 0.59 (gut) off the line,
inside the engine test's 1 dB but not what the touch is for. The touch is
re-derived by the engine test's own measure: every string's level at velocity
90, multiply each touch by the inverse of its distance from the line, scale
the strongest to 1, three rounds, round to two decimals. They now sit within
0.17 / 0.06, 0.51 / 0.05 and 0.07 / 0.06 dB. The gains follow so the
typical playing level is unchanged to 0.01 dB (outputGain 3.550 to 3.370,
5.696 to 5.285, 2.938 to 2.771; piezoGain 0.394 to 0.374, 0.386 to 0.398,
0.439 to 0.436).

**What it licensed.** Nothing beyond the touch: no engine or body change,
nothing chosen by ear. It is a voicing kept at the line its README states.

## 2026-11-02: exact 12-TET tuning alignment, arched lyre-harp saddle, and edge-extension / plectrum re-pluck fixes (0.7.7), measured

**What was decided.** Eight physical and tuning improvements across all three instruments:

- **12-TET hand-tuning precision (`setInstrument`)**: the seeded static random detuning `4.1 * tuning.gaussian()` (drawn from the 6-string Freesound 649925 recording's tuning errors) placed adjacent melody strings up to `13.4` cents apart (`G5` at `+6.9c` vs `A5` at `-6.5c`) and individual strings up to `8.9` cents off 12-TET. Tightening the standard deviation to `0.35` cents (matching a single string's half-cent tuning-pin repeatability) keeps every string within `0.50-0.76` cents of exact 12-TET while retaining a `0.30-0.36` cent organic spread between strings.
- **Parallel-plane end correction (`designPitch`)**: because `normalShare` is `0.25-0.30`, `70-75%` of the pluck energy is launched into the parallel plane, which also decays more slowly than the normal plane. Setting `parallelLength = length + diameter` detuned the dominant parallel waveguide `-2.0` to `-5.4` cents flat of the tuned normal waveguide, pulling the sustained note flat across the midrange and treble. Scaling the end correction to `0.12 * diameter` preserves gentle two-polarization beating while holding the parallel waveguide within `0.4-0.6` cents of the normal plane.
- **Series frame/bridge termination compliance in tension glide (`designPitch`)**: a steel string's axial stiffness $E A / L$ (`120-210 kN/m` on the bass strings) does not pull against infinitely rigid terminations; the wooden yoke, tuning pin, and floating soundboard bridge yield in series (`frameStiffness = 2.5e4 N/m`). Including the series termination compliance in `glidePerEnergy` reduces the early tension-glide pitch overshoot on the stiff steel bass strings (`B2-A3`) from `+5.2..+9.4` cents (`0.1-0.6 s`) to `+1.1..+3.0` cents (`+0.4..+1.9` cents in `0.5-1.5 s`).
- **Discrete-time bridge reflection phase (`reflectionLead`)**: replaced the continuous-time Lorentzian modal mobility and continuous-time bar impedance in `reflectionLead` with the exact discrete-time biquad velocity responses `mode.b0 * (1 - z^-2) / (1 + mode.a1 z^-1 + mode.a2 z^-2)` and discrete-time trapezoidal/backward-difference bar impedances at $z = e^{i\omega / f_s}$ so the loop's fractional delay accounts for the bilinear frequency-warping phase of nearby body and bar modes.
- **Dispersion refinement threshold (`refineDispersion`)**: tightened the second-order allpass pair break threshold from `5.0` to `2.0` cents and the 8-stage retry threshold from `3.0` to `1.5` cents, keeping every string's partials below 5 kHz within `1.37` cents on `Lyre Harp` and `2.57` cents across all presets and sample rates (`44.1-192 kHz`). Across all 70 strings of the three presets, RMS fundamental pitch error against 12-TET drops from `5.41 / 4.65 / 4.54` cents (`0.1-0.6 / 0.5-1.5 / 2.5-3.5 s`) to `1.15 / 0.80 / 0.49` cents on `Lyre Harp`, `3.53 / 3.82 / 4.14` to `0.60 / 0.45 / 0.55` cents on `Nylon Lyre Harp`, and `4.08 / 4.17 / 4.23` to `0.37 / 0.37 / 0.40` cents on `Gut Lyre`, and octave sympathetic selectivity (`C4 -> C5 vs D5`) rises from `25.8` to `40.2 dB`.
- **Arched soundbox bridge bar (`setInstrument`)**: on a soundbox lyre harp (`holeRadius > 0`), the bridge bar curves around the lower bout below the soundhole rather than sitting on a straight line at $x/a = 0.30$, which lies beside the $x/a = 1/3$ nodal line of every $m = 3$ plate mode in 4.3-7.0 kHz ($\sin^2(3\pi \times 0.30) = 0.0955$, a 10.2 dB suppression) and the $(2, n)$ notch around 1.4-1.5 kHz. Integrating the plate mode shapes along the symmetric zero-mean arc $x(u) = \text{bridgeX} + 0.12 a (u^2 - 1/3)$ preserves the even/odd coordinate parity and the $m = 1$ fundamental mode frequency (835 Hz, keeping the DR lyre harp fundamental decay match at 1.07 log2 rms) while restoring coupling to the $m = 2$ and $m = 3$ modes. Touch and `outputGain` (`3.550` on `Lyre Harp`) are re-evened and re-levelled to `-9.0 VU`.
- **Semitone above the highest string when `levers == false` (`setInstrument`)**: `extensionString` previously populated upper extensions only for `key > spec.midiNote + 1`, assuming the sharping lever would cover `spec.midiNote + 1`. With `levers == false` (the default), `G#6` (MIDI 92) on the 27-string harps and `F5` (MIDI 77) on the gut lyre were silent. Populating `extensionString` for `key > spec.midiNote` lets `spec.midiNote + 1` use the sharping lever when `levers == true` (`noteOn` checks levers first) and the stretched highest string when `levers == false`.
- **Plectrum re-pluck filter states and pitch changes (`Loop::scale`, `noteOn`)**: when `Technique::Plectrum` re-plucks a sounding string at the same pitch, `Loop::scale(0.3)` scales the Thiran, dispersion, and loss filter states alongside `line` and `pending`; when the re-pluck changes the string's lever or extension pitch, the old wave is silenced completely before retuning.

## 2026-10-31: 27-string lyre harps and every piano key at its own pitch (0.7.5), owner's choice

**What was decided.** Reason Studios' review heard no sound from the Rack
device: the keys a tester played lay outside the 16 strings. 0.7.4 folded
keys past the strings by octaves onto them; the owner rejected that ("we
should not map higher tones to lower notes"), asked first for the widest
version of each instrument and then for an artificial range past it, and
chose its extent among options put to them: the 88 keys of a piano, A0 to
C8, with keys past them silent.

**What it licensed.** The lyre harps take the widest lyre harp sold, 27
strings B2 to G6 (Pures Music); the gut lyre stays at its sixteen strings,
already past the reconstructions' six. Keys past an instrument's strings
play its lowest or highest string with the speaking length scaled to the
key at the string's own tension. That range is no instrument's, and the
README says so. No listening test chose any of it: it is a product
requirement, not a fidelity claim.

## 2026-10-30: the gut lyre is plucked at 0.11 (0.7.3), by measurement

**What was decided.** The gut lyre's pluck point, until now assumed to be
the DR lyre harp player's 0.27. The gut lyre recording (Freesound 191883)
was transcribed note by note and its 20-note melody replayed on the preset
(`Tools/compare_gut_lyre_phrase.py`, whose head states the protocol). Its
partials against the fundamental, medians over the notes, k = 2 to 12:

| pluck point | rms, model - recording (dB) |
| --- | --- |
| 0.09 | 4.7 |
| 0.10 | 4.0 |
| **0.11 (0.7.3)** | **3.5** (3.6 and 5.3 over two other draws of the body) |
| 0.12 | 4.2 |
| 0.16 | 7.4 |
| 0.20 | 9.4 |
| 0.27 (0.7.2) | 10.4 |

At 0.27 the 4th partial sat near the pluck's notch, 23 dB under the
recording's; at 0.11 the first notch moves to the 9th. A brighter release
could not stand in: the notch belongs to the point. The point is measured, so no listening
test chose it; an A/B pack (A 0.7.2, B 0.7.3, on the replayed melody) was
rendered for review and not committed. The owner kept the candidate
("use candidate", 2026-10-30). The decays do not move (partial 1
15.2 dB/s against the recording's 15.9; partials 2-6 27.5 against 37.5).
The strings were re-evened at the new point (the worst had moved 2.5 dB)
and the preset re-levelled: outputGain 2.711 to 2.938, piezoGain 0.307 to
0.439.

## 2026-10-30: the lyre harps' top is 6 mm (0.7.2), adopted unheard

**Verdict.** Asked to keep 6 mm (the candidate, B), go back to 3 mm or try
5 mm, with the lyre harp phrase's disagreement and the bass decays'
(lyre-recordings-benchmark-2026-10-30) in front of them, the owner chose
the candidate ("use candidate", 2026-10-30). Whether they listened to the
top-thickness A/B first is not recorded.

**What was decided.** The lyre harps' top thickness, an assumed dimension
(3 mm). On 2026-10-29 fifteen tops from 2.5 to 5 mm scattered the DR
harp's decay rms with no trend, one draw of the body each. With 0.7.0's
per-mode radiation and 0.7.1's pair, and averaged over four draws of the
top's irregularities (the seeded scatter of its mode frequencies and
radiation signs), a trend shows:

| top | shape rms, 0-0.3 / 0.3-1.5 s (dB) | decay rms, fundamentals / partials 2-6 |
| --- | --- | --- |
| 3 mm (0.7.1) | 5.6 / 6.7 | 1.41 / 0.57 |
| 4 mm | 5.7 / 6.9 | 1.50 / 0.65 |
| 5 mm | 5.1 / 6.1 | 0.97 / 0.65 |
| **6 mm (0.7.2)** | **4.6 / 5.2** | **1.07 / 0.65** |
| 7 mm | 5.1 / 4.2 | 1.02 / 0.73 |
| 8 mm | 5.8 / 4.9 | 1.33 / 0.67 |

6 mm is best over the first 0.3 s; after it 7 and 8 mm fit better, but
they lose the attack, and 7 mm the partials. The partials 2-6 lose 0.08 against 3 mm, as
on 2026-10-29: the bass strings' partials now ring on (11 to 16 dB/s
against the recording's 18 to 30). The top is unbraced, so the thickness
also stands for a real top's bracing; the bridge admittance it gives,
scaled by the A4 string's impedance, peaks at -36 dB and runs -53 to -66
by octave, inside a lever harp's measured range (Woodhouse 2021, Fig. 4),
where the 3 mm top peaked at -25. The first top mode moves from 467 to
835 Hz; the shipping draw's sides still correlate 1.00 / 0.90 / 0.34 /
0.53 by octave from 0.8 kHz.

The heavier top radiates 8.4 dB less on steel and 9.6 on nylon, made up in
outputGain (3.519, 4.738); the piezo hears 3 and 2.2 dB more, taken out of
piezoGain (0.363, 0.352). The lyre harps have 109 modes below the limit
instead of 234, and the steel phrase renders in the same time or less.

**The other lyre harp recording disagrees.** Replaying the lyre harp
phrase (Freesound 649925, its eight notes D4 to B4 transcribed by onset
and pitch, velocity 90, the demo renderer's defaults), the long-term
third-octave shape from 200 Hz to 10 kHz sits 7.5 dB rms from the
recording's on 0.6.5, 8.1 on 0.7.1 and 11.2 on 0.7.2: the 6 mm top leaves
its notes' fundamentals, 294 to 494 Hz, 8 to 15 dB short where that
recording is strong. Over four draws, 3 to 6 mm read 8.4, 8.8, 9.9 and
11.1 (each on 0.7.2's touch). The two harps are different instruments, the
DR pack has 48 plucks against the phrase's eight, and a 3 mm top with no
bracing would not carry sixteen steel strings at 55 N, so 6 mm ships; but
the recordings do not agree on the body, and the owner's ear decides
between the A/B set's letters.

**A measurement fix on the way.** The even-touch test (and the tool that
evens it) set the pickup blend and plucked at once, so for the first
10 ms the blend still glided from the microphones: the piezo's touch was
evened on a mix whose leak moved with the two output gains. Raising
outputGain exposed it. The test now runs one idle block first, which
takes the controls at once; the piezo touches are re-evened on all three
instruments (the gut lyre's had been 3.5 dB uneven by the piezo alone),
and the gut lyre's piezoGain rises from 0.260 to 0.307 to stay with its
microphones.

**Listening test.** A 0.7.1, B 6 mm, at the Rack's defaults and the
microphones alone (the gut lyre at the defaults only, as only its piezo
moved): `aculyre/listening-tests/2026-10-30-top-thickness/` in the project
files. B ships unheard under the owner's standing rule.

## 2026-10-30: the microphones are a 17 cm pair (0.7.1), adopted unheard

**What was decided.** How alike a soundbox mode's signs are at the two
microphones. They had been drawn apart, as if the microphones heard
unrelated parts of the top at any frequency; on the DR lyre harp's notes
the dry sides correlated 0.73 from 0.8 to 1.6 kHz, and from -0.3 to 0.7
over three other draws of the body, where the recording reads 0.95 (a
pair hears a top much smaller than a wavelength as one source).

**What ships.** The two signs are alike with the probability a pair 17 cm
apart (ORTF's spacing, a recording convention, not fitted) at 0.5 m gives
from the van Cittert-Zernike transform of the top's radiating strength
across its width, sin^2 averaged over its modes: a Hann window's
transform, sinc(x) / (1 - (x/pi)^2), x = k w s / 2r. The draws per mode
are the same four, so the body is unchanged.

| DR lyre harp, steel, dry | recording | 0.7.0 | 0.7.1 |
| --- | --- | --- | --- |
| side correlation 0.8-1.6 / 1.6-3.2 / 3.2-6.4 / 6.4-12.8 kHz | 0.95 / 0.64 / 0.42 / 0.19 | 0.73 / 0.77 / 0.51 / 0.48 | 1.00 / 0.98 / 0.64 / 0.44 |
| side difference, same bands (dB) | 0.9 / 1.7 / 1.9 / 2.0 | 3.6 / 2.3 / 2.3 / 2.2 | 0.3 / 0.5 / 2.1 / 1.6 |
| shape rms, 0-0.3 / 0.3-1.5 s (dB) | | 5.5 / 6.4 | 5.1 / 6.6 |
| decay rms, fundamentals / partials 2-6 | | 1.42 / 0.64 | 1.42 / 0.57 |

Over four draws of the body, the pair's shape rms averages 5.6 / 6.8
against 5.9 / 6.9 with the signs drawn apart, so the shape gain is mostly
the draw; the correlation's is not (0.99 to 1.00 at 0.8-1.6 kHz on every
draw). The pair runs about 0.2 too correlated from 1.6 to 6.4 kHz: a
uniform top (sinc alone) gives negative correlation from 3.2 kHz, further
off, and a wider pair (30, 60 cm) changes the mids little. The lyre harps'
touch is re-evened (it had moved up to 1.4 dB) and their output gains
raised 1.2 and 1.3 dB to -9 VU; the gut lyre's touch moved under 0.2 dB.

**Listening test.** The radiation set's phrases, A 0.7.0 and B the pair,
at the Rack's defaults and microphones alone, trimmed to A's RMS (-0.13 to
+0.07 dB): `aculyre/listening-tests/2026-10-30-microphone-pair/` in the
project files. B ships unheard, as the owner's standing rule has the
candidate win unless they say otherwise.

## 2026-10-30: each mode radiates by its own efficiency (0.7.0), adopted unheard

**What was asked.** An eight-hour pass on sound quality, authenticity,
microphones and behaviour, calibrated and benchmarked against the
recordings the owner shared (the DR Plucked Lyre Harp pack).

**What ships.**

- **Each mode's own radiation efficiency.** Below coincidence every mode had
  radiated Maidanik's average over a band (Crocker and Price, JSV 9 (1969)
  469, Eq. 38) for one coincidence frequency of the whole top. Each now
  takes Wallace's integral for its own simply supported shape in a baffle
  (JASA 51 (1972) 946), less its net volume's share, which stays a
  free-field monopole as before; the edge and corner share of a mode below
  its own coincidence keeps Maidanik's doubling for clamped edges, the form
  chosen on 2026-10-28. An orthotropic top's modes across the grain reach
  the air's wavenumber from 4.2 kHz on the spruce, so a band's modes
  radiate very differently: taken one by one they average 2.5 to 6 dB more
  from 0.6 to 4.8 kHz than the band average did. Only supersonic modes
  are capped at 1; capping the doubled subsonic ones too lost the 3 to 6 kHz
  gain and left the shape after 0.3 s 0.3 dB further from the recording than
  0.6.5.
- **Each mode keeps its energy at 1x.** The bilinear transform, prewarped to
  a mode's frequency, keeps its peak but narrows its band by sin(2x)/2x at
  x = w/2fs: 2 dB of a 12 kHz mode's energy at 48 kHz, 3.8 dB at 16 kHz. Each
  mode's radiation is scaled so the sampled mode radiates the continuous
  one's energy below Nyquist. 10 to 16 kHz at 1x against 4x: steel -0.62,
  nylon -1.05, gut +0.24 dB (0.6.5: -1.65, -1.50, -0.91; with the first
  change alone -2.40 and -2.69 on the lyre harps, past the 2.5 dB the tests
  allow). Not the strings' loss filters (at 4x they lose more from 10 to
  16 kHz, not less) and not the bar's bends (a rigid bar keeps the gap).

**What the measurements say** (DR lyre harp, every string alone at velocity
0.7, 44.1 kHz, `Tools/compare_lyre_harp_samples.py`; band correlation and
side difference from both channels over each note's first 1.5 s):

| | 0.6.5 | 0.7.0 | recording |
| --- | --- | --- | --- |
| shape rms, 0-0.3 s / 0.3-1.5 s | 5.9 / 6.2 dB | 5.5 / 6.4 dB | |
| 1 kHz third-octave, 0-0.3 s, from the recording | -6.8 dB | -1.3 dB | |
| 5 and 6.3 kHz, 0.3-1.5 s, from the recording | -7.8, -10.9 dB | -13.6, -14.0 dB | |
| sides' difference 400-800 Hz, median note | 5.3 dB | 0.9 dB | 0.7 dB |
| sides' correlation 0.8-1.6 / 1.6-3.2 / 3.2-6.4 kHz | 0.87 / 0.91 / 0.90 | 0.73 / 0.77 / 0.51 | 0.95 / 0.64 / 0.42 |
| decay rms log2, fundamentals / partials 2-6 | 1.23 / 0.50 | 1.42 / 0.64 | |

The partials' decays by band are unchanged (the strings are), but at the
microphones a note's partial is the sum of several modes' paths, and the
reweighting moves single notes' fits: C5's and C#5's partials 2-6 now read
27 and 28 dB/s against the recording's 14 and 13 (0.6.5: 19 and 23).

**Tried and not shipped.**

- **A spaced pair that hears each mode by its shape.** Two microphones
  0.3 m apart, 0.5 m from the top, each mode's pressure there from the
  Rayleigh integral over its shape and the soundhole as a piston, its sign
  from the phase: on the symmetry line, at two offsets and at 0.4 m apart,
  1 to 6 kHz fell 4 to 14 dB further short of the recording and the shape
  went to 7.6 to 9.6 dB rms. A point in front of an ideal rectangular top
  sits in the nulls of its edge radiation, which a real top's irregular
  shape fills.
- **Another top.** Fifteen tops from 2.5 to 5 mm and 80 to 100% of the
  size, a beech top (Thomann's TLH-16 listing) and a 3 or 12 g bar: the
  fundamentals' decay rms scattered from 0.81 to 1.95 with no trend in
  either dimension, so the DR harp cannot pick a body.
- **An instant release.** 2 to 3 dB more from 4 to 10 kHz on the DR harp's
  notes, but nothing says its player plucked harder than velocity 0.7.

Also checked: the first three partials' slow fluctuation (the polarisations
beating) matches the recording's (residual 0.86, 1.5 and 1.1 dB against
0.5, 1.4 and 1.7). Roosebeck's published 16-string set (D3 to E5: .010 to
.018 plain, .024 and .028 wound) is thinner than the model's gauges where
they share notes, which would leave the treble strings further from the DR
harp's inharmonicity, not nearer; the gauges stay.

**Listening test.** Each instrument plays every string up the scale, a
slow tune and a rolled chord, at the Rack's defaults (room 100 %, piezo
50 %) and with the microphones alone; 48 kHz, 1x, matched on whole-file RMS
(trims -0.10 to +0.53 dB). In the project files
(`aculyre/listening-tests/2026-10-30-radiation/`).

| Letter | Engine |
| --- | --- |
| A | 0.6.5 as shipped (756a714) |
| B | each mode's own efficiency, touch re-evened and gains re-levelled |
| C | each mode's energy at 1x |
| D | both, as 0.7.0 ships |

**Not heard before shipping.** D ships under the owner's standing rule to
take the candidate; the owner's pick replaces it.

**What it licenses.** Each mode's radiation by Wallace's integral for its
shape, with the clamped doubling below its own coincidence, and the energy
correction at every rate. It does not license reading the microphones' seeded
signs as a placement, or the 1 kHz agreement as a measured body.

## 2026-10-30: three realism steps (0.6.5), adopted unheard

**What was asked.** One more pass of smart, audible realism improvements,
about three, benchmarked against the DR lyre harp, without costing CPU.

**What ships.**

- **The finger's release takes its slip's band.** The 0.053 ms a fingertip
  slip lasts (0.04 mm accelerating evenly to 1.5 m/s) had been used as the
  exponential's time constant, which has unloaded only 63% when the slip
  ends and passes a third of the band of a force let go over that time. A
  linear unloading over T is 3 dB down at 0.443 / T, so the exponential
  takes T / 2.78, 0.019 ms. The faster release moves velocity's effect up
  the spectrum, so the softest slip moves from 0.2 mm (the shortest of ten
  harpists' slips in music, held there because longer ones left the
  strings darker than any recording) to 0.8 mm, the middle of the 0.5 to
  1.2 mm most of their slips fell in (Chadefaux, Le Carrou and Fabre 2013,
  Table V). From velocity 64 to 127 a steel E4's 6th and 10th partials gain
  4.9 and 5.2 dB against the fundamental (0.6.4: 6.3 and 5.9).
- **The hand stops a string at a point.** Release had stopped a let-go
  string with a loss spread over the loop, fading every partial alike. The
  playing hand is now a dashpot where it last plucked, damping partial n as
  sin^2(n pi x / L), at the same rate on average over the partials; the
  partials with a node near the touch ring on briefly. Where the hand
  touches is authored. The palm (mute) and the resting hand (sympathy)
  keep the spread loss.
- **Steel's bending loss at Acustra's fitted value.** Acustra's joint refit
  to guitar recordings found 7.8e-4 (its candidate C); Acustra ships 2.3e-3,
  70% of the way to 0.003, chosen by ear on a guitar. Aculyre's plain steel
  takes C. The wound G3 keeps its own loss.

**What the measurements say** (DR lyre harp, every string alone at velocity
0.7, `Tools/compare_lyre_harp_samples.py`; 0.6.4 against 0.6.5):

| | 0.6.4 | release alone | release + loss (0.6.5) |
| --- | --- | --- | --- |
| shape rms, 0-0.3 s | 6.5 dB | 6.2 | 5.9 |
| shape rms, 0.3-1.5 s | 7.4 dB | 6.9 | 6.2 |
| 4-8 kHz partials, 0-10 ms, from the recording | -10.2 dB | | -8.4 |
| 3-10 kHz, 0.3-1.5 s, from the recording | -8.0 to -14.5 dB | | -4.6 to -10.9 |
| decay rms log2, fundamentals / partials 2-6 | 1.22 / 0.49 | | 1.23 / 0.50 |

The hand leaves the DR comparison untouched (its notes are never stopped).
On the listening phrase below, after the rolled chord is stopped, the steel
lyre harp's 1-4 kHz stands about 9 dB over 0.6.4's for half a second: the
partials the touch leaves. The CPU is unchanged: the three preset demos
render in the same time within a few percent. Tests, levels (-8.8 to -8.9
VU) and the even touch hold; the 1x top octave stays 1.0 to 1.6 dB under
4x.

**Tried and not shipped.** Both recordings show the strings from A4 up 1.9
to 3.8 times as inharmonic as the model's. Shortening them by 15% and
thickening them by 17% at the same tension matched the DR harp's B, but
the stiffer strings lost 4 to 7 dB from 3 to 10 kHz after 0.3 s, the gap
above, and B alone cannot tell length from gauge. It stays a known gap.

**Listening test.** One phrase on the steel lyre harp and the gut lyre at
the Rack's defaults (room 100 %, piezo 50 %): eight short plucks the hand
stops, a D4 at velocity 40 to 127, and a rolled G chord rung two bars and
stopped; 48 kHz, matched on whole-file RMS (every trim within 0.08 dB). In
the project files (`aculyre/listening-tests/2026-10-30-realism/`).

| Letter | Engine |
| --- | --- |
| A | 0.6.4 as shipped (5ad3d46) |
| B | the release alone, with the 0.8 mm softest slip |
| C | the hand at a point alone |
| D | steel's bending loss alone (on the gut lyre identical to A) |
| E | all three, as 0.6.5 ships |

**Not heard before shipping.** E ships under the owner's standing rule to
take the candidate; the owner's pick among A to E replaces it.

**What it licenses.** The slip's band as the release's time constant, the
0.8 mm softest slip and the touch at the pluck point as shipping behaviour
until the owner hears the set, and Acustra's fitted bending loss for plain
steel. It does not license refitting the bending loss to the DR harp, or
reading the softest slip or the hand's place as measured.

## 2026-10-29: velocity and pluck variety (0.6.2), adopted unheard

**What was asked.** Keep velocity's loudness but make the model react to
it more, and make the initial pluck softer and different on every hit.

**What the measurements said.** From velocity 64 to 127 the steel E4's 6th
and 10th partials gained only 2.5 dB against the fundamental: the measured
release law reaches the harpists' fastest slip near velocity 110, and at
medium strength the fingertip already lets go in 0.03 ms. On the
microphones the attack is not harder than the DR lyre harp's: over the
first 10 ms its partials sit 3 to 11 dB further under each note's 0-300 ms
energy than the recording's. With the Rack's new 50 % piezo the 8-16 kHz
partials of the first 10 ms stand 1.4 dB over the recording's (piezo
alone, 4.6). A note's three takes varied about as the DR harp's do: level
0.73 against 0.99 dB, brightness over 2.5 kHz 0.91 against 1.04, the comb
the pluck point leaves 3.2 against 1.5 (`compare_lyre_harp_samples.py
--takes`), so the measurement does not call for more variety; the owner
did.

**What ships.** Three changes, the last two at the owner's request:

- The release follows each pluck's drawn force through the D^1.2 law. The
  code's own reasoning (one harpist's release velocity scatters 25%, the
  displacement 14%) had left that share out.
- A softer pluck slips further, from the lab's 0.04 mm at velocity 127 to
  0.2 mm at velocity 0, the shortest of ten harpists' slips in music
  (Chadefaux, Le Carrou and Fabre 2013, Table V), geometrically with
  velocity: authored between two measured slips. Velocity 64 to 127 now
  moves those partials 6.3 and 5.9 dB; velocity 127 is unchanged.
- The slip's own scatter doubles to 40%: a note's takes now vary 1.9 dB in
  brightness, between the DR harp's 1.0 and two sampled ukuleles' 3.6 to
  4.0.

The piezo's attack is left as it is: the strip's resonance was chosen by
ear (2026-10-28) and the blend is the owner's default. Touch and gains were
re-evened and re-levelled to -9 VU. Not heard before shipping: it ships
under the owner's standing rule to take the candidate, with a listening set
(A 0.6.1, B this, C a softest slip of 0.5 mm, D this with the 20% scatter)
for the owner to hear: the steel lyre harp at the Rack's defaults (room
100 %, piezo 50 %), six A4s at velocity 90, a D4 ladder from 30 to 127 and
an arpeggio, trimmed to A's whole-file RMS by +0.02, +0.07 and +0.02 dB.
Through the room and the piezo the variety is smaller than on the engine
alone: the six A4s' first 50 ms vary 0.75 dB in brightness over 2.5 kHz
in B against 0.63 in A.

**What it licenses.** The lengthening slip and the 40% scatter as shipping
behaviour until the owner hears the set; neither is measured, and neither
licenses moving the release outside the harpists' measured slips.

## 2026-10-29: owner feedback on 0.6.0, adopted unheard

**What was asked.** The owner heard the Rack build and reported that the
picking styles had no audible impact, that the piezo had no polarity
choice, and asked for the gut lyre's range to be extended artificially to
a complete one, and for Room 100 % and Piezo 50 % by default.

**Techniques.** At velocity 90, 0.6.0's nail and plectrum (releases of
0.035 and 0.025 ms, apexes rounded over 1.2 and 0.8 mm, all authored) sat
within 2 dB of the finger in every third-octave band. A nail's or a
plectrum's hard edge has no flesh to slip along, so both now let go at
once, and the plectrum meets the string at 0.40 of the finger's distance
from the bridge, the reach Acustra fitted on picked archtop recordings
(its FittedPhysicalData.h, 2026-09-25). The finger, chosen by ear, is
unchanged. This was not heard as an A-B: it ships under the owner's
standing rule to take the candidate over the baseline. The engine tests
now hold the pick's 3rd to 6th partials 6 dB or more up on the finger's
against the fundamental (10.9 dB) and both edges' top octaves 1.5 dB or
more up (nail 2.7, pick 10.8). The nail stays near the finger: no
physical difference between them is left to draw on but the release,
and a fingertip already lets go in 0.03 ms at that velocity.

**Gut lyre.** An owner request, not a reconstruction: sixteen strings, D3
to E5 in G major, so with the levers every note from D3 to F5 plays. The
six strings keep their pitch, length and gauge; F#3 and C4 take the same
50 cm and 37 N, and from E4 up the lengths shorten to hold D4's stress.
The touch is evened again on both pickups and the gains re-levelled to
-9 VU.

**Piezo polarity and defaults.** `PlayingControls::piezoInverted` flips the
piezo's sign; the engine's default stays as wired. Room 100 % and Piezo
50 % are the Rack device's defaults, product configuration in the
adapter; the engine's own controls and its -9 VU calibration are
unchanged.

**What it licenses.** The instant release for both hard edges and the
plectrum's reach as shipping behaviour, until a listening test or a
measured lyre pluck says otherwise. It does not license reading the nail
or the plectrum as measured.

## 2026-10-29: the finger plucks at 0.27, chosen by ear

**What was decided.** Where the finger plucks by default. Two recorded
players disagree. The lyre harp phrase's player (Freesound 649925) plucks
four of its eight notes at 0.46 to 0.50 of the string from the bridge,
which set 0.47 (the entry below). DeadRobot's DR Plucked Lyre Harp plucks
each of its 16 strings three times at 0.25 to 0.32, median 0.27 over the 48
plucks ([benchmark](validation/dr-lyre-harp-benchmark-2026-10-29.md)).
Each point is defensible, so the steel lyre harp was heard at both: seven
single notes, G3 to G5 at velocity 90, then the lyre harp demo phrase, A
the shipping 0.47 and B 0.27 with the touch re-evened and the gains
re-levelled, B trimmed -0.49 dB to A's whole-file RMS, with the DR harp
playing the same seven notes beside them.

**Chosen by ear: B.** The owner judged B better. All three instruments now
pluck at 0.27, each with its touch re-evened on both pickups and its gains
re-levelled to -9 VU.

**What the measurements say.** On the DR harp's notes, each at equal power,
0.27 keeps the steel lyre harp's third-octave shape nearer the
recording's: 6.2 against 7.6 dB rms over the first 0.3 s, and 7.0 against
8.2 after it, with the partials' decays about the same (rms log2 of model
over recording 0.54 against 0.57). On the phrase, 0.47 had kept nearer
(5.3 dB rms against a quarter's 7.2). The measurements split, so the ear
chose. As shipped, with the bar's bends corrected (below), 0.27 sits 6.3
and 7.0 dB rms from the DR harp's shape and its partials 0.51.

**What it took.** At 0.27 the steel lyre harp's 10-16 kHz at 1x fell
2.62 dB under 4x, past the 2.5 dB the engine tests allow. The bar's bends
now hold their stiffness at every rate (`AculyreEngine::setInstrument`),
where the highest had erred soft below their resonance; that leaves it
2.20 dB under, and the limit is unchanged.

**What it licenses.** 0.27 as the finger's default. The nylon harp and the
gut lyre were not heard at it: they follow by the standing assumption that
they are played as the steel harp is, which a listening test of their own
could overturn. This replaces the open pick of question 9 below (a quarter,
0.35 or 0.47); 0.27 lies next to its quarter. It does not license treating
0.27 as one player's measured habit on a nylon harp or a gut lyre, or
moving the Rack device's nail and plectrum patches.

## 2026-10-29: the finger plucks near the middle of the string

**What was decided.** The default pluck point (the POSITION control) was a
quarter of the way from the bridge (0.22 on the gut lyre), taken from one
CC0 lyre harp A4 (Freesound 722897) that lacks its 4th and 8th partials.
Two other measurements put players further along: nine concert harpists
pluck at 0.33 to 0.385 of the string (Chadefaux et al., JASA 131 (2012)
844, Fig. 7), and the player of the lyre harp phrase the model is checked
against (Freesound 649925) plucks four of its eight notes at 0.46 to 0.50.
The pluck point is now 0.47 on all three instruments, the phrase's player's;
the touch is re-evened on both pickups and the gains re-levelled to -9 VU.

**What the measurements say** (eight seeds, both microphones summed):

| | quarter (0.25) | 0.47 |
| --- | --- | --- |
| phrase's long-term spectrum, 200 Hz-10 kHz, rms from the recording's shape | 7.2 dB (6.8-7.5) | 5.3 dB (5.2-5.5) |
| its 630 Hz band (the D4's and E4's second partials), over the recording's | 22 dB | 10 dB |
| 1.25-5 kHz against the recording | 0.8 dB short | 3.9 dB short |
| partials 2-10 on the phrase's five cleanest notes, mean from the recording's | 10.9 dB | 8.7 dB |
| 10-16 kHz at 1x from 4x, steel / nylon / gut | -1.85 / -1.49 / -1.02 dB | -2.25 / -1.42 / -0.60 dB |

At 0.47 the even partials a quarter kept, and the recorded player's plucks
leave out, come down: the shape matches better on every seed, and the
partials on the cleanest notes. The quarter's closer 1.25-5 kHz level had
come from those partials, so 0.47 leaves the rest of the model 3.9 dB short
there, the shortfall Known gaps puts in the assumed body, the microphones
or the recording. Before the bar's bends were matched in z (same day), 0.47
left the steel lyre harp's 10-16 kHz 4.9 dB under 4x at 1x, past the 2.5 dB
the engine tests allow; it now passes every test unchanged.

**Not yet by ear.** Three readings were defensible (question 9 on the
listening page: A the quarter, B 0.35, C 0.47). C went to main under the
owner's standing instruction to accept candidates, as the recommended
option once it passed the tests; the owner's pick is still open, and
choosing A or B replaces it. The gut lyre has no recording of its own
pluck point: it is assumed to be played as the lyre harps are.

**What it licenses.** A mid-string default for the finger. It does not
license moving the Rack device's nail and plectrum patches, which keep
their own points, or treating 0.47 as measured on a gut lyre.

## 2026-10-28: the finger plucks at a point

**What was decided.** The finger's pluck had been rounded by a Gaussian 5 mm
wide, the 2 cm a harpist's finger touches at most (Chadefaux et al., JASA 131
(2012) 844, Table V). The paper gives the 2 cm as an upper bound, finds the
low-pass it implies negligible and takes the pluck as a point
(Sec. IV.A.5); the string leaves the fingertip's edge wrapped round it only
over its kink angle, a few hundredths of a radian. The finger is now a point.
The nail's and the plectrum's authored edges stay.

**What the measurements say.**

- **Lyre harp phrase** (Freesound 649925, eight seeds): the shortfall from
  1.25 to 5 kHz falls from 1.34 to 0.96 dB at the shipping quarter pluck.
  With each note at the pluck point fitted to it, it falls from 3.7 to
  3.2 dB, and from 6.3 to 10 kHz from 5.5 to 4.0 dB.
- **Diagnostic, not shipped:** an instant release as well would still leave
  that per-note shortfall at 2.3 dB from 1.25 to 5 kHz, so most of it is not
  in the pluck.
- **Listening phrase**, RMS-matched: +0.3 dB at 2 kHz, rising to +1.4 dB
  (steel), +2.0 (nylon) and +2.4 (gut) by 10 kHz.
- **Contracts:** the even touch, the levels (within 0.1 VU of -9) and the 1x
  top octave hold unchanged; the gut lyre's 10-16 kHz at 1x comes from
  -1.78 to -1.18 dB of its 4x sound.

**Not yet by ear.** Two readings were defensible: the finger's widest
contact and the paper's point. The point went to main under the owner's
standing instruction to accept candidates and push improvements to main. The
pair is on the listening page (A the 5 mm contact, B the point); choosing A
undoes it.

**What it licenses.** A point contact for the finger. It does not license
narrowing the nail's or the plectrum's edges, which stay authored.

## 2026-10-28: the soundbox radiates by Maidanik's clamped-panel efficiency

**What was decided.** Below the top's coincidence frequency each mode's edge
and corner radiation had come from an efficiency of 0.28 sqrt(f / fc), a
coefficient nobody had sourced, stepping to 1 at coincidence. It is replaced
by Maidanik's average over a baffled plate's corner and edge modes, as
Crocker and Price correct it (JSV 9 (1969) 469, Eq. 38), doubled for
clamped edges as Maidanik gives a clamped panel (ibid., p. 484), capped at 1.

**Not by ear.** Two published forms were open: simply supported edges, and
the clamped doubling. The model already takes its plate's frequencies as
clamped (Warburton), a top glued to its box, so the clamped form is the one
consistent with it. The measurements agreed, against the simply supported
form, with the steel lyre harp phrase over eight seeds (Freesound 649925):

| | today's curve | simply supported | clamped |
| --- | --- | --- | --- |
| 1.25-5 kHz against the recording | 0.8 dB short | 1.9 dB short | 1.0 dB short |
| 6.3-10 kHz against the recording | 1.8 dB short | 1.4 dB short | 1.0 dB short |
| worst string off the register's line, steel / nylon / gut (mics) | 0.45 / 0.17 / 0.18 dB | 1.70 / 1.63 / 0.97 dB | 0.46 / 0.37 / 0.18 dB |

Through the shipping path, matched on whole-file RMS, the clamped form moves
each instrument's phrase by under 1 dB below 5 kHz and adds 2.2 to 2.7 dB
around 6.3 kHz on the lyre harps and 2.4 dB around 5 kHz on the gut lyre,
where the old curve sat up to 6 dB under it before its step. The output
gains were re-levelled to -9 VU (+0.1, +0.2 and -0.3 dB). No listening test
was run.

**What it licenses.** The published clamped-panel efficiency below
coincidence and 1 at and above it. It does not license a factor other than
Maidanik's two, or Maidanik's peak at coincidence, which an orthotropic top
spreads between its two directions' coincidences (4.2 and 15 kHz on the
spruce).

## 2026-10-28: the steel lyre harp's G3 is wound, and the 0.6.0 round is heard as a whole

**What was decided.** Two more questions on the listening page, 48 kHz
24-bit, matched on whole-file RMS:

| Question | Material | Letters | Trims on the candidates (dB) |
| --- | --- | --- | --- |
| Should the steel lyre harp's lowest string be wound? | steel, room on: G3 alone medium then hard, a G3 B3 D4 G4 arpeggio, then G3, D4 and G4 together; only G3 differs | A plain steel 0.022 inch; B nickel-wound 0.024 inch, as Roosebeck's 16-string set winds its G3, with D'Addario's unit weight for that gauge (NW024) and Acustra's wound core (0.38 mm) and losses (friction 2.25e-4, bending 0.0175) | B +0.21 |
| Is this round better as a whole? | each lyre's demo phrase as a freshly loaded instrument plays it, room on | A main (0.5.0); B the 0.6.0 branch with the six verdicts above and this round's fixes | steel +1.21, nylon -1.93, gut +0.68 |

**What the measurements said** (against A, before choosing).

- **Wound G3:** B = 1.8e-4 against 8.5e-4, so the 10th partial sits 16
  cents sharp of harmonic instead of 71 and the 20th 61 instead of 254.
  B has 9 dB less from 3 to 8 kHz over the first quarter second and, from
  0.5 s on, 7 dB less from 1 to 3 kHz and 25 dB less above 8 kHz. Its
  octave, in tune with the G4 string ringing along, holds 8 dB more at
  392 Hz from 0.5 to 2 s; A's, 3 cents sharp of G4, beats against it.
  Tension 57.6 N against 57.2, and every string's touch stays within 0.5 dB
  of the register's line by either pickup.
- **The round:** against the lyre harp recording's phrase (Freesound
  649925), the steel lyre harp's treble from 1.25 to 5 kHz falls 0.5 dB
  short in B and 8.0 dB short in A.

**Verdict, by ear.** The owner chose B on both, with no note on what still
sounds off.

**After choosing.** With G3 wound, the lyre harp phrase falls 0.9 dB short
of the recording from 1.25 to 5 kHz over the eight seeds (0.6 to 1.4),
where it fell 0.5 short with the plain G3: G3 is not played in the phrase,
but the plain string, ringing in sympathy, had filled the 1.25 kHz band
2.3 dB more than the wound one does. The recorded A4's partials read as
before (4.5 dB under over the first 45 ms, 6.7 over by 100-200 ms).

**What it licenses.** A wound G3 on the steel lyre harp with a published
unit weight and Acustra's wound-string losses and authored core. The set it
follows is for a harp tuned from D3, which winds its four lowest strings;
winding more than G3 here, or a different gauge, needs its own source. The
round's B confirms the six verdicts above heard together; it is not a
verdict on any one of this round's fixes.

## 2026-10-28: six listening verdicts for 0.6.0 (piezo, stereo, finger, body, bar, dynamics)

**What was decided.** Six open questions about the 0.6.0 sound, each heard on
its own against today's engine (A) on a listening page, one mechanism
changed per question, 48 kHz 24-bit, matched on whole-file RMS:

| Question | Material | Letters | Trims on the candidates (dB) |
| --- | --- | --- | --- |
| Piezo strip flexes under the bar? | steel, piezo alone: six plucks G3-A5, a rolled chord, a fast figure, a loud octave | A rigid force sensor; B the strip flexing, Acustra's element scaled to the bar's length | B -0.07 |
| Each string from its place along the bar? | steel, microphones: all sixteen strings up and back, G3 and A5 in turn, a rolled chord | A each mode's sign and weight drawn per microphone; B a symmetric microphone pair | B +0.17 |
| How quickly the string leaves the finger? | each lyre harp: repeated A4s, chords, an arpeggio, repeated G3s | A 0.10 ms (authored); B 0.053 ms (harder fingertip); C 0.27 ms (pad) | steel B -0.10, C +0.75; nylon B -0.10, C +0.68 |
| How long the body's modes ring? | each instrument, velocity 90: every string held a second, then a chord | A Q 40 at 300 Hz, 32 at 1 kHz, 18 at 4 kHz, 12 at 10 kHz; B 10 at 2 kHz and 9 at 10 kHz; C 23 at 300 Hz and 1 kHz; D both | B/C/D steel +0.06/+0.57/+0.72, nylon +0.04/+0.40/+0.47, gut +0.08/+0.16/+0.33 |
| Bridge bar bends or stays rigid? | each instrument: a rising scale at velocity 90, a chord | A rigid; B a free-free maple beam, seven bends on the harps, two on the gut lyre, touches re-evened | steel +2.42, nylon +2.96, gut +0.42 |
| How much tone follows velocity? | each instrument: D4 at velocity 20 to 127, soft and loud arpeggios and chords | A an authored law, less than twice as quick from softest to hardest; B release velocity as harpists' (Chadefaux et al., JASA 131 (2012) 844, Sec. III.B.1), a 25-fold range | steel -0.09, nylon -0.07, gut -0.11 |

**What the measurements said** (each against A, before choosing).

- **Piezo B:** +1.7 dB at 4 kHz, +4.9 at 6.3, +8.1 at 8, +7.0 at 10, then
  -3.2 at 12.5 and -12.7 at 16 kHz; unchanged below 3 kHz.
- **Stereo:** A leans 3.5 dB left over the file; B balances to 0.1 dB with
  G3 9 dB left and A5 8 dB right, but is thinner in mono and 2.6 dB darker
  against the lyre harp recording's treble.
- **Finger:** from 2 to 5 kHz B is 1.2-2.2 dB brighter and C 1.6-3.6 dB
  darker. On the recorded A4 (Freesound 722897) the 3rd, 5th, 6th, 7th and
  10th partials over the first 45 ms sat 14.5 dB further under the
  fundamental than the recording's with A, 11.9 with B.
- **Body:** B lowers the worst partial standing over its neighbours from
  16.6 to 14.3 dB on steel and 16.0 to 12.4 on nylon; C brings the steel A4's
  decay from 38 to 26 dB/s (a recorded A4: 30).
- **Bar:** the spread of spectral tilt across strings falls from 1.8 to
  1.5 dB on steel and 1.6 to 1.1 on nylon; the recorded A4's partials come to
  10.9 dB under (from 14.5); about twice the CPU.
- **Dynamics:** B is 2-6 dB darker above 2 kHz at velocity 30-40 and 1-2 dB
  brighter at 100-127, nearly the same at 60-80. At the softest plucks its
  slip reaches a millisecond, longer than the release model was built for.

**Verdict, by ear.** The owner chose piezo B, stereo A, finger B, body D,
bar B and dynamics B. The bar is a second bending bar. 0.3.0's (f209037)
folded the bar into the plate's modes by Rayleigh-Ritz, each string driving
them at its own point, and sounded much like the rigid bar; this one keeps
the plate's modes and adds the bar's own free bends below the top's highest
mode as junction coordinates beside heave, rock and sway.

**After combining.** The six were heard one at a time; together, with every
string's touch re-evened by each pickup and the output gains re-levelled to
-9 VU, the steel lyre harp phrase (Freesound 649925) falls 0.5 dB short of
the recording from 1.25 to 5 kHz over eight seeds (5.0 dB before), and the
recorded A4's partials sit 4.5 dB under over the first 45 ms but 6.7 dB over
by 100-200 ms. The steel lyre harp renders at 162-172 us per 64-sample block
at 1x, against 81-84 before.

**What it licenses.** The flexing piezo strip with Acustra's element
stiffness per metre of bar; per-microphone drawn signs and weights (the
symmetric pair stays out); the fingertip's 0.053 ms release and the measured
velocity law for every technique's release, within the model's 0.4-10 times
clamp; body Qs at the guitar bridge's lower quartile below 1 kHz and median
above 2 kHz; and the bending maple bar. It does not license moving the body
Qs outside that measured spread, retuning the piezo resonance by ear, or
calling the nail's and plectrum's release times measured.

## 2026-10-27: five realism changes ship, with the lyre harp phrase's 4.1-cent tuning (0.4.0)

**What was decided.** The owner asked for five audible steps towards the real
instrument, including natural randomness grounded in reality. Each of the
five rests on a published measurement or a recording:

- **Nylon and gut damping.** Woodhouse and Lynch-Aird's fit to measured harp
  strings (Acta Acustica 105 (2019) 516) replaces estimated loss values.
- **Re-pluck stop.** A finger or nail re-plucking a sounding string stops
  it first: a harpist's finger holds the string 56-431 ms (Chadefaux et al.,
  JASA 131 (2012) 844, Table II).
- **Pluck scatter.** Plucks scatter in point, force and angle as nine
  harpists' did (same paper, Fig. 7, Fig. 8 and Table VI).
- **Slip scatter.** The release time scatters by the share of the release
  velocity's spread that the displacement does not explain (Fig. 8).
- **Hand tuning.** Strings sit off their notes by the spread measured between
  the six strings of a lyre harp phrase (Freesound 649925), 4.1 cents. That
  spread is a pinning, and the kanklės tune's 1 cent is the other defensible
  one.

**What the measurements say.**

- **Nylon and gut damping:**
  - The nylon bass is darker and decays faster: G3's centroid falls from 585
    to 488 Hz, and its fundamental decays at 12.8 dB/s instead of 8.1.
  - The nylon treble is brighter: G5's centroid rises from 1336 to 1493 Hz.
  - The gut lyre is brighter: D4's centroid rises from 794 to 975 Hz.
- **Re-pluck stop:** a soft finger re-pluck of a loud A4 leaves 1.1 times a
  fresh pluck's string energy 25 ms later, against 32 times before.
- **Pluck scatter:** 2000 drawn plucks match the published spreads within 2%.
- **Lyre harp phrase:** replaying the phrase (Freesound 649925), the scatter
  and the re-pluck stop leave its 1.25-5 kHz shortfall 0.6 dB larger on
  average over eight seeds (8.0 against 7.4 dB). That is within one seed's
  range of the other.

**Listening test.** All three instruments play one phrase: repeated notes, a
chord, an octave, an arpeggio and repeated bass notes. The renders are 48 kHz
and matched on whole-file RMS. The set and its key are in the project files
(`aculyre/listening-2026-10-27-realism/`).

| Letter | Engine |
| --- | --- |
| A | 0.4.0 at 1x as shipped (117b9b5) |
| B | the re-pluck stop alone |
| C | all five, 4.1-cent tuning spread (81d56a4) |
| D | the nylon and gut damping alone (not on steel, which it leaves unchanged) |
| E | all five, every string exactly in tune |
| F | the pluck and slip scatter alone |
| G | all five, 1-cent tuning spread |

**Verdict, by ear.** The owner heard C, E, F and G as much alike, and chose
C, which already shipped. All four carry the pluck scatter. C, E and G differ
only in the tuning spread, so the ear did not separate 0, 1 and 4.1 cents on
this phrase. C keeps the spread measured on the lyre harp phrase.

**What it licenses.** All five changes as measured, with the 4.1-cent tuning
spread. It does not license tuning any spread by ear beyond measured values.

## 2026-10-27: the exponential pluck release ships; the bending bridge bar does not (0.3.0)

**What was decided.** Which of two changes aimed at the steel lyre harp
sounding too dark against recordings Aculyre keeps: the pluck's held force
unloading exponentially as the string slides off the finger (instead of a
wider Gaussian rounding the apex), and a bridge bar that bends with the top,
each string driving it at its own point (instead of one rigid bar that
averages the top's modes away above a kilohertz).

**What the measurements said.** Replaying a lyre harp phrase (Freesound
649925) note for note, the model's mean shortfall from 1.25 to 5 kHz in
1/3-octave long-term spectra was 10.0 dB for 0.2.0, 7.6 dB with the release
alone, 7.9 dB with the bar alone and 5.4 dB with both. The bar also made the
steel A4 decay faster (50 against the recording's 30 dB/s; 43 without it) and
the gut lyre (23-27 against 18 dB/s), and it doubled the CPU with every string
ringing. One unmeasured recording ranks the candidates; it does not
calibrate them.

**Listening test.** Steel lyre harp (the recording's phrase, then a sweep
over all 16 strings) and gut lyre, 48 kHz, matched on whole-file RMS:

| Letter | Engine |
| --- | --- |
| A | 0.2.0 as shipped (35e6f44) |
| B | both changes (f209037) |
| C | the bending bar alone |
| D | the exponential release alone (d3b9481) |

**Verdict, by ear.** The owner chose C or D, which sounded much alike to
them, over A and B. Between the two, D ships: it matches C's treble
measurement, keeps the decay rates closer to the recordings and costs no
CPU. The bar is kept in Git history at f209037 for when a measured lyre
body can tell whether its coupling is right.

**What it licenses.** The exponential release as the pluck model for every
technique. It does not license the release times, which stay authored.
