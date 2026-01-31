#pragma once
#include "DrumParams.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

struct SequencerStep {
  bool active = false;
  float velocity = 100.0f; // 0-127
  int pitchOffset = 0;     // -48 to +48 semitones
};

struct TrackSequence {
  std::vector<SequencerStep> steps;
  bool isMuted = false;
  bool isSoloed = false;

  TrackSequence() : steps(32) {}
};

class Sequencer {
public:
  Sequencer(juce::AudioProcessorValueTreeState &apvts,
            juce::Synthesiser *synths);

  void process(int numSamples, const juce::AudioPlayHead *playHead);

  // UI Helpers
  void toggleStep(int trackIdx, int stepIdx);
  void setStepVelocity(int trackIdx, int startIdx, float vel);
  bool getStepActive(int trackIdx, int stepIdx);
  int getCurrentStep() const { return currentStepIndex; }
  void triggerTrack(int trackIdx);

  // Internal State
  TrackSequence tracks[8];
  int sequenceLength = 32;
  int currentStepIndex = -1;

private:
  juce::AudioProcessorValueTreeState &apvts;
  juce::Synthesiser *synths;

  // Sync Logic
  double currentSampleRate = 48000.0;
  double samplesPerStep = 0.0;
  double accumulator = 0.0;
  double lastPpq = 0.0;
  bool isPlaying = false;

  struct PendingNoteOff {
    int noteNumber;
    int samplesRemaining;
  };
  std::vector<PendingNoteOff> pendingNoteOffs;

  void triggerStep(int stepIdx);
};
