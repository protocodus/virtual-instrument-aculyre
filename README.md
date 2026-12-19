# Aculyre

Aculyre is an experimental physically modelled lyre, forked in method (not in
code history) from [Acustra](https://github.com/protocodus/virtual-instrument-acustra):
a row of open strings, each a pair of stiff-string waveguides, all ending on
one bridge bar that stands on a modal soundbox, so idle strings ring in
sympathy. It plays three instruments: a modern 27-string steel lyre harp, the
widest sold, the same harp strung in nylon, and a gut lyre after the
Anglo-Saxon reconstructions, extended from their six strings to sixteen.
Every key of a piano, A0 to C8, sounds at its own pitch: past the strings,
the lowest or the highest string is stretched to the key. It is a feasibility prototype: there is no plug-in and no
release. A Reason Rack Extension adapter plays it from the private
`protocodus/reason-rack-extensions` repository (source only, not yet built
against the SDK).

## Audio demos

One phrase per preset, each written for what its instrument is played for and
rendered from [`Docs/audio/midi/`](Docs/audio/midi) through the shipping
Performer as a freshly loaded instrument plays it: its own playing controls,
the lowest oversampling and no trim. There is no main build yet, so
`RenderAculyrePresetDemos` renders them locally and they are committed from
that render (see Build).

<!-- audio-demos-begin -->

| # | Preset | Demo | Length | Peak |
| --- | --- | --- | --- | --- |
| 1 | Lyre Harp | [01-lyre-harp.wav](Docs/audio/01-lyre-harp.wav) | 12.0 s | -8.6 dBFS |
| 2 | Nylon Lyre Harp | [02-nylon-lyre-harp.wav](Docs/audio/02-nylon-lyre-harp.wav) | 11.9 s | -10.5 dBFS |
| 3 | Gut Lyre | [03-gut-lyre.wav](Docs/audio/03-gut-lyre.wav) | 9.8 s | -6.7 dBFS |

<!-- audio-demos-end -->

### More demos

Three things the preset demos do not show, each played from its phrase in
[`Docs/audio/midi/more/`](Docs/audio/midi/more) through the Lyre Harp:

- [Single notes](Docs/audio/more/01-single-notes.wav): C4, G4, C5 and G5
  plucked once each under the pedal and left to ring, so each note's decay
  and the idle strings ringing in sympathy stand alone.
- [Glissando](Docs/audio/more/02-glissando.wav): a sweep up the strings from
  G3 to A5 and back down, then a rolled C major chord.
- [Dynamics](Docs/audio/more/03-dynamics.wav): A4 alone from the softest
  pluck to the hardest, velocity 25 to 127, damped between.

`Tools/render_demo_set.sh <build> <out>` renders a wider listening set from
the same phrases and from `Docs/audio/midi/comparison/`, none of it
committed: the single notes without sympathetic strings, the glissando on the
nylon harp, one phrase on all three presets side by side, and the A4 of the
reference recording below, dry.

## Version history

- **1.0.1** (source candidate) — Carries what landed after 1.0.0 and was
  not yet in this ledger: four physical-realism mechanisms, all on by
  default and switchable for listening through `PhysicalRealismConfig`
  (C, a slip pulse at the pluck's release and the strings' axial pull on the
  tie bar; D, a 24.5 x 39.6 cm lyre-harp soundbox with a 148 Hz air mode, its
  re-evened touch and piezo gains and a compliance law for soft finger
  slips; E, a raised sharping lever's pin grazing the string on hard plucks;
  F, a 17 cm pair of studio cardioids with proximity and near-field cues on
  the microphone path), none of them yet chosen by ear; and the G-1 Sustain
  latch and G#-1 momentary Damp keyswitches. Fixes F's microphones, which
  had been wired inverted: with them the Normal piezo blend cancelled the
  microphones in the low mids and Inverted added, the reverse of the
  documented wiring (steel phrase at Piezo 50 % with F alone: 5.5 dB under
  the microphones alone, now 2.4 dB, 1.0.0's 2.5 dB). With all four on, D's
  box leaves that phrase's piezo and microphones nearly uncorrelated
  (+0.03), so the blend reads 3.0 dB under them either way, but single notes
  still add or cancel by up to 0.7 in correlation. The microphones or the
  piezo alone are unchanged. C's slip pulse for the nail and the plectrum
  had been 3.0 and 7.7 dB weaker under 2x and 4x oversampling than at 1x;
  it is now the same at every rate (48 kHz unchanged), and so is C's tie-bar
  pull, which had risen 6 dB under 2x and 12 dB under 4x oversampling. E's
  lever pin now only takes energy from the string, sends the body no more
  than the string lost, and stays clear of every pluck at velocity 0.83 or
  below, as designed (it had taken 0.4 dB at 0.60 and 1.3 dB at 0.75 and
  added up to 3.8 dB of 3-10 kHz on hard lever chords); at velocity 1 it
  now trims a C#4 by 0.014 dB, and five lever notes' touch gains, evened
  against the old pin, are evened again. A Note On at velocity 0 is now
  that key's Note Off (the G#-1 Damp key included), and a held Damp key
  stays held when the realism set changes.
- **1.0.0** (2026-12-18) — First 1.0.0 release, pinning `External/ProtocodusDSP`
  at `v0.105.0` (`58bc6e2`) and folding in the `0.13.25` candidate:
  `ParaunitaryScatter` default-on room diffusion and `PlayerLoadedQ` body
  damping (`v0.101.1`–`v0.102.0`), plus the `+0.25 dB` Gut Lyre pickup trim
  (`0.498173655` to `0.512718936`) so all three presets' typical finger levels
  stay within 1 dB between microphones and piezo (`-10.6..-10.9 VU` mics,
  `-11.0..-11.4 VU` piezo) and hardest chords remain below `0 VU` /
  `-1.5 dBFS`. Includes the re-rendered README audio demos and verified 88-key
  (A0–C8) true-pitch, Release, ASan+UBSan+`float-cast-overflow`, scalar-lane,
  and freestanding `-fno-builtin` (`arm64` + `x86_64`) checks.
- **0.13.24** (source candidate) — ProtocodusDSP 0.37.0 improves the
  precision of the exponential calculations used in the string model.
  Three of six 48 kHz demos changed slightly near the end. The largest
  difference was 12 steps in 24-bit PCM. The new shared dispersion
  calculation selected the same tuning coefficients across seven rates.
  The controls, presets and session format are unchanged.
- **0.13.23** (source candidate): at 2x and 4x oversampling the output
  decimator is now flat to 20 kHz at 44.1 kHz hosts, where it was 1.1 dB
  down at 19 kHz and 7.6 dB at 20 kHz. It is the kernel chosen for Ceres
  (cutoff .5 of the host rate, Kaiser beta 9.04 from Kaiser's formulas for a
  20 kHz to fs - 20 kHz transition), with the same 31-sample latency, and
  folds at most -90.8 dB into 0-20 kHz. A measured correction, not a by-ear
  choice: on a koto phrase through the same kernels the two differ by a
  signal 61 dB under the music. 1x is unchanged, so every demo is
  byte-identical.

- **0.13.22** (local candidate): the string loops' 1st- and 2nd-order Thiran
  fractional-delay filters now run in `H(1) = 1` difference form
  (`tx2 + a1*(tx1 - ty1) + a2*(x - ty2)` / `tx1 + a1*(x - ty1)`), eliminating
  cancelling-term rounding impulses during quiet pitch bends and tension-glide
  retunes (re-using `ProtocodusDSP` v0.26.0 pin `2fcb6b8`). Across the README
  demos, Gut Lyre changes by at most -121.6 dBFS peak (-151.8 dBFS RMS) and
  Nylon Lyre Harp by -138.5 dBFS peak (-153.3 dBFS RMS); Lyre Harp and the
  More demos are bit-identical.

- **0.13.21** (local candidate): stiff-string plucks now follow Woodhouse's
  static compliance `1 / (1 + B n^2)` at fixed applied force
  (`PickBendingProfile.h`, `PluckRelease.h`), the owner's choice on an A/B/C
  listening set against 0.13.17 and 0.13.20 ([decisions](Docs/decisions.md)).
  The cell-integrated screened corner response rounds the sharpest high-partial
  transient edge on stiff bass plucks and rapid re-plucks without altering the
  release time `tau`, DC balance, or bridge-force continuity.

- **0.13.20** (source candidate): loud chords peak up to 0.6 dB higher now
  that the redundant ±0.6 dB output trim/reserve is removed and
  `kTruePeakLimiter` enforces the -1.5 dBFS ceiling directly (up from
  -2.1 dBFS, with the guard compressor and limiter acting 0.6 dB later);
  quiet playing keeps its nominal level. Replacing the local SIMD pair type
  with `ProtocodusDSP::math::Double2` alters floating-point FMA/rounding
  accumulation order in the bare engine by at most -128 dB relative to peak
  across single notes (inaudible); adopting
  `IntegerFactorDecimator::PrepareSymmetric` in `Performer`'s stereo
  decimator also alters rounding order at 2x and 4x oversampling (`1x`
  factory demos do not pass through the decimator).

- **0.13.18** (source candidate) — The stereo room now uses ten directional image-source reflections and a diffuse tail shared with Acustra and Aculele. Its low end decays in 1.1 seconds and its 4 kHz band in 0.45 seconds. The first floor reflection reaches both microphones at 4.6 ms. The Gut Lyre pickup gains 0.10 dB to keep its factory level within 1 dB of the microphones.

- **0.13.17** (2026-11-23): the piezo's thump is half as loud (owner: "lower
  the new bass-y thump by 50%"). The strip hears half of each pluck's held
  force come off; the other half is pressed back on it as the wave reaches
  the bridge, so it stays silent until then and the strings on it are
  unchanged. Under 63 Hz the piezo falls 6 dB, 3 dB at 100 Hz, nothing above
  160 Hz; the gut lyre's piezo gain comes up 0.2 dB to stay within 1 dB of its
  microphones. The microphones are bit-identical.
- **0.13.16** (local candidate): holding the sustain pedal across an instrument
  change now sustains notes when returning to the original instrument after
  its 20 ms fade. Lifting the pedal releases them normally. When two instruments
  have played the same MIDI key, each key-up releases its matching press in order.

- **0.13.15** (local candidate): another 7% less CPU on the harps and 5% on
  the gut lyre, the owner's choice on an A/B set ([decisions](Docs/decisions.md)).
  The soundbox now keeps only the modes within 60 dB of the strongest in its
  real-time path: 145 of the harps' 289 and 156 of the gut lyre's 219. On
  its own that left the steel harp's B2 6.25 cents flat late in its decay,
  so the bridge keeps the stiffness the dropped modes gave it below their
  resonances, and B2 reads 5.50 cents flat where 0.13.14 read 4.75. The
  steel A5 and the F#6 lever note are plucked a little harder to stay on
  the even-touch line. The median 64-frame callback of steady dense playing
  falls from 75.9 to 70.7 µs on the steel harp and from 50.0 to 47.5 µs on
  the gut lyre (79.7 and 51.4 µs in 0.13.13), in a Reason-like build on a
  4-core Xeon development machine.

- **0.13.14** (local candidate): about 5% less CPU on the harps and 2% on
  the gut lyre, the owner's choice on an A/B set ([decisions](Docs/decisions.md)).
  Soundbox modes more than 70 dB below the strongest in peak bar mobility or
  peak radiated pressure now leave the real-time junction and modal bank,
  where 0.13.7 kept every mode within 80 dB: 188 of the harps' 289 modes
  stay (224 before) and 198 of the gut lyre's 219 (211). The output nulls
  against 0.13.13 at 51 to 65 dB under the signal, and the median 64-frame
  callback of steady dense playing falls from 79.7 to 75.7 µs on the steel
  harp and from 51.4 to 50.3 µs on the gut lyre, in a Reason-like build on a
  4-core Xeon development machine. A 60 dB cut would have saved 11% and 9%,
  but it left the steel harp's B2 6.25 cents flat late in its decay, past
  the 6 cents the tuning check allows.

- **0.13.13** (local candidate): lower CPU where the blocks were worst, every
  sample unchanged. Switching instrument, and the host's audio reset, cleared
  every delay line in full on the audio thread, 9 MB on a harp, and took
  0.4 ms warm and up to 1.5 ms cold inside one host block. That was the worst
  block of the nylon harp's and gut lyre's demos, which the Performer starts
  by fading in from the steel harp: 22% to 27% of a core at 256 frames on a
  4-core Xeon development machine. A reset now clears only what a read can
  reach, as a fresh instrument plays, in 7 µs to 15 µs, and those worst blocks
  fall to 4.6% to 8.3%. On the CI runner the worst block of the demos and
  the stress phrase is 7.8% (run 15, 0.058x realtime), where run 5 had put
  the nylon harp's first notes at 12.6%, so the 10% ceiling now holds and
  is no longer a Known gap. Every sample of 24 Performer scenarios is
  byte-identical to 0.13.12 in a Reason-like and a native build.
  [Measurements](Docs/benchmarks/cpu-reset-2026-11-16.md).

- **0.13.12** (local candidate): the
  piezo no longer opens every pluck with a step no string made. A pluck
  starts with the finger's held force already on the bridge, and the
  soundbox was given it as resting there, but the piezo's seat and its
  preamp were not: on the piezo the whole held force arrived as a step at
  the note-on, 0.9 ms before the released wave reaches the bridge on the
  steel D3, and that step's overshoot was the loudest sample of the note
  (0.63 against 0.40 for the wave's own plateau, velocity 110). The seat and
  the preamp now take the held force as resting on them, so the piezo is
  silent until the wave arrives, and what it hears of the release is the
  force coming off the strip, a thump under 100 Hz its preamp passes: on the
  single notes at half piezo the 20-100 Hz band rises from 53 to 25 dB under
  the file's level, on the gut lyre's demo from 41 to 24 dB under. The meter
  reads the thump too (typical finger playing by the piezo alone rose 0.55,
  0.60 and 1.92 dB on the steel, nylon and gut instruments), so each
  `piezoGain` comes down by that much and each piezo reads where it did
  against its microphones; its strings sound that much quieter. The
  microphones are bit-identical to 0.13.11's, and so are the README demos,
  which play them alone. The owner chose it over 0.13.11 on an A/B set
  ([decisions](Docs/decisions.md)).

- **0.13.11** (local candidate): the engine sleeps again after a phrase.
  From 0.13.7 the soundbox's single-precision modes kept a 24 kHz residual
  around -130 dBFS once every string had died away, so after a phrase the
  engine often never slept, a key held or not, on every build (Windows CI
  caught it on a held gut A3). Once the strings have died away the modes now
  sum in double precision, and the tail sleeps when 0.13.6's did: after a
  phrase over every third string, with the middle string's key held, in
  29.0, 23.5 and 10.5 s on the steel, nylon and gut instruments, where
  0.13.10's harps never slept. The settled tail can leave a dead string's
  wave standing exactly still, and under a full palm mute its loss filters
  then fell into subnormal numbers; their state is now zero 300 dB under a
  pluck. While any string sounds nothing changes: the README demos, the More
  demos and the listening set render bit-identical to 0.13.10's but for the
  single notes without sympathy, whose strings all die before the end; that
  render differs only in the residual, -135 dBFS RMS.

- **0.13.10** (local candidate): the gut lyre's piezo reads its
  microphones' level again for typical finger playing. The slower slip had
  left it 0.83 dB under (0.57 in 0.13.7), and 1.9 dB under on the Rack's
  full-room Gut Lyre patch, so turning PIEZO up there dropped the level.
  The gut lyre's nail and plectrum read up to 0.83 dB louder by the piezo;
  by the microphones, and on the harps, nothing changes.

- **0.13.9** (local candidate): the nail and the plectrum keep 0.13.7's
  level again. 0.13.8 re-pinned the output and piezo gains for the finger's
  new slip, which raised the nail and the plectrum 0.9, 0.4 and 0.7 dB on
  the steel, nylon and gut instruments and pushed a Rack pick patch's piezo
  out of balance. The gains are back where 0.13.7 pinned them, and the
  finger's own share of the force (`fingerForce`, 0.89, 0.84 and 0.87)
  carries the owner's 80% and the level the slip took, so typical finger
  playing still reads -10.9 VU. The four touches 0.13.8 re-evened move those
  notes on the nail and the plectrum too, by up to 1.7 dB.

- **0.13.8** (local candidate): a hard finger pluck no longer lets go like a
  nail. The hardest pluck's string slips 0.2 mm along the fingertip, the
  shortest slip ten harpists made in music, in place of a lab
  measurement's 0.04 mm; the softest still slips 0.8 mm. From velocity 100
  up the finger had sat within 0.5 dB of the Nail below 4 kHz; on the Lyre
  Harp patch it now sits 3.5 to 3.9 dB under it from 2 to 16 kHz at
  velocity 100 and 1.7 to 3.4 dB at 127, and a steel melody at velocity 88
  to 112 is 2 to 3 dB softer from 2 to 8 kHz (chosen by ear over a 0.5 mm
  slip). The finger also plucks at 80% of the force a nail or a plectrum
  takes, at the owner's request: typical finger playing reads -10.9 VU
  where it read -9, 1.9 dB quieter. Four touches were re-evened and the
  output and piezo gains re-pinned for the new slip; Nail and Pick pluck as
  before, but the gains made them up to 0.9 dB louder (undone in 0.13.9).

- **0.13.7** (local candidate): owner-selected soundbox and soft-pluck updates
  ([decisions](Docs/decisions.md)). Below velocity 64 a finger pluck's slip
  release now follows each string's calibrated `touch` (`touch^-1.2`, capped
  at `3.2` below velocity 40 and reaching `1.0` smoothly at velocity 64),
  halving the gut lyre's velocity-32 note-to-note spread (`2.37` to
  `1.30 dB rms`, worst outlier `5.06` to `3.06 dB`) while letting the harps'
  softer-touched upper strings slip off slower and warmer (`1.42` to `1.75`
  and `1.38` to `1.84 dB rms`); velocity 64 to 127, Nails and Plectrum are
  unchanged. Soundbox modes more than 80 dB below the strongest in peak bar
  mobility or peak radiated pressure leave the real-time junction and
  `ModeBank` (`232`, `232` and `216` padded mode slots kept out of `289`,
  `289` and `219`, null `-57.5 dB` under the 9.6 s phrase while setup tuning
  and piezo conductance keep every mode), and `ModeBank` holds its scaled
  shapes in single precision (`17 KB` in place of `34 KB`) and accumulates bar
  force and bar pull four modes to a vector (`Float4`) around 64-bit `double`
  resonators (null `-91.5 dB`). Together they cut another 16.2%, 16.0% and
  3.6% of Rack-like steady `dense` instructions on the steel harp, nylon harp
  and gut lyre (11.9%, 11.7% and 1.6% natively) and 17.8%, 18.8% and 3.6% off
  median `1x dense` calling-thread callback time in Rack-like (16.4%, 17.6%
  and 6.8% natively)
  ([measurements](Docs/benchmarks/cpu-optimization-2026-11-14.md)).

- **0.13.6** (local candidate): lower CPU across all three instruments with
  every rendered sample bit-identical across all 72 probe cases, plus
  correctness fixes for ARM64 subnormal exceptions, crossfade note-off
  ownership, mid-note lever-off pitch bends, standalone `prepare()`, and
  mixed-parity `ModeBank` packing. In the Rack-like build steady `dense`
  playing takes 9.2%, 9.4% and 13.2% fewer retired instructions on the steel
  harp, nylon harp and gut lyre (6.9%, 7.2% and 10.3% natively), and median
  calling-thread callback time drops 8.1%, 8.2% and 15.2% in Rack-like
  (4.9%, 5.1% and 9.8% natively)
  ([measurements](Docs/benchmarks/cpu-optimization-2026-11-14.md)). With
  flush-to-zero off on ARM64, the subnormal thresholds no longer raise
  `FE_UNDERFLOW` when squaring a small signal (`Aculyre.Denormals` 36/36);
  `AculyrePerformer::noteOff` releases fading engines as well as the active
  one so a note released across an instrument switch never latches `held`;
  turning `levers` off while a raised string rings under pitch bend drops
  cleanly to the open pitch at the current bend; standalone
  `AculyreEngine::prepare` keeps prior `setControls` state when switching
  sample rates; and `setInstrument` records `ModeBank::oddEnd` only after the
  odd parity pass.

- **0.13.5** (local candidate): two fixes. A key above the highest string
  opens at its own pitch: its two planes were designed up to 28 cents
  apart (the gut lyre's C8; 14 on the nylon harp, 8 on the steel), so the
  note opened sharp and settled, the nylon C8 by 14 cents over its first
  200 ms, now under 6. The instruments' own strings and the keys below the
  lowest are unchanged. Turning the instrument control through a second
  instrument inside the 20 ms fade no longer cuts the first one's tail off
  with a click: each instrument keeps its own place in the fade, and one
  turned back to comes back from where its fade stands.
  [Audit](Docs/validation/fix-pass-audit-2026-11-10.md). Steady playing
  also takes 0.3% fewer instructions in the build Reason makes, every
  sample the same
  ([measurements](Docs/benchmarks/cpu-fix-pass-2026-11-10.md)).

- **0.13.4** (local candidate): lower CPU where the blocks are worst, every
  sample unchanged. A re-pluck's contact with the sounding string, a
  convolution over one period, now runs two outputs to an instruction in
  the build Reason makes, where it ran one: a re-plucked chord's note-ons
  take four tenths fewer instructions there. While it plays the engine no
  longer calls the maths library for a square root, a floor or a rounding,
  which Reason's build cannot inline (425,000 calls a second on a harp).
  [Measurements](Docs/benchmarks/cpu-consolidation-2026-11-09.md),
  [audit](Docs/validation/consolidation-audit-2026-11-09.md).

- **0.13.3** (local candidate): no subnormal arithmetic as a sound dies
  away, whether or not the host sets flush-to-zero. A palm-muted chord kept
  its strings' squared velocities as single-precision subnormals for about
  1.6 s before the engine slept, an idle string's first arrival did for a
  few samples, and the softest muted pluck sent subnormal samples on to the
  output stage. Each is now zero below 300 dB under a pluck. Every other
  sample is unchanged.

- **0.13.2** (local candidate): lower CPU, the sound unchanged. The
  soundbox's modes read one table of their shapes at the bridge where they
  read two, so each sample goes through 28 KB of them in place of 40 KB. On
  CPUs with AVX2 and FMA3 the modes and the per-sample loop also use fused
  multiply-adds; Reason's build never does. The largest difference from
  0.13.1 over the CPU probe's eighteen cases is 142 dB under the signal.
  [Measurements](Docs/benchmarks/cpu-consolidation-2026-11-09.md).

- **0.13.1** (local candidate): a soft pluck of a high string unloads the
  finger's whole held force into the soundbox as it slips off, so its body
  knock and the open strings' sympathetic ringing no longer fade with a slow
  slip. A soft steel F6 is up to 4.8 dB louder in its first 20 ms, almost
  all of it below 1 kHz. Hard plucks, nails and the plectrum are unchanged.
  The stick-slip micro-transient of 0.12.7 is removed: it sat 58 dB or more
  under the attack it rode on. Below velocity 49 a softer pluck now slips
  off slower, so it sounds darker as well as quieter: before, every pluck
  that soft let go alike and only its level followed velocity. Through the
  Performer a steel A4 at velocity 12 is 19 dB quieter than before, at 24
  5.4 dB and at 36 3.6 dB. From velocity 49 to 109 nothing changes, and
  harder plucks move by under 0.4% in brightness. Re-plucking every string
  at once costs a fifth to a quarter of the time it did.
  [Measurements](Docs/benchmarks/cpu-repluck-2026-11-09.md).

- **0.13.0** (local candidate): pluck releases integrate the continuous slip
  over each sample; bent re-plucks stop the sounding period, and palm damping
  keeps its decay time through bends. Chords retain every string's contact
  attack. Saddle coupling is reciprocal and power-preserving; the previous
  dimensionally inconsistent axial drive is removed. Extreme low/high keys
  stay within delay storage and stable interpolation, and overlapping MIDI/CV
  presses release only after their last matching Note Off. Full-keyboard
  survey tools and physics/range/ownership regressions accompany the changes.
  [Physical basis, keyboard results and remaining limits](Docs/validation/realism-audit-2026-11-09.md);
  [CPU measurements and event-cost limits](Docs/benchmarks/cpu-2026-11-09.md).

- **0.12.7** (local candidate): five physical realism enhancements (finite-width fingertip pad release damping split, pluck-point boundary compliance release scaling, nonlinear fingertip pulp compression with two-plane breakaway, stick-slip / winding-scrape attack micro-transient, and $2 f_n$ axial tension bridge coupling with fanned-saddle precession) plus SIMD and setup optimizations across string losses, dispersion readouts, modal bank, room FDN, and Wallace radiation integration (`-6.5%` mean callback CPU with all realism enhancements active, `-9.2%` with `setRealismEnhancements(false)`).

- **0.12.6** (local candidate): lower native CPU through an exact AVX2 modal bank and paired stereo output FIRs. All tested oversampling settings preserve the sample sequence and calibrated levels. [Measurements and limits](Docs/benchmarks/cpu-oversampling-2026-11-08.md).

- **0.12.5** (candidate, not released): a final 0.6 dB output reserve covers
  a measured low-rate intersample peak, lowering the sample ceiling to
  -2.1 dBFS. Reciprocal digital calibration before the unchanged shared stage
  retains nominal quiet level and unity master controls. Physical excitation,
  capture electronics and latency are unchanged; the normal-level protocol
  and reconstructed peaks are rechecked.
- **0.12.4** (candidate, not released): the piezo's electrical chain now
  includes its loaded charge source, bootstrapped preamp, coupling capacitors,
  protection diodes and finite amplifier rails. Ordinary notes retain the
  small-signal level; extreme valid chords can overload the circuit instead
  of passing through a linear high-pass alone. Rail crossings are antialiased.
  The microphone/room path and reported host latency include the seven-sample
  electrical delay, also at 2x/4x. Independent circuit and routing checks
  accompany a separate listening comparison; review is pending.
- **0.12.3** (candidate, not released): the pickup hears the same pluck as
  the microphones. PIEZO no longer changes each string's force, pitch glide
  or sympathetic excitation. The microphone-baseline touch is retained and
  three fixed pickup output gains balance typical playing. The pickup's
  natural note-to-note response is retained; it no longer has its own player
  compensating each note. Listening review is pending.
- **0.12.2** (candidate, not released): a damping finger follows a pitch
  bend instead of touching samples outside the shortened string loop.
  Fractional, passive contact taps use the full current phase period and a
  shorter equivalent arc, so the bass strings no longer clip one tap against
  the loop's dispersion filters. This remains a phase-equivalent point
  contact, not a distributed stiff-string/finger simulation. Listening review
  is pending; see [validation](Docs/validation/contact-routing-2026-11-08.md).
- **0.12.1** (prototype, not released): the lever notes are evened as the
  strings are. Each string's touch puts it on one line with the others, but
  a lever note took its string's touch, so the ones that land on a body
  mode stood out: steel G#4 `+5.3` dB, nylon A#5 `+5.5`, steel C#6 by the
  piezo `-4.2` (velocity 90, first 300 ms, against the strings' line). Each
  lever note now has a touch of its own by the microphones and by the
  piezo, fitted the same way, and sits within `0.9` dB of the line; a few
  piezo notes that would need more than the full touch are played at it
  and sit up to `1.7` dB under. Strings and the levers-down instrument are
  unchanged. Acukoto's pressed keys had the same gap (Acukoto 0.23.0).
- **0.12.0** (prototype, not released): every fundamental now decays at the
  rate the string's loss laws give it. The loss filters are fitted from the
  second partial up, and what they took at the fundamental was not its
  designed loss: half the winding friction on a wound bass string (the
  stretched A0 decayed at `0.69` of its design, the open B2 at `0.78`),
  and on a plain nylon or gut string a bending loss on the fundamental's
  `B / (1 + B)` share of its energy that the design had left out but the
  filter part-applied (`1.13` times the design at the nylon G6, `1.5` on
  the gut lyre's top string stretched to its highest key). As in
  Acustra, the loop gain now divides the filters' response at the
  fundamental out, so its round trip loses exactly what the laws say and
  the filters shape only the partials above it; the same at 44.1, 48 and
  96 kHz, as before. Plucked alone, idle strings held, the steel harp's
  open fundamentals fall `0.6` to `1.8` dB/s faster (B2 `3.2` to `3.8`,
  C6 `16.1` to `17.9`), the nylon's `0.3` to `4.6` dB/s slower (A3 `12.3`
  to `10.9`, G6 `44.3` to `39.7`) and the gut lyre's `1.0` to `2.2` slower.
  Tuning is unchanged (every rms within `0.1` cent of 0.11.0's; the loud
  steel glide reads `5.1` cents at worst, from `5.7`).
- **0.11.0** (prototype, not released): every string is tuned by ear, as a
  player tunes it, to the pitch the instrument sounds a second after the
  pluck. With the one-diameter end correction back (0.10.0) the plane
  parallel to the soundboard sits 2 to 3 cents under the normal one on
  steel and up to 5 on nylon, and since the heave drains a treble string's
  normal plane in a tenth of a second (the steel G6's at 47 dB/s), the
  parallel plane is what sustains: tuned to the normal plane alone the
  treble sounded flat by that much, which 0.7.7 had hidden by cutting the
  correction to `0.12` diameters. The design now weights each plane by the
  power it puts into the body a second after the pluck (the pluck's share
  of it, the bar's conductance at its port, decayed at the plane's rate)
  and moves both planes together until that mix sits on the note. Over
  every string and lever note at velocity 64, idle strings held (the
  strongest peak over `0.35-1.35 s`), the rms error falls from `1.71` to
  `0.80` cents on the steel harp, `2.30` to `1.44` on the nylon and `1.35`
  to `1.03` on the gut lyre, the worst string from `3.6` to `3.0`, `5.0` to
  `4.9` (the nylon G#3 lever note, pulled by the `205 Hz` air mode) and
  `4.8` to `2.3`; a second's judgement was kept over half a second and over
  amplitude weighting by these same numbers. At velocity 127 the wound
  bass strings still open 5 to 11 cents sharp and settle within a second,
  the tension glide of a hard pluck; the Lyre Lyre library's loud takes
  open 5 to 14 cents sharp. Every open string's `0.35-1.35 s` pitch at
  velocity 64 is otherwise within `3.5` cents with the idle strings held,
  every lever note within `4.9`; with the idle strings ringing, their
  partials near the note colour the reading by up to 5 cents more, as a
  harp's do. The engine test now reads that second on its nine strings
  and holds it within 3 cents; its reading at `2.5 s` keeps its 6-cent
  limit, because late in the decay the plane the body drains least rings
  on alone, a few cents from the mix (the steel B2 reads `-4.5` there,
  as it did before). No level, touch or body change.
- **0.10.0** (prototype, not released): two changes to the lyre harps'
  sound. The plane parallel to the soundboard is again one string diameter
  longer at the pins (Woodhouse's measured end correction, as Acustra
  ships), where 0.7.7 had cut it to `0.12` diameters only to hold the
  sustained pitch within half a cent: so nearly degenerate, the two planes
  locked together and every string's early decay (`0.08-0.6 s`) halved. On
  the DR lyre harp's 16 strings that alone moves the fundamentals' decay
  from `1.63` to `0.92` (log2 rms; `0.98` at 0.7.5, `1.89` at 0.7.7) and
  partials 2-6 from `0.75` to `0.61`. And the lyre harps' top is 3 mm
  spruce, the thickness the sampled lyre harps are built with, where 0.7.2
  had fitted 6 mm to the DR harp's shape as a stand-in for bracing: its
  first mode falls from `821` to `434 Hz` and the air mode from `225` to
  `205 Hz`. The owner chose it by ear among 6 mm, 3 mm spruce and 4 and 5
  mm mahogany ([decisions](Docs/decisions.md)). The measurements split: on
  the Lyre Lyre library's 10-string lyre harp it brings the third-octave
  shape from `10.9` to `5.6` dB rms and the sustain's spread over the
  naturals from `3.9` to `2.3` dB (the recording's `2.5`); on the DR harp's
  16 strings the shipped engine reads `1.02` and `0.81` (`1.63` and `0.75`
  at 0.9.0), shape `5.1 / 5.5` dB (`5.0 / 5.8`). G3's fundamental falls at
  `11.2` dB/s (`3.4` at 0.9.0, the recording `8.9`), C5 at `26.8` (`7.0`,
  `46`), F5 at `31.7` (`6.8`, `50`) and G5 at `32.7` (`19.6`, `60`). Tuning
  stays within `0.76` cents on the steel harp. Touch is
  evened again for both and the gains re-levelled (the thinner top is
  louder: `outputGain` `3.227` to `2.182` on steel, `5.380` to `2.459` on
  nylon). `RenderAculyreNotes` gains `--strings` (a range of the harp's
  strings), `--sympathy` and `--normal`, and
  `Tools/compare_lyre_lyre_samples.py` measures the model against the Lyre
  Lyre samples layer by layer.
- **0.9.0** (prototype, not released): a re-pluck plays on the string that
  is still ringing. The finger or plectrum touches it at the point it
  plucks, so the partials with a node there ring on into the new note while
  the rest stop: a finger holds the string for up to 56 ms (the shortest
  hold harpists were measured with) at the 10 ms a finger takes to silence
  a string, a plectrum stops the same 0.3 of the wave on average it did
  before. Which partials survive follows where each pluck lands and what
  the string was doing, so no two re-plucks match. A plectrum re-striking a
  sounding string alternates down and up strokes. A steel plectrum tremolo
  differs from 0.8.1 by a signal 10 to 12 dB under it, a finger tremolo by
  22 to 31 dB; first plucks are unchanged.
- **0.8.1** (prototype, not released): the player holds the instrument.
  Acustra 1.6.2's fixed torso and forearm contact loss, copied unchanged,
  damps every soundbox mode, since the body's Qs come from a guitar measured
  free: the air, back and top modes ring 6 to 8 % shorter below 1 kHz, the
  demos play 0.1 to 0.2 dB softer and the difference sits 29 to 32 dB under
  them. Its strengths and bands are authored, the owner's choice by ear in
  Acustra, not a measurement of a player. Touch is evened again for it.
- **0.8.0** (prototype, not released): four changes to the body and the
  hand, each from published physics. The air in the box is no longer only a
  Helmholtz plug: its rigid-box standing waves (Morse and Ingard) join the
  top's and the back's modes in the coupled eigenproblem, so the gut lyre,
  which has no soundhole, gains cavity-coupled modes at `397` and `586 Hz`.
  The outside air's mass loads each plate mode below its coincidence, which
  lowers the lyre harps' first top mode from `835` to `821 Hz` and the back's
  from `507` to `498`. Spruce damps by grain direction, from Viala, Placet
  and Cogan's thirty tonewood samples (0.73 % along, 1.7 % across, 1.2 % in
  shear), so modes bending across the grain ring shorter than those along
  it. The hand that keeps idle strings still now touches each at a point,
  as the playing hand does, so partials with a node there ring on briefly.
  On the DR lyre harp the fundamentals' decay moves from `2.11` to `2.03`
  (log2 rms) and partials 2-6 from `0.84` to `0.73`; the third-octave shape
  from `4.2 / 6.7` to `4.3 / 6.5` dB rms. Touch is evened again for it.
- **0.7.10** (prototype, not released): the same sound for about 15 % less
  CPU while playing (the three demos at 48 kHz, 39.0 % to 33.3 % of a core
  in the Rack's code generation; 13 % less at 96 and 192 kHz), every sample
  unchanged ([playing CPU](Docs/benchmarks/cpu-2026-11-05.md)).
- **0.7.9** (prototype, not released): the lyre harps' back is a 4 mm
  hard-maple plate that moves with the air in the box, where it was rigid.
  Its modes below 4 kHz join the top's in the coupled soundbox, so the air
  mode falls from `237` to `225 Hz` and a back mode appears at `507 Hz`: in
  a third-octave average of the steel phrase, `+6` dB at 200 Hz, `-5` at 250,
  `-3` to `-4` from 315 to 500 Hz, and `+0.2` to `-0.9` dB above 630 Hz. The
  gut lyre's carved back is too thick to move and is unchanged. Chosen by ear
  among 3 and 4 mm, the owner calling the difference small; the 4 mm also sits
  nearer the DR lyre harp (shape `4.7 / 5.0` dB rms against `5.9 / 6.5`, decays
  unchanged).
  Touch is evened again for it and the gains re-levelled to 0.7.8's level.
- **0.7.8** (prototype, not released): every string is evened by touch again
  for the 0.7.7 body. The arched saddle had left the steel harp's strings up
  to `0.94 dB` off the register's line by the microphones (`0.76` by the
  piezo), the nylon harp's `0.87` (`0.56`) and the gut lyre's `0.71`
  (`0.59`); they now sit within `0.17`, `0.51` and `0.07` dB (piezo `0.06`,
  `0.05`, `0.06`). `outputGain` and `piezoGain` are re-levelled so typical
  playing reads what it did in 0.7.7 (-9.0, -8.9 and -9.0 VU on the
  microphones). Designing the three instruments at startup takes 19 % fewer
  instructions (about 1.3 s instead of 1.7), with every sample unchanged
  ([design cost](Docs/benchmarks/design-cost-2026-11-03.md)).
- **0.7.7** (prototype, not released): every string across all three
  instruments is tuned within half a cent of its exact 12-TET pitch in sustain
  (`0.49`, `0.55` and `0.40` cents rms at `2.5-3.5 s` on the steel, nylon and
  gut lyres, down from `4.54`, `4.14` and `4.23`; `0.80`, `0.45` and `0.37`
  cents rms in `0.5-1.5 s`, down from `4.65`, `3.82` and `4.17`): the seeded
  hand-tuning spread is tightened from `4.1` to `0.35` cents (a single string's
  half-cent tuning-pin repeatability rather than an uncalibrated recording's
  spread), the parallel plane's end correction is scaled to `0.12` diameters so
  the slower-decaying parallel plane does not pull the sustained tone `-2` to
  `-5` cents flat, the tension-glide stiffness includes the series longitudinal
  compliance of the wooden yoke and floating bridge (`2.5e4 N/m`) so the stiff
  steel bass strings B2-A3 overshoot by `+1.1` to `+3.0` cents on the attack
  instead of `+5.2` to `+9.4`, the bridge reflection phase is solved from the
  discrete-time biquad and bar-bend responses rather than the continuous-time
  admittance, and the second-order dispersion fit refines until partials below
  5 kHz sit within `2.0` cents (`1.5` on retry). With octaves aligned,
  sympathetic octave selectivity (`C4 -> C5 vs D5`) rises from `25.8` to
  `40.2 dB`. On the soundbox lyre harps the bridge bar also follows a symmetric
  arc below the soundhole (`x(u) = bridgeX + 0.12 a (u^2 - 1/3)`), so it sweeps
  across the $x = a/3$ nodal line of the $m = 3$ plate modes in 4.3-7 kHz
  instead of sitting on a single straight line at $x = 0.30 a$. The semitone
  above each instrument's highest string (`G#6` on the 27-string harps, `F5` on
  the gut lyre) plays on the stretched highest string when `levers` is off
  instead of falling silent between the open string and its second-semitone
  extension, and a plectrum re-plucking a ringing string scales the loop's
  internal filter states with the delay line (or clears them when a lever or
  extension changes the string's pitch). Touch and `outputGain` are re-evened
  and re-levelled to -9 VU.
- **0.7.6** (prototype, not released): a reset (the host's audio reset,
  before a bounce) now plays as a fresh instance does, sample for sample.
  Before, strings whose tension had glided kept their glided length, the
  damping hand and the soundbox kept their history, and a fresh instance
  faded its output in over the first notes where a reset one did not.
- **0.7.5** (prototype, not released): the lyre harps have 27 strings,
  B2 to G6, the widest lyre harp sold, where they had the 16-string harp's
  G3 to A5: five more in the bass, wound, and six in the treble, all
  ringing in sympathy with the rest. Keys past an instrument's strings,
  down to A0 and up to C8, sound at their own pitch on the lowest or the
  highest string, its length scaled to the key at its own tension, one key
  at a time at each end; keys past C8 or below A0 stay silent. This
  replaces 0.7.4's octave folding, which played C2 as the harp's C4. Every
  string is evened again by touch and the harps re-levelled to -9 VU.
- **0.7.4** (prototype, not released): every MIDI note sounds. A note
  above or below the strings plays the string an octave or more away that
  sounds its pitch class (C2 plays the lyre harp's C4), where it was
  silent; with the levers off, notes between the strings stay silent.
- **0.7.3** (prototype, not released): the gut lyre is plucked at 0.11 of
  the string's length, where it was 0.27, the lyre harp's point. Its
  recording (Freesound 191883), replayed note by note, puts its 2nd to 12th
  partials 3.5 dB rms from the model's at 0.11 against 10.4 at 0.27: the
  4th partial, which the old point all but cancelled, comes back by 19 dB,
  and the gut lyre sounds brighter and more open. Its strings are re-evened
  and the preset re-levelled to -9 VU; the lyre harps do not change.
- **0.7.2** (prototype, not released): the lyre harps' spruce top is 6 mm
  thick, where it was 3. Over four draws of the top's irregularities, the
  DR lyre harp's notes fit it best among 3 to 8 mm: the third-octave shape
  comes from 5.6 / 6.7 to 4.6 / 5.2 dB rms (first 0.3 s / after) and the
  fundamentals' decays from 1.41 to 1.07 (log2 rms). The top's first mode
  moves from 467 to 835 Hz, so the boxy 400 Hz is gone (-17 dB on a steel
  phrase) and 0.8 to 4 kHz comes forward (+4 to +12 dB); the bridge's
  admittance falls into a lever harp's measured range. The heavier top
  radiates 8 to 10 dB less, made up in the lyre harps' gains, and has half
  the modes below the limit, so the lyre harps render a little faster. The
  piezo's even touch is re-measured with the pickup blend settled (it had
  been measured while the blend still glided from the microphones, which
  left the gut lyre's piezo up to 3.5 dB uneven); the gut lyre's piezo is
  1.5 dB louder to match.
- **0.7.1** (prototype, not released): the two microphones are a 17 cm
  pair. Each soundbox mode's sign at the two had been drawn apart, so from
  0.8 to 1.6 kHz the lyre harp's sides correlated 0.73 (and from -0.3 to
  0.7 with other draws of the body) where the DR lyre harp's read 0.95;
  now they are alike as often as a pair that close hears the top as one
  source, and the sides correlate 1.00, 0.98, 0.64 and 0.44 by octave from
  0.8 to 12.8 kHz (the recording 0.95, 0.64, 0.42 and 0.19), and differ by
  0.3 to 2.1 dB (1.6 to 2.0; 0.9 to 3.6 before). The image is steadier and
  narrower in the mids; WIDTH widens it. Against the DR harp the shape
  over the first 0.3 s comes 0.4 dB rms closer (5.1) and 0.2 dB further
  after (6.6). The lyre harps' touch is re-evened and their gains
  re-levelled to -9 VU; the CPU is unchanged.
- **0.7.0** (prototype, not released): each soundbox mode radiates by its
  own efficiency, worked out for its own shape, where a band average for the
  whole top had stood in. The spruce top's modes across the grain radiate
  far better than that average said, so the lyre harps gain presence around
  1 kHz: on the microphones a steel phrase stands 5.4 dB higher at 1 kHz,
  2.2 lower at 2 kHz and 1.7 higher at 4 kHz, the gut lyre 2 dB higher at
  500 Hz and 2 lower at 1 kHz. Against the DR lyre harp's notes the 1 kHz
  third-octave over the first 0.3 s comes from 6.8 to 1.3 dB short and the
  shape over that time 0.4 dB rms closer (5.5); after 0.3 s it is 0.2 dB
  further (6.4), as the 5 to 6.3 kHz bands fall 3 to 6 dB further short.
  The low modes, which radiate mostly their net volume, now sound alike at
  both microphones: from 400 to 800 Hz the two sides differ by 0.9 dB on
  the median note where they differed by 5.3 (the recording 0.7), and from
  1.6 to 6.4 kHz the sides correlate 0.51 to 0.77 where they did 0.90 (the
  recording 0.42 to 0.64). At 1x, the back panel's default, each mode keeps
  the energy the sampled design's narrowed band had cost it near Nyquist,
  so the top octave sits within 1.1 dB of the 4x sound (1.65 before). The
  touch is re-evened and the gains re-levelled to -9 VU; the CPU is
  unchanged, and designing an instrument takes about 10% longer.
- **0.6.5** (prototype, not released): three steps towards the sampled lyre
  harp. The finger lets go of the string as fast as its measured slip says:
  the release had used the slip's whole length as its time constant, which
  leaves a third of the band, so plucks are brighter in their first
  moments, about 2 dB more from 4 to 8 kHz over the first 40 ms on the DR
  lyre harp's notes. A soft
  pluck slips further than before (0.8 mm at the softest, inside harpists'
  measured slips), so velocity still moves the tone: a steel E4's 6th and
  10th partials gain 4.9 and 5.2 dB from velocity 64 to 127. The steel
  strings lose less to bending, at Acustra's fitted value rather than its
  guitar's by-ear one, so their treble rings longer. With the release,
  from 0.3 to 1.5 s, 3 to 10 kHz stands 3.4 to 4.2 dB higher on the DR
  harp's notes, which leaves it 4.6 to 10.9 dB short of the recording. The hand stops a string by
  touching it where it plucked, so the partials with a node there ring on
  briefly as a real touch leaves them, instead of every partial fading
  alike. Against the DR lyre harp the third-octave shape comes 0.6 and
  1.2 dB rms closer over the first 0.3 s and from 0.3 to 1.5 s (5.9 and
  6.2 against 6.5 and 7.4); the CPU is unchanged.
- **0.6.4** (prototype, not released): the engine sleeps once its tail is
  below -140 dBFS for half a second, under a 24-bit output's last bit,
  instead of -170 dBFS: a ringing steel chord stops costing CPU about 9 s
  sooner (28 s after release instead of 37). Against 0.6.3 the output
  differs only in that tail, by at most -143 dBFS on every preset.
- **0.6.3** (prototype, not released): the same sound for about half the
  CPU. Every change is bit-identical on every preset, phrase and
  oversampling factor. The three preset demos at 48 kHz, built as the Rack
  SDK builds, fell from 47% to 24% of one core of a cloud container summed
  (the 4x nylon demo from 68% to 39%): the strings' filters run stage by
  stage across all 32 waveguides, and the modes, the filters and the bridge
  solve run two lanes per instruction with explicit vector types, which the
  SDK compiler keeps.
- **0.6.2** (prototype, not released): velocity moves the tone as well as
  the level, and each pluck sounds a little different. A softer pluck
  slips further along the finger before it lets go, from the lab
  fingertip's 0.04 mm at the hardest towards 0.2 mm, the shortest slip of
  harpists playing music, so medium plucks are softer in their attack and
  the hardest keep their snap: from velocity 64 to 127 a steel E4's 6th and
  10th partials gain 6 dB against the fundamental, where they gained 2.5.
  Each pluck's slip follows its own drawn force and scatters twice as widely
  as before, so a note played again changes brightness by 1.9 dB from pluck
  to pluck, where a sampled lyre harp's takes change by 1.0. Velocity's
  loudness holds within 0.3 dB from velocity 64 up; softer plucks read up
  to 2.3 dB quieter, as a slower release leaves less of the fundamental.
- **0.6.1** (prototype, not released): the techniques sound apart. A nail
  or a plectrum lets go of the string at once, and a plectrum meets it at
  0.40 of the finger's distance from the bridge, as Acustra's fitted
  plectrum does: at velocity 90 the pick's 3rd to 6th partials stand 11 dB
  higher on the fundamental than the finger's and its top octaves 11 dB,
  the nail's top octaves 2.7 dB (in 0.6.0 all within 1.2 dB). The gut lyre
  has sixteen strings, D3 to E5 in G major, so with the sharping levers
  every note from D3 to F5 plays. The six it had keep their pitch and
  length; the touch, evened again over all sixteen, gives the full force to
  the weakest string, D5, so the six are plucked at 0.4 to 0.6 of their
  0.6.0 force (their hard plucks glide less in pitch) and the output gain
  rises 3.4 dB to keep typical playing at -9 VU. A new `piezoInverted`
  control wires the piezo the other way round.
- **0.6.0** (prototype, not released): the piezo strip flexes under the
  bridge bar, so the piezo rings up near 9 kHz (6.5 kHz on the gut lyre) and
  rolls off above, as an under-saddle pickup does. The bridge bar bends
  with the top, so the strings hear the top's upper modes and their colour
  runs more evenly from string to string, at 1.4 to 1.8 times the CPU. The
  fingertip slips off the string as quickly as harpists' were measured to,
  quicker for a hard pluck and slower for a soft one, so soft playing is
  darker and hard playing brighter. Plucked a quarter of the way along, as
  0.5.0 was, the two with the rest of 0.6.0 bring the lyre harp's treble
  from 1.25 to 5 kHz to about 1 dB of a recording's on average, where 0.5.0
  fell 8.0 dB short. The finger now plucks 0.27 of the string's length
  from the bridge (0.5.0 plucked at a quarter, 0.22 on the gut lyre), where
  the player of a sampled lyre harp plucks, chosen by ear over 0.47, where
  the lyre harp phrase's player plucks half its notes. On the sampled harp's
  notes the steel lyre harp keeps nearer the recording's shape (6.3 dB
  rms over the third-octaves from 200 Hz to 10 kHz in the first 0.3 s,
  against 7.6 at 0.47).
  The steel lyre
  harp's lowest string, G3, is nickel-wound, as string sets for these harps
  wind it: far less inharmonic than the plain wire it replaces, darker, and
  its octave rings in tune with the G4 string. The body's modes
  are more damped, taking the edge off a ring near 2 kHz and evening the
  sustain of the strings beside the main mode. A hard pluck on a steel bass string decays as a soft one
  does: the tension glide's energy no longer pumps the string, which held
  it ringing and sharp for seconds. The bass strings' upper partials follow
  the stiff-string law to 5 kHz at every host rate, where they had fallen up
  to 95 cents flat,
  and the treble strings' to 12 kHz at 1x, held bends included, where they
  had run up to 49 cents sharp and only 4x had kept them in tune.
  At 1x the top octave keeps more of its air: from 10 to 16 kHz each
  instrument sits 1.1 to 2.2 dB below its 4x sound, where 0.5.0's fell 3.1
  to 3.6 dB below. The soundbox radiates its upper modes by a published plate
  formula instead of an authored curve: up to 3 dB more air around 6 kHz
  (5 kHz on the gut lyre), where the old curve dipped before a step, and
  under 1 dB less from 1 to 3 kHz. The finger plucks at a point, as
  harp-plucking measurements take it, where the pluck had been rounded
  over the widest a fingertip touches: 1 to 2.4 dB more air from 5 to
  12 kHz. A finger re-plucking a ringing string
  stops it without a click. Pitch
  bends stay in tune over their full twelve semitones, where an octave had
  fallen up to 59 cents flat. The room's early reflections keep their timing
  whenever the strings run above 96 kHz (4x on a 44.1 or 48 kHz host), where
  they had arrived after 0.6 to 2.5 ms instead of 7.3. A held key or pedal
  no longer keeps a silent instrument running: once its strings have died
  away it sleeps, as it does after they are released. Every string is
  plucked with an even touch, so the level runs smoothly from bass to
  treble: single strings had stood up to 11.5 dB out of line (the nylon
  A4), and the level spread across the strings at one velocity falls from
  13 to 16 dB to 3.5 to 9, the register's own slope. The piezo, which hears
  the bridge rather than the soundbox, keeps its own even touch, and the
  PIEZO blend moves between the two. The room's tail is smooth from its
  start instead of fluttering with separate echoes after each pluck.
  Harder chords read louder all the way to full velocity, where the output
  stage had held them level or even quieter.
- **0.5.0** (prototype, not released): a piezo pickup under the bridge bar,
  blended with the microphones from none to the piezo alone. Levels follow
  Reason's VU meter: typical playing reads about -9 VU on every instrument,
  on the microphones and the piezo alike, and a new output stage keeps the
  hardest chords out of the red and every sample under -1.5 dBFS. The output
  is 2 ms later for the stage's look-ahead.
- **0.4.0** (prototype, not released): the instruments run at 1x, 2x or 4x
  the host rate (1x by default). Nylon and gut strings are damped as
  measured harp strings are. Plucks scatter in point, force, angle and slip
  as harpists' do. A finger stops a sounding string before re-plucking it (from 0.9.0, all but the partials with a node at its point).
  Each string is tuned by hand, a few cents off its note. The soundbox runs
  about 30% faster, and a silent instance sleeps.
- **0.3.0** (prototype, not released): the pluck's held force unloads
  exponentially as the string slides off the finger, so the steel lyre harp's
  treble comes 2.4 dB closer to a lyre harp recording from 1.25 to 5 kHz.
- **0.2.0** (prototype, not released): playing controls that change while
  the instrument sounds (technique, pluck position and angle, how long a
  let-go string rings, a palm mute, sympathetic strings, room, stereo width,
  volume, pitch bend), sharping levers that follow the notes played, a
  Performer that switches between the three instruments with a 20 ms
  crossfade, and each string's activity for a front end to draw.
- **0.1.0** (prototype, not released): the engine, three presets, the demo
  renderer and the engine contracts.

## Downloads

None: this is a source-only prototype.

---

## How it works

**Strings.** Each string is two digital waveguides, one per polarisation, each
holding the round trip from the bridge to the yoke and back. The plane parallel
to the soundboard is longer by one string diameter at the pins (Woodhouse's
measured end correction, Acta Acustica 90 (2004)), so the two planes sound 2
to 5 cents apart and beat. Each string is then tuned by ear, as a player
tunes it: not to its open pitch but to what the two planes sound together a
second after the pluck, each weighted by the power it then puts into the
body. The heave drains a treble string's normal plane in a tenth of a second,
so the treble is tuned to its sustaining parallel plane; a bass string's
normal plane lasts, so the bass is tuned to that. Steel carries Acustra 1.9.0's string loss laws unchanged: a
constant loss angle for dislocation damping, Valette's and Woodhouse's bending
loss, and Valette's air damping. The two loss filters are fitted to those
laws from the second partial up; the loop gain holds the fundamental's round
trip to the laws' own figure, as Acustra does, so the filters shape only the
partials above it. A wound steel string takes its maker's
unit weight for its mass and a smaller core for its stiffness, with
Acustra's wound losses: friction between the turns, a constant loss angle
on the share of each partial's energy its tension carries, and a bending
loss of its own (after Paté, Le Carrou and Fabre, JASA 135 (2014) 3045).
Nylon and gut carry Woodhouse and
Lynch-Aird's fit to measured harp strings (Acta Acustica 105 (2019) 516):
nylon stiffens under tension, bending loses by each material's loss modulus,
and air damping rises with the square root of frequency, with no constant
loss term.
Dispersion is a cascade of up to eight identical first-order allpass sections
whose count and coefficient are searched so the 2nd to 12th partials (the range
Acustra fits) land within 6.3 cents of the stiff-string law
f_n = n f0 sqrt((1 + B n^2) / (1 + B)). Where partials past the 12th fall below
5 kHz (strings under about 417 Hz), second-order sections are fitted with
the first-order coefficient to all of them, by least squares in cents: two,
and a third and a fourth, each fit resuming from the last, while a partial
lands more than 2 cents off, and where four still leave one more than 1.5 cents off, again over
eight first-order sections. The first-order coefficient stays negative,
since a positive one flattens the upper partials a stiff string sharpens.
Every string of the three instruments, lever up or down, lands within 2.6
cents up to 5 kHz at every rate from 44.1 to 192 kHz, no more than 0.9
cents further out than at 48 kHz. First-order sections alone left the steel
G3 up to 95 cents flat, and two sections the gut D3 25 cents off.
A second-order Thiran section normally sets the fractional delay, solved
with the bridge's discrete-time reflection phase so the coupled string sounds
its note. Very short loops use a stable first-order section when necessary;
their setup solves continuous integer-tap branches of that actual realization.
The strings
are tuned by hand within half a cent of 12-TET: each instrument's sit a fraction
of a cent off their notes, the same ones every time, spread by 0.35 cents about
the instrument's pitch.

**Pluck.** The released shape is a triangle. A finger meets the string at a
point: a harpist's finger touches at most 2 cm of string, too little to
filter it (Chadefaux et al., JASA 131 (2012) 844, who take the pluck as a
point), and the string leaves the fingertip's edge wrapped round it only
over its kink angle, a few hundredths of a radian. A nail's or a plectrum's
hard edge has no flesh for the string to slip along, so it lets go at once,
the ideal pluck, and a plectrum meets the string nearer the bridge than the
hand's place: at 0.40 of the finger's distance, Acustra's plectrum fitted on
picked archtop recordings. A finger's held force unloads exponentially over
the release time as the string slides off, as Acustra's slip does. In the
lab a harpist's string slipped 0.04 mm along the fingertip and left at about
1.5 m/s (Chadefaux, Le Carrou and Fabre, JASA 133 (2013) 2444), a slip
lasting 0.053 ms; in music none of ten harpists' strings slipped less than
0.2 mm (the same paper, Table V), and the hardest pluck takes that 0.2 mm,
a slip lasting 0.27 ms at the same speed. At the lab's slip a finger from
velocity 100 up let go as abruptly as a nail. The exponential takes the
slip's band rather than its length: a force let go evenly over a time T is
3 dB down at 0.443/T, so the time constant is T/2.78, 0.095 ms (one as long
as the slip would have unloaded only 63% by its end). A harder pluck slips off faster: the release velocity rises with
the string's displacement, about as its 1.2th power, from 0.2 m/s at
0.5 mm to 5 m/s at 7 mm (Chadefaux et al. 2012), so the release time runs
as the velocity to the -1.68 about the middle of its range. A softer pluck
also slips further, from 0.2 mm at the hardest to 0.8 mm, the
middle of the 0.5 to 1.2 mm most of ten harpists' slips in chords and
arpeggios fell in (the same paper, Table V), geometrically with velocity: an authored law between two measured
slips, at the owner's request that the tone follow velocity more. Only the
release velocity is held within the harpists' 0.2 to 5 m/s; the slip keeps
its own range. Until 0.13.1 the product of the two laws was held instead,
which every pluck under velocity 49 reached, so they all let go alike. The wave that
reaches the bridge over the first round trip is loaded as one full period of
the loop. Its continuous periodic exponential release is integrated over
each sample cell, including the fractional last cell. Before the pluck the
string was held, not playing that period: the soundbox carries the held
force's whole static deflection, and as the string slips off, the part of
the force the periodic wave does not account for unloads into the bridge
over the release time, once. The bridge force runs on from the held force
without a step. Until 0.13.1 the soundbox took only the periodic wave's
first cell, which a slip slow against the period leaves well below the held
force: 0.72 of it at A4 for a soft pluck, 0.21 at G6 and 0.08 at C8
([release audit](Docs/validation/realism-audit-2026-11-09.md)). Plucks
scatter as harpists' do (Chadefaux et al.): the pluck point by 0.012 of the
length on a short string to 0.022 on a long one, the force by 14%, the
angle the string leaves at by 4 degrees, each a normal spread about the
control. The release follows each pluck's own displacement through the
1.2th-power law, and scatters by 40% on its own besides, twice what the
harpist's spread leaves once the displacement is taken out (25% against
14%), at the owner's request that each pluck sound different. A finger meeting a sounding string
holds it at the point it plucks, as a harpist's finger holds the string 56 to 431 ms before
letting go (Chadefaux et al., Table II), and a finger's contact silences a
string in about 10 ms (Laurson et al., CMJ 25(3) 2001): over the hold, the
shortest measured or less when the string was plucked less than 56 ms ago,
it damps partial n as sin^2(n pi x / L), as the hand's dashpot does, so the
partials with a node near the finger ring on into the new pluck, and which
they are follows where this pluck lands. A plectrum glances off and stops
most of it, the same way at its own point (0.3 of the wave on average, as
Acustra's picking contact keeps), and re-striking a sounding string it
alternates down and up strokes, the upstroke dragging the string the other
way along the top. The finger's 10 ms are slow against the body's periods, so the body takes the
force the stopped wave leaves as it takes the held force, without the click
of a step. Tension modulation raises the pitch of a hard pluck
for its first moments. The touch is even, a voicing rather than a
measurement: as a player evens out a scale by ear, each string is plucked
with the share of the full force (1 on the quietest string, down to 0.15
on the nylon A4 and 0.13 on the gut E3, which the strongest body modes
favour) that puts its first 300 ms on the
straight line through every string's level, so the register keeps its
slope (about -0.3 dB per semitone on the lyre harps) and no string stands
out of it. Below velocity 64 a finger pluck's clamped release velocity factor
also follows that touch (`touch^-1.2`, capped at `3.2` below velocity 40 and
reaching `1.0` smoothly at velocity 64; [decisions](Docs/decisions.md)), so a
softly touched string whose fundamental sits on a strong soundbox resonance
lets go slower than an unfavoured neighbour. The
piezo hears the force on the bar, not what the soundbox radiates, so it
favours other strings. It now observes the same physical touch as the
microphones: capture selection does not alter excitation. A fixed output
gain per instrument balances typical playing, while retaining the pickup's
different note-to-note response. Before 0.12.3, PIEZO blended between two
force tables and inadvertently changed string energy and pitch glide.

**Bridge and body.** All strings end on one bar: heave and rock carry the
strings' motion normal to the top, sway the motion parallel to it, through
the bar's height (a stand-in path, see Known gaps), and the bar bends as
a free maple beam (from 790 Hz to 19.6 kHz in seven bends on the lyre
harps' 24 cm bar, 6.8 and 18.6 kHz on the gut lyre's 9 cm one). On a top this light the top under the bar bends
with it, so each string drives the modes beneath its own place instead of
an average along the bar. The bar stands on a modal
soundbox: an orthotropic plate (Warburton's clamped-plate frequencies,
simply-supported shapes for the bar's participation), coupled through the
cavity's stiffness to a Helmholtz air plug when the box has a soundhole and
to the box's own standing waves (a rigid rectangular cavity, Morse and
Ingard; the plug keeps only the mass they leave), and
on the lyre harps to a 4 mm maple back, a clamped plate of its own whose
modes with a net volume join the top's in the same eigenproblem below 4 kHz
and radiate only that volume (the box stands between its edges and the
microphones). Below its coincidence each plate mode carries the outside
air's incompressible mass, rho over its wavenumber, which lowers the first
top mode about 1 %. Mode
Qs are authored from the spread of Acustra's measured guitar bridge (16-75
below 1.5 kHz, 5-36 above 2 kHz): 23 to 1 kHz, its lower quartile, falling
to 10 at 2 kHz and 9 at 10 kHz, its median, and 20 for the air mode. The player holding the instrument adds Acustra's
torso and forearm contact loss to every mode (an authored law, the owner's
choice by ear there). A spruce plate's modes depart
from that median by their strain energy along the grain, across it and in
shear, weighted by Viala, Placet and Cogan's loss factors (J. Cultural
Heritage, 2020). The
junction is solved implicitly every sample, so it is passive and every string, played or idle, is coupled to every other. Modes more than 60 dB below the strongest in peak resonant bar mobility or peak radiated pressure per unit bar force leave the real-time junction and modal bank (80 dB from 0.13.7, 70 dB from 0.13.14, 60 dB from 0.13.15), the bridge keeping the stiffness they give it below their resonances as a spring, while staying in string design, ear tuning, piezo mount conductance and the mode reports.

**Radiation and room.** Each mode radiates its net volume change as a
monopole, plus an equivalent volume for its edge and corner radiation, from
its own radiation efficiency, with a seeded sign and weight at each of the
two microphones. The microphones are a pair 17 cm apart, ORTF's spacing,
0.5 m from the top, so a mode's two signs are alike as often as such a pair
hears the top's width as one source: the van Cittert-Zernike transform of
a top radiating as sin^2 across its width, 0.93 at 1.1 kHz on the lyre
harp and 0.27 at 4.5 kHz. Until 0.7.1 the two signs were drawn apart, and
the two sides' correlation at 1 kHz ran from -0.3 to 0.7 depending on the
draw. The efficiency is Wallace's integral for the mode's own
shape in a baffle (JASA 51 (1972) 946), less the net volume's share; below
the mode's own coincidence, where its bending wavenumber exceeds the air's,
that edge and corner share is doubled for edges glued to the box, as
Maidanik gives a clamped panel (JSV 9 (1969) 469). An orthotropic top has no
single coincidence frequency: the spruce's modes across the grain reach the
air's wavenumber from 4.2 kHz, along it from 15 kHz, so a band's modes
radiate very differently, and taken one by one they average 2.5 to 6 dB
more from 0.6 to 4.8 kHz than Maidanik's band average, which had stood in
until 0.7.0. The far-field pressure at 0.5 m is rho/(4 pi r) times the
volume acceleration, each mode's taken as its bilinear design takes s times
its velocity, k (1 - z^-1)/(1 + z^-1), so the tails the transform compresses
toward Nyquist keep their acceleration. The transform also narrows each
mode's band near Nyquist, by sin(2x)/2x at x = w/2fs (2 dB of a 12 kHz
mode's energy at 48 kHz), so each mode's radiation is scaled to give back
the energy its continuous design has below Nyquist. A spaced cardioid pair receives ten fractional-delay image reflections. Four allpasses diffuse the input to an eight-line feedback network. The room's low end decays in 1.1 seconds and its 4 kHz band in 0.45 seconds.

**Piezo.** A pickup strip under the bridge bar presses with the bar's whole
force on the top, so it hears the bar's heave and not its rock, and it hears no
room. Its element, cable, preamp and DI are Aculele's, which are Acustra's
documented chain: an element of 0.2 V/N at 1.45 nF, the ESP Project 202 preamp
and a 1 MOhm DI. Its component-derived circuit includes input loading,
bootstrap and coupling-capacitor memory, the protection diodes and finite
op-amp rails. Ordinary playing stays linear, but the force after the seat's
resonance can exceed the rails on extreme chords. The circuit runs in volts,
with only the output divided by its small-signal V/N gain for digital level
matching; that normalization does not move the physical overload threshold.
Seven samples of antialiasing delay are matched in the microphone/room path
and reported to the host, rounded up to whole host samples when oversampling.
The strip itself is not rigid: the bar's mass rides on the
element's stiffness, Acustra's element (a 3.8 g saddle on it rings at 6 kHz)
taken per metre of its length along the whole bar. On the lyre harp that
resonance sits at 8.7 kHz, damped by the top under the bar, lifting the piezo
up to 9 dB there and falling 11 dB short at 20 kHz; on the gut lyre's shorter
bar, 6.5 kHz, 5 dB up and 13 dB down at 20 kHz. `PlayingControls::piezo` blends from the microphones to the piezo
alone. The element is wired so that a blend adds in the low mids instead of
cancelling there; half and half is about 2 dB quieter than either alone on
the steel lyre harp phrase. `PlayingControls::piezoInverted` wires it the
other way round: alone it sounds the same, with its sign changed, and in a
blend it cancels the microphones where it otherwise adds to them. The strip
was under the finger's held force before the string slipped off, as the
soundbox was, so its seat and the preamp's input begin each pluck with that
force resting on them: a finger holds a string 56 ms or more, ten of the
5 ms the preamp's 31 Hz coupling takes to forget a force. The piezo is then
silent until the released wave reaches the bridge, and hears the force fall
from the held one: the thump of a pluck under 100 Hz (0.13.12). Against the
microphones, the piezo carries more of the strings' fundamentals and of the
top two octaves.

**Presets.** The steel lyre harp has 27 strings B2-G6 in C major, 0.513-0.132 m,
plain gauges 0.020-0.009 inch over nickel-wound 0.032-0.024 inch B2 to G3
(46-63 N), over a 20 x 30 cm spruce top 3 mm thick on a 5 cm box
with a 6 cm soundhole and a 4 mm maple back: its air mode is 205 Hz and its first top mode 434 Hz.
The nylon harp uses the same frame with 1.46-0.39 mm monofilament from E3
up and B2 to D3 wound on a 1.0 mm nylon core, 45 N in the bass falling to
23 N at G6.
The gut lyre has sixteen strings, D3 to E5 in G major, over a closed maple
box whose first mode is 343 Hz: the reconstructions' six 50 cm strings D3 E3
G3 A3 B3 D4 at about 37 N, with F#3 and C4 between them alike, and from E4 up
a slanted yoke shortens each string to hold D4's stress (114 MPa), 22 cm and
30 N at E5. All sixteen share the six's 9 cm bridge bar, 6 mm apart. Dimensions are typical of each
kind of instrument, not measurements of one.

**Measured against recordings.** On the A4 of a CC0 lyre harp note
(Freesound 722897), with the model at the reference's quarter-length pluck
point, 0.3.0 was close in spectral centroid over the first 250 ms (482 Hz
against 465 Hz) and in the apparent inharmonicity of partials 2-12
(B = 3.86e-4 against 3.93e-4), both lacked the 4th harmonic, and the model's
note decayed faster over 80-450 ms (43 against 30 dB/s): A4 sits beside the
assumed body's 467 Hz top mode. In 0.6.0 it decays at 34 dB/s with a
centroid of 518 Hz. Over its first 45 ms the 3rd, 5th, 6th, 7th and 10th
partials sit on average 4.6 dB further under the fundamental than the
recording's, where they sat 14.5 dB under before the bending bar and the
measured slip; by 100-200 ms they stand 6.7 dB over. Partials 3-12 decay
alike (33 against 36 dB/s on average from 60 to 400 ms, the recording's
length), but the fundamental falls away faster (42 against 32 dB/s), drained
by the assumed body's top mode beside it. The model's partials follow its
string's own stiffness (B = 2.4e-4 against the recording's 4.0e-4 by the same
fit).
Replaying a lyre harp phrase note for note (Freesound 649925, CC BY), the
model's 1/3-octave long-term spectrum fell short of the recording's by
7.6 dB on average from 1.25 to 5 kHz in 0.3.0 (10.0 dB in 0.2.0), and by
8.0 dB over eight seeds of 0.4.0's scattered plucks (7.1-8.9). In 0.6.0,
plucked at a quarter as before, it falls 0.8 dB short over the same seeds
(0.2 to 1.6 short), both microphones summed. The wound G3 cost 0.4 dB of
that when it came in: the plain string, ringing in sympathy, had filled the
1.25 kHz band 2.3 dB more. Plucked at 0.47, it falls
3.9 dB short (3.0 to 4.7), but its shape over the third-octaves from 200 Hz
to 10 kHz sits 5.3 dB rms from the recording's on every seed (5.2 to 5.5),
where a quarter's sits 7.2 (6.8 to 7.5): the quarter's 630 Hz band, the
D4's and E4's second partials, stood 22 dB over the recording's, and at
0.47 stands 10 over. With the mean over those bands removed, the rest runs
from 7 dB under at 5 kHz to 11 dB over at 1 kHz. 0.6.0 now plucks at 0.27,
chosen by ear on the sampled lyre harp below, a point nearer the quarter
than 0.47 at which the phrase has not been measured. Its partials decay alike
to the 4th: from 0.12 s to the next note, medians over the eight notes of
13, 11, 21 and 15 dB/s against the recording's 13, 12, 17 and 18. The 5th
and 6th decay at 25 and 27 against 37 and 48, but on most notes strings
still ringing share those partials, and on the one note played alone,
the first D4, they go the other way (38 and 13 against 15 and 2). Over a CC0
Iron Age lyre recording (Freesound 191883, another instrument and tuning),
0.3.0's gut lyre decayed at a similar rate (median 18-22 against 18 dB/s
over 80-550 ms) and was a little darker (centroid 448-496 Hz against
557 Hz). In 0.6.0 the shared phrase and the recording are measured alike:
onsets from the spectral flux, each note's centroid over its first 250 ms
and its decay from 80 to 550 ms or to the next note, medians over the
notes. Plucked at 0.47, the gut lyre's notes decay at 19 against the
recording's 22 dB/s (27 plucked at 0.22), and centre at 526 Hz at the left
microphone and 761 Hz at the right, where the recording's channels read 582
and 611 Hz: the body's drawn radiation signs part its two microphones
further than the recording's channels. Measured the same way on the gut
lyre's README demo (onsets over the spectral flux's peaks), 0.6.5 decays
at 25 dB/s and centres at 492 and 650 Hz; 0.7.2, with each mode's own
radiation and the microphone pair, at 21 dB/s and 521 and 531 Hz, where
the recording reads 20 dB/s and 577 and 607 Hz. Replaying the recording's own
melody instead (`Tools/compare_gut_lyre_phrase.py`; the lyre is tuned 3.3
semitones below the model's strings, so the model plays it that much
higher, and a spectrum that follows the pitch centres 21% higher), 0.7.2
centres at 548 and 539 Hz against the recording's 577 and 607 (698 and 734
at the model's pitch), and 0.7.3, plucked at 0.11, at 709 and 709; its notes
decay at 22 against 20 dB/s.
A sampled lyre harp (DeadRobot's free DR Plucked Lyre Harp: 16 strings G3 to
G#5, each plucked alone three times) is measured note by note against the
steel lyre harp strung the same way
([benchmark](Docs/validation/dr-lyre-harp-benchmark-2026-10-29.md)). Its
player plucks at 0.25 to 0.32 of the string (median 0.27), where the model
now plucks. Partials 2 to 6 decay alike (rms log2 of model over recording
0.50) and the fundamentals do not (1.23). Each note at equal power, the
model's third-octave shape over its first 0.3 s sits 5.9 dB rms from the
recording's, and 6.2 from 0.3 to 1.5 s (0.6.4: 6.5 and 7.4; plucked at
0.47, before the bar's bends were corrected, 7.6 and 8.2). From 3 to
10 kHz after 0.3 s it still falls 4.6 to 10.9 dB short. These are
order-of-magnitude checks, not a calibration.

**Playing.** `PlayingControls` holds what a player and the room change while
the instrument sounds; the plucking fields apply at the next pluck, the rest at
once. Release sets how a let-go string sounds on, from the playing hand
stopping it (a 30 ms amplitude time constant on average over its partials)
to ringing until it dies away. The hand touches the string where it plucked
it, a dashpot at that point: partial n is damped as sin^2(n pi x / L), so
the partials with a node near the touch ring on for a moment, the
flageolet a light touch makes, where a fade had taken every partial alike;
mute rests a palm across every string; sympathy rests a hand on the strings
nobody plucked, touching each at a point as the playing hand does. With the sharping levers on, a note a semitone above a
string's own raises that string's lever, which shortens its speaking length
by a semitone, and the string's own note lowers it again, as a lyre harp
player sets the levers by hand. Keys past the strings, down to A0 and up
to C8, are an artificial range no lyre has: the lowest string plays the
keys below it and the highest the keys above, its speaking length scaled
by 2^((own - key)/12) at its own tension, so a bass key is a longer string
and a treble key a shorter one, each designed at setup like a lever's
pitch. A treble key keeps the split between the string's two planes that
the string itself has (0.13.5). Each end is one string, so it plays one such key at a time, and it
stays at the key's pitch, as a raised lever stays up, until its own key
plays it again. With
the levers on, every key from A0 to C8 sounds; with them off, the notes
between the strings stay silent, as on the instrument. `AculyrePerformer` designs all three
instruments once, outside real time, so choosing one is a real-time switch:
the old instrument fades out over 20 ms while the new one starts (one
turned back to inside its fade comes back from where the fade stands), and every
front end (the Rack adapter now, a plug-in later) plays through it. The
Performer can run the instruments at 2x or 4x the host rate (at most
192 kHz) and bring them down through a linear-phase Kaiser-windowed sinc,
31 host samples late. Replaying the lyre harp phrase dry, 4x moves the
long-term spectrum within about 1 dB of 1x below 6 kHz (2.4 dB at
1.25 kHz) and lifts the top octave 4-11 dB; 2x lands within 0.5 dB of 4x
below 12.5 kHz and 2 dB short at 20 kHz.

**Level.** Levels are set on Reason's VU meter, which reads the RMS over
300 ms with 0 VU at -12 dBFS (the Big Meter's default offset). `outputGain`
was pinned so each instrument's typical playing, each string alone and
three- and four-note chords at velocities 70-110, read a median of -9 VU at
its own controls (0.13.7), and `piezoGain` the piezo alone within 1 dB of
that. Typical finger playing now reads 80% of it, -10.9 VU, the owner's
level for a finger that was too loud (2026-11-15): `fingerForce`, the
finger's share of the force, gives it that level, and the nail and the
plectrum pluck with the whole force at the level 0.13.7 gave them. Unchecked,
the hardest playing, chords of up to six strings at full velocity with a
plectrum, would read up to +8 VU and peak at +10 dBFS. So the Performer
ends in the portfolio's shared output stage (`OutputStage.h`, the same in
every new instrument) with its guard for the plucked instruments
(`kVuGuard`): a compressor on the louder channel's power averaged over the
meter's 300 ms (10 ms attack, 300 ms release, ratio 10 over a 16 dB knee
from -11 to +5 VU), then a peak limiter that looks 2 ms ahead and holds
every sample under -1.5 dBFS (`kTruePeakLimiter`). Since 0.13.20 (superseding
0.12.5's explicit +0.6 dB / -0.6 dB calibration and reserve around the stage),
`OutputStage.h` enforces the strict -1.5 dBFS delivered sample ceiling directly
while retaining nominal unity gain for quiet playing, and independent 8x and
32x Kaiser-8.6 reconstructions of the 22.05 kHz/2x steel-pickup stress test
measure -1.49 dBTP (sample peak -1.69 dBFS). It changes no string force, body
parameter or piezo voltage. The ordinary VU protocol is retained. A VU reading
above zero is a loudness reference, distinct from clipping at digital full
scale. The portfolio's earlier guard read each sample's power with an 80 ms
attack and its knee centred at -2 VU, so a chord's attack set its gain: the
median four-note chord read 0.2-0.4 dB quieter at velocity 127 than at 110 on
the microphones, and the gut lyre's 0.8 dB quieter than at 90. Through this one
it rises 1.7-2.4 dB from velocity 90 to 127 on the lyre harps and 0.6-1.9 dB on
the gut lyre, whose plucks gain only 1.8 dB there unguarded. Quiet playing
retains nominal unity gain without extra pre/post scaling. In the original
guard calibration, single notes read within 0.3 dB of their own level but for
the loudest strings at full velocity (up to 2.1 dB lower), and the hardest
chords read -1.6 VU or less. The look-ahead delays the output by 2 ms rounded
down to 4 samples (88 at 44.1 kHz, 96 at 48 kHz). The circuit alignment
remains seven engine samples, rounded up to whole host samples by the
Performer. The earlier 0.12.5 output audit (before `kTruePeakLimiter` replaced
the ±0.6 dB reserve) and its limits are described in
[output headroom validation](Docs/validation/output-headroom-2026-11-08.md).

**Cost.** The 16-string steel lyre harp (32 waveguides, 234 modes, seven bar bends
and the room) playing its demo used about 9% of one core of a cloud
container at 1x and 48 kHz, built as the Rack SDK builds (clang -O3
-fno-builtin, no auto-vectorization), the nylon lyre harp alike and the gut
lyre 7%, where 0.6.2 used 16% and 15%. 0.7.5's 27-string harps (54
waveguides) cost about 1.6 times as much, alternating builds over a note
every half second, and the gut lyre the same as before. The strings' dispersion stages run
stage by stage across all the waveguides, so their chains overlap, and the
modes, the strings' filters and the bridge solve are written with two-lane
vector types, which the SDK compiler keeps where it vectorizes nothing by
itself. On a bar centred on the top most modes are even or odd about its
middle, and their passes skip the bar motions they cannot meet. Once everything has died away below -140 dBFS for
half a second the engine sleeps, and a sleeping instance costs next to
nothing until the next pluck.
From 0.13.2 the modes read one table of their shapes at the bridge, each
mode's state scaled by the root of its gain, and a CPU with AVX2 and FMA3
runs fused kernels (Reason's build never does; its output differs from
theirs by about 160 dB under the signal); from 0.13.7 that table drops
modes more than 80 dB under the strongest (70 dB from 0.13.14, 60 dB from 0.13.15) and stores its scaled shapes in
single precision (`17 KB` in place of `34 KB`), accumulating bar force and
bar pull four modes to a vector (`Float4`) while keeping every mode's
resonator and radiation in `double`; once every string has died away it sums
them in `double` too, so that the tail decays to sleep (0.13.11). The engine
needs neither flush-to-zero nor denormals-are-zero from its host: where a
dying tail would reach subnormal numbers it writes zeros (0.13.3). On the stress
phrase the portfolio sets (a chord of eight re-struck note by note under
the pedal, a second chord on top, then again) the harps' worst 256-frame
block took 11% of a loaded development machine's core in a build with the
Rack's flags, above the 10% ceiling, and 10% natively
([measurements](Docs/benchmarks/cpu-consolidation-2026-11-09.md)). A
second pass found 0.3% more in the steady state
([2026-11-10](Docs/benchmarks/cpu-fix-pass-2026-11-10.md)), 0.13.6 cut
another 9-13% of the Rack-like steady instructions (8-15% off median
calling-thread callback time on an ARM64 development machine, bit-identical),
and 0.13.7 cuts a further 16% of the harps' Rack-like steady instructions
and 4% of the gut lyre's (18-19% and 4% off median calling-thread callback
time; 12% and 2% instructions, 16-18% and 7% callback time natively),
bringing the stress phrase's worst 256-frame block to 7.2-7.4% in the
Rack-like build and 6.6-6.7% natively on that development machine
([2026-11-14](Docs/benchmarks/cpu-optimization-2026-11-14.md)).

## Known gaps

- The four physical-realism mechanisms that followed 1.0.0 (C to F, see
  1.0.1) are on by default but have not been chosen by ear, and How it
  works still describes 1.0.0 where they change it: with D the lyre harps'
  box is 24.5 x 39.6 cm with a 3.2 mm top, a 7 cm hole and a 148 Hz air mode
  (not 20 x 30 cm, 3 mm, 6 cm and 205 Hz), and with F the microphones are
  studio cardioids. `PhysicalRealismConfig::baseline()` plays 1.0.0
  bit for bit. They also cost CPU, D's body most (466 modes against 1.0.0's
  289): on the development machine (2026-12-19) the stress phrases' worst
  block is 10.4-10.9% on the lyre harps after that day's CPU round
  (11.0-11.5% before), over the 10% ceiling that `Aculyre.CpuBudget` warns
  at, and the steel demo renders about 25% slower than with `baseline()`
  ([measurements](Docs/benchmarks/cpu-2026-12-19.md)).
- No body is measured: every soundbox is a plate-and-air model with assumed
  dimensions, so where its modes fall against the strings is a guess, and that
  sets which notes are loud, which are dead and how fast they decay. The
  lyre harps' top is 3 mm, the thickness the sampled lyre harps are built
  with, its first mode at 434 Hz (from 0.10.0; 821 Hz on the 6 mm top
  before). Until 0.10.0 the 6 mm top's mode drained the treble: plucked
  alone at velocity 0.7, the steel A5's fundamental fell 38 dB from 0.12 to
  0.7 s and G5's 23, where D5 to F5 fell 8 to 15. The DR lyre harp's G5
  falls as fast (60 dB/s), but its G#5 does not; until a lyre harp is
  measured, which notes its top drains is a guess. Published small
  soundboxes only bound it. A
  12-string kokle on a 3 mm spruce top (G3 to D5) rings at Q 18 to 29 from
  290 to 700 Hz (Peekna and Rossing, Forum Acusticum 2005, Fig. 3), where
  the model's modes below 1 kHz sit at Q 20 to 23. A lever harp's bridge
  admittance, scaled by its string's impedance, peaks near -46 dB and
  mostly runs -50 to -70 dB (Woodhouse, J. Sound Vib. 523 (2021), Fig. 4);
  the steel lyre harp's on the 6 mm top (0.7.2 to 0.9.0), scaled by its
  A4's, ran a median -53 to -66 dB by octave from 200 Hz to 6.4 kHz and
  peaked at -36 dB at 811 Hz, in the harp's range; the 3 mm top before
  0.7.2 ran -44 to -53 and peaked at -25 dB at 455 Hz. How much a lyre harp's small top couples, no
  measurement says.
- The box's air is a rigid rectangular cavity, its interior mass on the
  plates left out (the outside's is kept), and the lyre harp's soundhole
  position, 0.70 of the way up the top, is assumed. Maple has no published
  loss factors in all three directions, so the back and the gut lyre's top
  keep one loss for every mode.
- The player's body loss is Acustra's guitar posture, authored there: no
  player's contact with a lyre has been measured.
- Nylon and gut damping follow one published fit to measured harp strings,
  not strings from these instruments; gut varied most from string to string
  in that study.
- The bridge bar bends as a free beam of an assumed maple section; no
  lyre's bar is measured, and the bends cost 1.4 to 1.8 times the CPU of a
  rigid bar. The body's mode damping is a point in a guitar bridge's
  measured spread, chosen by ear ([decisions](Docs/decisions.md)).
- Against a recorded lyre harp A4, the model's fundamental decays slower
  (9 against 32 dB/s over 80-450 ms; 42, drained by the 3 mm top's 467 Hz
  mode, before 0.7.2), and its partials are less inharmonic (B = 2.4e-4 against 4.0e-4). The lyre
  harp phrase's other strings do not follow: fitted over each note's
  partials to 6 kHz, its D4, E4 and G4 read 1.5e-4 to 3.0e-4 where the
  model's read 2.3e-4 to 4.0e-4, and its A4 and B4 3.6e-4 to 4.0e-4 where
  the model's read 1.6e-4 to 1.9e-4, a jump at A4 that no smooth run of
  gauges makes. The sampled DR lyre harp, another harp and player, jumps at
  its A4 string too (1.6e-4 on G4, 4.3e-4 on the A4 string), and from there
  up its strings are 1.9 to 3.8 times the model's. The body and the string
  gauges are both assumed. B2 to G3
  are wound as the string set for a harp tuned up from D3 winds its four
  lowest strings, C3 and B2 continuing its gauges, and no set for a
  27-string harp lists them. The DR harp's G3 reads as plain wire (5.3e-4
  against the model's 1.7e-4).
- Against the DR lyre harp, note by note, the model's fundamentals still
  decay slower than the recording's from 0.08 to 0.6 s: rms log2 of the
  model's rate over the recording's `1.02` on the recording's 16 strings
  (partials 2-6 `0.81`), `1.76` and `0.69` on all 27, where A#4 rises on a
  two-plane beat (-2 dB/s against 15). C4 falls at 6.0 dB/s against the
  recording's 9.6, and C5 to G5 at 17 to 33 against 46 to 60. Before the
  3 mm top (0.10.0), both recordings, the DR and the Lyre Lyre, put the
  body's response from 250 to 500 Hz 8 to 20 dB above the model's in
  third-octaves, where the model was 3 to 4 dB strong at 630 to 800 Hz: the
  6 mm top's first mode at 821 Hz was likelier too high for these small
  mahogany boxes. The 3 mm top moves the shape and the evenness toward the
  Lyre Lyre but scatters the per-string decays against the DR harp; it was
  chosen by ear, not by these measurements. With each note at equal power
  over the first 0.3 s the shipped model carries 3 to 6 dB more than the DR
  harp from 400 to 630 Hz and 8 to 10 dB less from 5 to 8 kHz. The 6 mm
  top (0.7.2 to 0.9.0) had been chosen on
  these notes among 3 to 8 mm; it put the 0.8 to 1.3 kHz peak, where the
  recording's is, within 2.3 dB, which the 3 mm top had left 1 to 8 dB short
  ([benchmark](Docs/validation/dr-lyre-harp-benchmark-2026-10-29.md), [2026-10-30](Docs/validation/lyre-recordings-benchmark-2026-10-30.md),
  [decisions](Docs/decisions.md)). The other lyre harp recording disagrees:
  replaying its phrase (Freesound 649925, D4 to B4), the 6 mm top left
  the fundamentals 8 to 15 dB short and the shape 11.2 dB rms from the
  recording's, where the 3 mm top's sat 8.1.
- The lyre harps' back is a flat, clamped 4 mm maple plate: the thickness
  and the clamped edge are assumed, as is the top's, and it radiates only its
  net volume. A 3 mm back (air mode 208 Hz, back modes at 410 and 531 Hz)
  was heard against it and the difference called small; the recordings are
  indifferent to a 4 mm back and mildly against 3 mm.
- Plucked alone, the model's low strings ring far longer than any recorded
  lyre harp's: fundamentals B2 to F3 fall 3.8 to 7.9 dB/s on the steel harp
  (a 60 dB decay in 8 to 16 s) and 6.8 to 10.3 dB/s on the nylon, and the back
  plate leaves them unchanged. The strings' own losses set it (G3's intrinsic
  T60 is 14 s); the DR lyre harp's G3 to A#4 fundamentals fall 7 to 27 dB/s.
  The 3 mm top shortens it and costs the treble elsewhere (see above).
- The parallel polarisation reaches the body by a stand-in path: it tips
  the bar toward the yoke, which is what the string's pull along its own
  length does. A sideways pull at the bar's top is a moment about the
  string's axis, which rocks and bends the bar instead, as Acustra derives
  it for a guitar saddle. That path was built and measured on the replayed
  phrase over eight seeds. It couples the plane so weakly at its
  fundamental that the G4's fundamental decays at about 1 dB/s against the
  recording's 17 (the stand-in's 10), and the D4's and E4's at 4 and 6
  against 7 and 8 (the stand-in's 8). Near the bar's ends the bends' slopes
  couple the treble strings strongly instead: A5's partials land 10 cents
  off the stiff-string law and the top strings 3.6 dB off the even touch.
  The recordings point to a loss the model lacks rather than to that path,
  so the stand-in stays. With the 6 g bar it moves some partials by up to
  about 11 cents.
- Strings under a strong body mode sit a few cents off. Each string is
  tuned to what it sounds a second after the pluck, but a mode close to a
  note pulls the sounding pitch as it decays: the nylon harp's G#3 lever
  note, under the `205 Hz` air mode, reads `4.9` cents sharp over
  `0.35-1.35 s`, the steel harp's F#4 lever note `3.0` flat; every other
  string and lever note is within `3` cents (idle strings held, velocity 64).
- No axial force. A plucked string's stretch pulls on its end at twice each
  partial's frequency, growing as the square of the pluck. A harp's strings
  meet its soundboard at 35 degrees, and there the octave this adds matches
  the fundamental's height even for gentle plucks (Woodhouse, J. Sound Vib.
  523 (2021), Sec. 4.2). Here the strings run along the top to a tie bar
  1 cm high, where that pull only tips the bar. Estimated from the
  published formulas, it reaches the top's lower modes about 27 dB under
  the fundamental's drive on G5 plucked at full strength, and some 40 dB
  under on A4 at its touch. The strings' lengthwise stiffness, which raises
  a strung harp's soundboard modes, is left out too.
- The dispersion fit stops at 5 kHz, and above it the bass strings'
  partials fall flat of the law: at 48 kHz the design leaves them up to 33
  cents flat by 8 kHz on the wound steel G3, 69 on the steel A3 and 104 on
  the gut D3. Holding them to 8 kHz would take up to eight second-order
  sections a string, where two to four hold them to 5 kHz, for partials
  that sound 56 to 70 dB below a steel A3's strongest over its first
  0.1 s at velocity 0.7 (64 to 80 on the wound G3, 87 to 100 on the gut
  D3).
- At 1x, the back panel's default, the top octave from 10 to 16 kHz sits
  0.6 to 1.1 dB below the 4x sound on the lyre harps and 0.2 dB above it on
  the gut lyre, playing every string in turn, dry. Until 0.7.0 it sat 1.5
  to 1.65 dB below on the lyre harps: the bilinear transform narrowed each
  mode's band near Nyquist, which each mode's radiation now makes up for.
  The rest is not measured apart. Near the pluck's comb notches single
  partials also land up to 16 dB apart between rates (the steel A5's 13th
  and 14th).
- No spatially resolved fingertip model, buzzing or string-to-string contact.
  Re-plucks use phase-equivalent point contact; MUTE and note-off combine
  point contact with an authored distributed-loss share. The release is a stand-in for the slip
  Chadefaux, Le Carrou and Fabre model (JASA 133 (2013) 2444): its 0.053 ms
  is one harpist's plucks near the fingertip in their lab, while ten
  harpists playing chords and arpeggios slipped 0.2 to 1.5 mm, mostly 0.5
  to 1.2 (their Table V). How the slip lengthens with a softer pluck, to
  0.8 mm at the softest, the slip's 40% scatter, and where the hand
  touches a string to stop it (where it plucked), are authored, not
  measured.
- Replaying the lyre harp phrase (Freesound 649925) with each note at the
  pluck point fitted to it, the steel lyre harp falls 3.6 dB short of the
  recording from 1.25 to 5 kHz and 4.6 dB from 6 to 10 kHz, where a
  quarter-length pluck leaves 1 dB and 0.47 about 4 (0.6.0 plucks at
  0.27, near the quarter). That
  long-term spectrum also weighs each note's loudness, which the recording
  does not give (every note is replayed at velocity 0.7). Note by note,
  each partial's level under its fundamental, on the phrase's five cleanest
  notes, matches the recording's to 4 kHz (band medians within 3.4 dB,
  either way) and falls short above it: 7 to 9 dB from 4 to 6 kHz and 15 to
  21 dB from 6 to 9 kHz, alike from 45 to 300 ms after the pluck, so the
  strings lose their treble no faster than the recording's. 0.6.0's nail,
  its apex rounded over a millimetre, raised it about 1 dB, and an instant
  release, as a nail's now is, would still leave 2.3 dB from 1.25 to 5 kHz, so the rest lies in the assumed body, the microphones or the
  recording, which one unmeasured recording cannot separate. The DR lyre
  harp's single notes, another player and microphones, show the same
  shortfall: 6 to 18 dB from 5 to 10 kHz with each note at equal power, in
  the partials from the first 10 ms on, at any of the pluck points tried.
- The top's mode frequencies are a clamped plate's (Warburton), but its
  mode shapes and the volumes they move are a simply supported plate's.
  Clamped beam shapes were tried and left the dead notes deader without
  adding treble.
- The nail and the plectrum are authored: no nail or plectrum pluck on a
  lyre is measured, and the plectrum's reach is fitted on an archtop
  guitar. Against the finger at velocity 90 the nail is only a little
  brighter, because the fingertip already lets go in 0.03 ms.
- The 27-string lyre harps keep the 16-string harp's soundbox and bridge
  bar, its strings closer together on the bar: a 27-string harp is larger,
  so where its body's modes fall is a guess beyond the smaller one's. The
  comparisons with recordings above were measured on the 16-string harps
  before 0.7.5 and not repeated with the eleven added strings ringing in
  sympathy.
- The artificial range past the strings is no instrument's: the edge
  string keeps its own gauge, tension and losses at a length no harp would
  give it, its dispersion takes the first-order fit alone, without the
  second-order sections, so a bass key's upper partials drift further from
  the stiff-string law, and each end plays one key at a time.
- The damping hand uses a phase-equivalent contact on the folded string loop.
  Its shorter mirror arc preserves ideal-string modal participation and stays
  inside the live delay as pitch bends, with passive fractional scattering.
  The dispersion filters are lumped rather than distributed along the string;
  a physical stiff-string contact's high-partial phases therefore remain an
  approximation. At extreme bend/position combinations where even the short
  arc exceeds the live delay, its separation is bounded symmetrically.
- The gut lyre's ten added strings are no reconstruction's: their gauges,
  the slanted yoke and the 6 mm spacing are assumed, and the box and bridge
  bar are still the six-string lyre's.
- The piezo takes every pluck's held force as long held. A plectrum pushes
  a string for less time than a finger holds it, perhaps no longer than the
  preamp's coupling takes to forget a force, and how long is not modelled: its
  thump on the piezo may be too large.
- The piezo's mechanical seat is still a one-way observation filter on the
  rigid-junction force; it is not a reciprocal compliant bridge termination.
  Its stiffness is Acustra's scaled to the bar length, while the electrical
  element/cable/preamp are the documented guitar reference, not measured on
  a lyre. Electrical backreaction is small for these assumptions: the
  open/short stiffness change is below 0.11% (under one cent in resonance),
  but this bound does not validate the separate mechanical-seat approximation.
- Designing an instrument is not real-time safe; the Performer designs all
  three at startup, which a front end must allow for: about 1.3 s on one
  core of a cloud container at 48 kHz (1.7 s before 0.7.8), where 0.7.4 took
  0.7 s, since the
  harps' eleven added strings and every key of the artificial range are
  designed and tuned to the bridge with them.
- Soft plucks remain less even from string to string than hard ones. A soft
  pluck is dark (0.13.1), so its level is its fundamental's, which each
  string's place against the lowest soundbox modes sets, while the touch that
  evens the scale is fitted at velocity 90 alone. From 0.13.7 the finger's
  slip release below velocity 64 follows that touch (`touch^-1.2`, capped at
  `3.2`), by the owner's selection ([decisions](Docs/decisions.md)): at
  velocity 32 (first 300 ms, 8-take mean) the gut lyre's 6-neighbour spread
  halves from `2.37` to `1.30 dB rms` (worst outlier `5.06` to `3.06 dB`),
  while the steel and nylon harps — whose touch carries an 8:1 bass-to-treble
  soundbox slope — slip off slower and warmer in the treble (`1.42` to
  `1.75 dB rms` and `1.38` to `1.84 dB rms`, worst `5.64` and `5.11 dB`,
  where velocity 110 stands `0.3 dB rms`;
  [audit](Docs/validation/consolidation-audit-2026-11-09.md)).
- No plug-in yet. The Rack Extension's 0.4.0d1 has been played in Recon
  from a local build; it has not been through Reason Studios' acceptance.

## Build

The build uses the pinned `protocodus/dsp-shared-lib` submodule.

```sh
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
ctest --test-dir build -L '^unit$' --output-on-failure
ctest --test-dir build -L '^audio$' --output-on-failure
ctest --test-dir build -L '^perf$' --output-on-failure
Tools/render_demo_set.sh build <output-directory>
build/RenderAculyreDemo --report 0
```

Every test carries one tier label: `unit`, `audio`, `perf` or `fuzz`.
`AculyreDSPCxx17` builds the engine as C++17 without exceptions, as the Rack
toolchain would. `Aculyre.Engine` checks tuning, the bass string's partials,
the pluck point's missing harmonic, stability, determinism, block-size
invariance and sympathetic coupling; `Aculyre.DemoMidiSources` checks that the
committed phrases are what `Tools/write_preset_midi.py` writes. `Aculyre.ModeBank`
holds the soundbox's kernels to a mode-by-mode sum, `Aculyre.Denormals`
plays dying tails with flush-to-zero off and requires the CPU's
subnormal flags to stay clear, and `Aculyre.DspFuzzReplay` runs the fuzz
target on any reproducers committed in `Tests/Fixtures/fuzz/`, then on seeded
inputs. In the
`audio` tier, `Aculyre.AudioDemos` and `Aculyre.MoreDemos` render every
README demo twice and require it finite, audible, under the output ceiling,
8–12 s long and bit-identical, and `Aculyre.Keyboard0` to `2` play every key
through each preset. `Aculyre.CpuBudget` (`perf`, Release without sanitizers
only) times the demos and the portfolio's stress phrase on one thread against
the budget in `Tools/RenderPresetDemos.cpp`, and warns when a 256-frame block
takes more than 10% of a core; these are development-machine figures, not
Reason's.

The options: `ACULYRE_BUILD_TOOLS` (on) builds the renderers and analysis
tools with their `audio` and `perf` tests; `ACULYRE_ENABLE_SANITIZERS` builds
everything with AddressSanitizer and UndefinedBehaviorSanitizer;
`ACULYRE_BUILD_FUZZER` (Clang with libFuzzer) builds `AculyreDspFuzz` and
its two-minute `fuzz` test `Aculyre.DspFuzz`; `ACULYRE_REQUIRE_PYTHON_TESTS`
fails the configuration when Python 3 is missing rather than leaving
`Aculyre.DemoMidiSources` out. CI runs the `unit`, `audio` and `perf` tiers on
Linux, the `unit` tier on macOS and Windows, and the `unit` and `fuzz` tiers
under the sanitizers:

```sh
cmake -S . -B build-san -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_CXX_COMPILER=clang++ \
  -DACULYRE_ENABLE_SANITIZERS=ON -DACULYRE_BUILD_FUZZER=ON
cmake --build build-san --parallel 2
ctest --test-dir build-san -L '^(unit|fuzz)$' --output-on-failure
```

The README demos and their table come from the shared renderer, and are
committed from its render until a main build renders them:

```sh
build/RenderAculyrePresetDemos --jobs 2 Docs/audio/midi "$staging"
build/RenderAculyrePresetDemos --more --jobs 2 Docs/audio/midi/more "$staging/more"
python3 Tools/update_readme_blocks.py demos --readme README.md --manifest "$staging/demos.json"
cp "$staging"/[0-9][0-9]-*.wav Docs/audio/ && cp "$staging"/more/[0-9][0-9]-*.wav Docs/audio/more/
```

`RenderAculyreNotes` plucks every string of a preset alone, one WAV per note,
and `Tools/compare_lyre_harp_samples.py` (NumPy and SciPy) measures those
against the DR Plucked Lyre Harp's samples, fetched separately; its head
gives the commands and the protocol.

## Licensing

Aculyre's source is available under the [PolyForm Noncommercial License
1.0.0](LICENSE). The string loss sections and the Thiran design are copied from
Acustra, under the same licence and owner. The body's mode Q statistics are
summarised from Acustra's measured bridge, adapted from Robert Mores' archive
for the acoustical documentation of guitars (CC BY 4.0). The comparison
recordings, Freesound 722897 ("Lyre harp single note", Biggertigger2006) and
191883 ("Lyre.flac", Hedmarking), are CC0 1.0 and are not stored here, and
neither are DeadRobot's DR Plucked Lyre Harp samples (deadrobotmusic.com) or
anything rendered from them.
