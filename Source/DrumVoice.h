#pragma once
#include "DrumParams.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>
#include <juce_dsp/juce_dsp.h>

#include <algorithm>
#include <cmath>

class DrumVoice : public juce::SynthesiserVoice {
public:
  DrumVoice(juce::AudioProcessorValueTreeState &apvts, int assignedTrackIndex);

  bool canPlaySound(juce::SynthesiserSound *sound) override;
  void startNote(int midiNoteNumber, float velocity,
                 juce::SynthesiserSound *sound,
                 int currentPitchWheelPosition) override;
  void stopNote(float velocity, bool allowTailOff) override;
  void pitchWheelMoved(int newPitchWheelValue) override;
  void controllerMoved(int controllerNumber, int newControllerValue) override;
  void renderNextBlock(juce::AudioBuffer<float> &outputBuffer, int startSample,
                       int numSamples) override;
  void setCurrentPlaybackSampleRate(double newRate) override;

private:
  juce::AudioProcessorValueTreeState &state;
  int currentTrackIndex = -1;

  // DSP Objects
  juce::dsp::Oscillator<float> oscillator;
  juce::Random random;

  // Envelopes
  juce::ADSR ampEnv;
  juce::ADSR pitchEnv;
  juce::ADSR punchEnv;

  // Filters
  juce::dsp::StateVariableTPTFilter<float> lowPassFilter;
  juce::dsp::StateVariableTPTFilter<float> highPassFilter;

  // LFO
  juce::dsp::Oscillator<float> lfo;
  float lfoDepthGain = 0.0f;

  // Audio Buffers/State
  double sampleRate = 48000.0;
  float currentLevel = 0.0f;
  float tailOff = 0.0f;
  float baseFrequency = 440.0f;

  // Exponential Pitch Sweep state
  float pitchExpEnv = 0.0f;
  float pitchExpDecayCoeff = 0.999f;

  // Parameter Cache
  int assignedTrackIndex = 0;
  float panVal = 0.0f;
  float trackVol = 1.0f;

  // Internal Helper
  float getParamValue(const juce::String &paramID);
  void updateParams(int trackIdx);

  // Analog Drift State
  float driftPhase = 0.0f;
  float driftValue = 0.0f;

  // Waveform State (S&H Random)
  float lastOscPhase = 0.0f;
  float currentRandomValue = 0.0f;
  double oscPhase = 0.0;

  // PolyBLEP Helper
  float getPolyBLEP(float t, float dt);

  // Constants from JS
  const float octaveFreqs[9] = {16.35f,  32.70f,   65.41f,   130.81f, 261.63f,
                                523.25f, 1046.50f, 2093.00f, 4186.01f};
};
