#include "DrumVoice.h"
#include "DrumSound.h"

DrumVoice::DrumVoice(juce::AudioProcessorValueTreeState &apvts,
                     int assignedTrackIndex)
    : state(apvts), assignedTrackIndex(assignedTrackIndex) {

  // Phase Reset for stability
  oscillator.reset();
  oscPhase = 0.0;
  pitchExpEnv = 1.0f;

  currentTrackIndex = assignedTrackIndex;

  // Initialize DSP logic
  // Use a linear ramp for the main oscillator to allow manual waveform
  // derivation
  oscillator.initialise([](float x) { return x; });
  lfo.initialise([](float x) { return std::sin(x); });

  // Random Seed
  random.setSeedRandomly();

  // Default Envelope setup
  ampEnv.setSampleRate(sampleRate);
  pitchEnv.setSampleRate(sampleRate);
  punchEnv.setSampleRate(sampleRate);
}

bool DrumVoice::canPlaySound(juce::SynthesiserSound *sound) {
  if (auto *drumSound = dynamic_cast<DrumSound *>(sound)) {
    // HARD LOCK: Each voice ONLY plays the sound that matches its track index.
    return drumSound->getTrackIndex() == assignedTrackIndex;
  }
  return false;
}

void DrumVoice::startNote(int midiNoteNumber, float velocity,
                          juce::SynthesiserSound *sound,
                          int currentPitchWheelPosition) {
  int trackIdx = assignedTrackIndex;
  currentTrackIndex = trackIdx;

  // 1. ABSOLUTE RESET
  oscillator.reset();
  lastOscPhase = 0.0f; // Reset S&H tracker
  driftPhase = (random.nextFloat() * 2.0f *
                juce::MathConstants<float>::pi); // Random start
  ampEnv.reset();

  pitchEnv.reset();
  punchEnv.reset();
  lowPassFilter.reset();
  highPassFilter.reset();

  updateParams(trackIdx);

  // Velocity influence
  currentLevel = velocity;
  trackVol =
      getParamValue(Params::getParamID(trackIdx, Params::TrackVolume)) / 100.0f;

  // 2. Base Frequency Calculation
  float pitchVal = getParamValue(Params::getParamID(trackIdx, Params::Pitch));
  float octave =
      (float)getParamValue(Params::getParamID(trackIdx, Params::Octave));
  int octaveShift = (int)std::round(octave) - 5; // Centered on 5 for 0-10 range
  baseFrequency = pitchVal * std::pow(2.0f, (float)octaveShift);

  // Hard clamp for sub-bass depth
  baseFrequency = std::max(0.1f, baseFrequency);

  // 3. SNAPPY SWEEP INITIALIZATION (Zap Overhaul v4 - EXTREME)
  float pAmount =
      getParamValue(Params::getParamID(trackIdx, Params::PitchEnvAmount));
  float pSpeed = getParamValue(
      Params::getParamID(trackIdx, Params::PitchSpeed)); // -100 to 100

  pitchExpEnv = 1.0f; // Start at max influence

  // Aggressive Speed Scaling:
  // -100 -> 2000ms (Very Slow)
  //  0   -> 100ms
  //  50  -> 5ms
  //  100 -> 0.01ms (Extreme Physics Pip)
  float speedNorm = (pSpeed + 100.0f) / 200.0f; // 0 to 1
  // ULTRA FAST: 0.001ms top speed (5x faster than previous)
  float decayMs = 2000.0f * std::pow(0.0000005f, speedNorm);
  if (decayMs < 0.001f)
    decayMs = 0.001f;

  pitchExpDecayCoeff = std::exp(-1.0 / (sampleRate * (decayMs / 1000.0)));

  // REVIVE Pitch ADSR (Restore user control)
  juce::ADSR::Parameters pitchParams;
  pitchParams.attack =
      getParamValue(Params::getParamID(trackIdx, Params::PitchAttack)) /
      1000.0f;
  pitchParams.decay =
      getParamValue(Params::getParamID(trackIdx, Params::PitchDecay)) / 1000.0f;
  pitchParams.sustain =
      getParamValue(Params::getParamID(trackIdx, Params::PitchSustain)) /
      100.0f;
  pitchParams.release =
      getParamValue(Params::getParamID(trackIdx, Params::PitchRelease)) /
      1000.0f;
  pitchEnv.setParameters(pitchParams);
  pitchEnv.noteOn();
  oscPhase = 0.0;

  // Trigger All Envelopes
  juce::ADSR::Parameters ampParams;
  ampParams.attack =
      getParamValue(Params::getParamID(trackIdx, Params::AmpAttack)) / 1000.0f;
  ampParams.decay =
      getParamValue(Params::getParamID(trackIdx, Params::AmpDecay)) / 1000.0f;
  ampParams.sustain =
      getParamValue(Params::getParamID(trackIdx, Params::AmpSustain)) / 100.0f;
  ampParams.release =
      getParamValue(Params::getParamID(trackIdx, Params::AmpRelease)) / 1000.0f;
  ampEnv.setParameters(ampParams);
  ampEnv.noteOn();

  // Explicit Punch trigger (consistent burst)
  juce::ADSR::Parameters punchParams;
  punchParams.attack = 0.0f;
  punchParams.decay = 0.01f; // 10ms fixed
  punchParams.sustain = 0.0f;
  punchParams.release = 0.01f;
  punchEnv.setParameters(punchParams);
  punchEnv.noteOn();

  // Waveform selection is now handled directly in renderNextBlock for
  // robustness

  // Oscillator LFO (Vibrato)
  float lfoShape =
      getParamValue(Params::getParamID(trackIdx, Params::OscLfoShape));
  float lfoRate =
      getParamValue(Params::getParamID(trackIdx, Params::OscLfoRate));
  float lfoAmount =
      getParamValue(Params::getParamID(trackIdx, Params::OscLfoAmount));

  // Configure LFO shape: 0=sine, 1=square, 2=saw, 3=triangle
  int lfoShapeInt = (int)lfoShape;
  switch (lfoShapeInt) {
  case 0:
    lfo.initialise([](float x) { return std::sin(x); });
    break;
  case 1:
    lfo.initialise([](float x) { return x < 0.0f ? -1.0f : 1.0f; });
    break;
  case 2:
    lfo.initialise([](float x) { return x / juce::MathConstants<float>::pi; });
    break;
  case 3:
    lfo.initialise([](float x) {
      return (2.0f / juce::MathConstants<float>::pi) * std::asin(std::sin(x));
    });
    break;
  default:
    lfo.initialise([](float x) { return std::sin(x); });
    break;
  }

  lfo.setFrequency(lfoRate);
  // LFO depth: amount % of base frequency, up to 50Hz or 50% of base freq
  lfoDepthGain = (lfoAmount / 100.0f) * std::min(baseFrequency * 0.5f, 50.0f);

  // Filter Reset
  lowPassFilter.reset();
  highPassFilter.reset();

  float cutoff = getParamValue(Params::getParamID(trackIdx, Params::Cutoff));
  float res = getParamValue(Params::getParamID(trackIdx, Params::Resonance));

  lowPassFilter.setCutoffFrequency(cutoff);
  lowPassFilter.setResonance(res);
  lowPassFilter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);

  // Highpass Filter
  float hpCutoff =
      getParamValue(Params::getParamID(trackIdx, Params::HPCutoff));
  float hpRes =
      getParamValue(Params::getParamID(trackIdx, Params::HPResonance));

  highPassFilter.setType(juce::dsp::StateVariableTPTFilterType::highpass);
}

void DrumVoice::stopNote(float velocity, bool allowTailOff) {
  ampEnv.noteOff();
  if (!allowTailOff) {
    clearCurrentNote();
    ampEnv.reset();
  }
}

void DrumVoice::setCurrentPlaybackSampleRate(double newRate) {
  juce::SynthesiserVoice::setCurrentPlaybackSampleRate(newRate);
  sampleRate = newRate;

  juce::dsp::ProcessSpec spec;
  spec.sampleRate = newRate;
  spec.maximumBlockSize = 1024; // Standard safe maximum
  spec.numChannels = 1;

  oscillator.prepare(spec);
  lfo.prepare(spec);
  lowPassFilter.prepare(spec);
  highPassFilter.prepare(spec);

  ampEnv.setSampleRate(newRate);
  pitchEnv.setSampleRate(newRate);
  punchEnv.setSampleRate(newRate);
}

void DrumVoice::pitchWheelMoved(int newPitchWheelValue) {}

void DrumVoice::controllerMoved(int controllerNumber, int newControllerValue) {}

void DrumVoice::renderNextBlock(juce::AudioBuffer<float> &outputBuffer,
                                int startSample, int numSamples) {
  if (!isVoiceActive())
    return;

  // Step 3d: Final Modulation Restoration (Pitch Sweeps, LFO, Punch)
  float waveTypeVal =
      getParamValue(Params::getParamID(currentTrackIndex, Params::Waveform));
  int waveType = (int)waveTypeVal;

  float trackVolLocal = getParamValue(Params::getParamID(currentTrackIndex,
                                                         Params::TrackVolume)) /
                        100.0f;
  float pan = getParamValue(
      Params::getParamID(currentTrackIndex, Params::Pan)); // -100 to 100
  pan /= 100.0f;                                           // -1 to 1

  float lGain =
      std::cos((juce::MathConstants<float>::pi / 4.0f) * (1.0f + pan)) * 1.414f;
  float rGain =
      std::sin((juce::MathConstants<float>::pi / 4.0f) * (1.0f + pan)) * 1.414f;

  // Get Modulation Params
  float pitchEnvAmt = getParamValue(Params::getParamID(
                          currentTrackIndex, Params::PitchEnvAmount)) /
                      100.0f;

  float punchAmt =
      getParamValue(Params::getParamID(currentTrackIndex, Params::Punch)) /
      100.0f;

  // Get Base Filter Params
  float lpBaseCutoff =
      getParamValue(Params::getParamID(currentTrackIndex, Params::Cutoff));
  float lpRes =
      getParamValue(Params::getParamID(currentTrackIndex, Params::Resonance));
  float hpBaseCutoff =
      getParamValue(Params::getParamID(currentTrackIndex, Params::HPCutoff));
  float hpRes =
      getParamValue(Params::getParamID(currentTrackIndex, Params::HPResonance));

  float lpEnvAmount =
      getParamValue(Params::getParamID(currentTrackIndex, Params::FilterEnv)) /
      100.0f;
  float hpEnvAmount = getParamValue(Params::getParamID(currentTrackIndex,
                                                       Params::HPFilterEnv)) /
                      100.0f;

  // Safety: Clamp Base Resonance
  lpRes = std::max(0.1f, std::min(10.0f, lpRes));
  hpRes = std::max(0.1f, std::min(10.0f, hpRes));

  lowPassFilter.setResonance(lpRes);
  highPassFilter.setResonance(hpRes);

  for (int i = 0; i < numSamples; ++i) {
    float envVal = ampEnv.getNextSample();
    float pEnvVal = pitchEnv.getNextSample();
    float punchVal = punchEnv.getNextSample();

    // 0. Update LFO State
    float lfoRate = getParamValue(
        Params::getParamID(currentTrackIndex, Params::OscLfoRate));
    float lfoAmt = getParamValue(Params::getParamID(currentTrackIndex,
                                                    Params::OscLfoAmount)) /
                   100.0f;
    lfo.setFrequency(lfoRate);
    float lfoVal = lfo.processSample(0.0f);

    // Calculate LFO Depth Gain (Mapping amount to useful ranges)
    // For Pitch: +/- 2 octaves max (Frequency * 4)
    // For Filter: +/- 5000 Hz
    // For Amp: 0 to 1
    lfoDepthGain = lfoAmt;

    // 1. Calculate Frequency Modulation (Extreme Physics v4)

    // -------------------------------------------------------------------------
    // 1. FREQUENCY MODULATION (Pitch/Zap)
    // -------------------------------------------------------------------------
    float modFreq = baseFrequency;

    // Combined Sweep: Ultra-Zap + User ADSR
    if (std::abs(pitchEnvAmt) > 0.001f) {
      // POWER RANGE: Increased to 15 octaves for maximum depth
      float sweepRange = std::pow(2.0f, std::abs(pitchEnvAmt) * 15.0f);

      // Combine the ultra-fast Zap transient (pitchExpEnv)
      // with the user-defined ADSR (pEnvVal)
      float combinedEnv = std::max(pitchExpEnv, pEnvVal);

      if (pitchEnvAmt > 0)
        modFreq *= (1.0f + (sweepRange - 1.0f) * combinedEnv);
      else
        modFreq /= (1.0f + (sweepRange - 1.0f) * combinedEnv);
    }

    // Decay the exponential envelope
    pitchExpEnv *= pitchExpDecayCoeff;
    if (pitchExpEnv < 0.0001f)
      pitchExpEnv = 0.0f;

    // Harder Exponential Punch (Multiplicative frequency burst)
    if (punchAmt > 0.001f) {
      modFreq *= (1.0f + (punchAmt * 15.0f * punchVal)); // 15x boost for click
    }

    // Vibrato (Osc LFO) -> LfoDest Logic
    int lfoDest = (int)getParamValue(
        Params::getParamID(currentTrackIndex, Params::OscLfoDest));

    // DEST 0: Pitch
    if (lfoDest == 0 && lfoDepthGain > 0.0f) {
      // Map amount to frequency modulation (up to 2 octaves)
      modFreq *= std::pow(2.0f, lfoVal * lfoDepthGain * 2.0f);
    }

    // Analog Drift
    driftPhase += 0.0005f;
    float drift = std::sin(driftPhase) + (random.nextFloat() * 0.05f);
    driftValue = driftValue * 0.99f + drift * 0.01f;
    modFreq *= (1.0f + (driftValue * 0.003f));

    // Safety: Clamp frequency
    float finalFreq = std::max(1.0f, std::min(20000.0f, modFreq));

    // 2. Manual Phase Accumulation (More robust for custom switching)
    float dt = finalFreq / (float)sampleRate;
    oscPhase += dt;
    if (oscPhase >= 1.0)
      oscPhase -= 1.0;

    float phaseRad = oscPhase * 2.0 * juce::MathConstants<float>::pi;
    float normPhase = (float)oscPhase;

    // 2. Waveform Calculation
    float sample = 0.0f;

    // We can use the phase from juce::dsp::Oscillator (assuming it returns the
    // function result) OR we use the phase manually.
    // oscillator.processSample(0.0f) returns the lambda result. To be safe and
    // robust, we'll use a switch on waveType.

    switch (waveType) {
    case 0: // Sine (Pure)
      sample = std::sin(phaseRad);
      break;
    case 1: // Square (PolyBLEP)
      sample = (normPhase < 0.5f) ? 1.0f : -1.0f;
      sample += getPolyBLEP(normPhase, dt);
      sample -= getPolyBLEP(std::fmod(normPhase + 0.5f, 1.0f), dt);
      break;
    case 2: // Sawtooth (PolyBLEP)
      sample = (2.0f * normPhase) - 1.0f;
      sample -= getPolyBLEP(normPhase, dt);
      break;
    case 3: // Noise (White)
      sample = (random.nextFloat() * 2.0f - 1.0f);
      break;
    case 4: // SNARE POP (Bursty Noise)
    {
      // High-passed impulsive noise
      float rawNoise = (random.nextFloat() * 2.0f - 1.0f);
      // Square the noise to make it "poppier" (more transients)
      sample =
          std::pow(std::abs(rawNoise), 0.5f) * (rawNoise > 0 ? 1.0f : -1.0f);

      // Add a tiny bit of the fundamental for "thump"
      sample = (sample * 0.8f) + (std::sin(phaseRad) * 0.2f);
      break;
    }
    default:
      sample = std::sin(phaseRad);
      break;
    }

    // Saturation (Analog Warmth)
    // Soft clip the raw oscillator slightly before filter
    sample = std::tanh(sample * 1.5f);

    // 2. Smart Amplitude Curve
    // Transform linear ADSR into a steep exponential for "snappy" analog feel
    // 3. Amplitude + LFO
    float smartEnv = std::pow(envVal, 2.5f);

    // DEST 2: Amp (Tremolo)
    if (lfoDest == 2 && lfoDepthGain > 0.0f) {
      // lfoDepthGain is frequency-dependent, let's just use raw lfoAmount param
      float rawLfoAmt = getParamValue(Params::getParamID(
                            currentTrackIndex, Params::OscLfoAmount)) /
                        100.0f;
      float tremolo = 1.0f + (lfoVal * rawLfoAmt);
      smartEnv *= std::max(0.0f, tremolo);
    }

    sample *= smartEnv * currentLevel * trackVolLocal;

    // Safety 1: After Osc and Env
    if (!std::isfinite(sample))
      sample = 0.0f;

    // 2. Filter Envelope + LFO Modulation
    float lpCutoffMod = lpBaseCutoff + (lpEnvAmount * 8000.0f * envVal);

    // DEST 1: Filter
    if (lfoDest == 1 && lfoDepthGain > 0.0f) {
      // Map lfoDepthGain (Hz) to something useful for filter
      lpCutoffMod += (lfoVal * (lfoDepthGain * 20.0f));
    }

    float hpCutoffMod = hpBaseCutoff + (hpEnvAmount * 4000.0f * envVal);

    lowPassFilter.setCutoffFrequency(
        std::max(20.0f, std::min(20000.0f, lpCutoffMod)));
    highPassFilter.setCutoffFrequency(
        std::max(20.0f, std::min(20000.0f, hpCutoffMod)));

    // 3. Filter Chain
    sample = lowPassFilter.processSample(0, sample);
    if (!std::isfinite(sample))
      sample = 0.0f; // Safety 2: After LP

    sample = highPassFilter.processSample(0, sample);
    if (!std::isfinite(sample))
      sample = 0.0f; // Safety 3: After HP

    // 4. Per-Track Effects (New!)
    float distortionAmt = getParamValue(Params::getParamID(
                              currentTrackIndex, Params::Distortion)) /
                          100.0f;
    if (distortionAmt > 0.01f) {
      float drive = 1.0f + (distortionAmt * 10.0f);
      sample = std::tanh(sample * drive);
    }

    // 5. Mix to Output
    outputBuffer.addSample(0, startSample + i, sample * lGain);
    outputBuffer.addSample(1, startSample + i, sample * rGain);
  }

  if (!ampEnv.isActive())
    clearCurrentNote();
}

float DrumVoice::getParamValue(const juce::String &paramID) {
  // Getting raw value is faster than getParameter(id)->getValue()
  auto *param = state.getRawParameterValue(paramID);
  if (param)
    return param->load();
  return 0.0f;
}

void DrumVoice::updateParams(int trackIdx) {
  // Prepare filter params if they change
  // Ideally this is per-block, but per-note is okay for trigger settings
}

float DrumVoice::getPolyBLEP(float t, float dt) {
  if (t < dt) {
    t /= dt;
    return t + t - t * t - 1.0f;
  } else if (t > 1.0f - dt) {
    t = (t - 1.0f) / dt;
    return t * t + t + t + 1.0f;
  }
  return 0.0f;
}
