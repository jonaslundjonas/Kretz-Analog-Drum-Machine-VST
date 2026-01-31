#include "Sequencer.h"

Sequencer::Sequencer(juce::AudioProcessorValueTreeState &state,
                     juce::Synthesiser *s)
    : apvts(state), synths(s) {
  // Default Pattern (Kick on 1, 5, 9, 13 etc)
  for (int i = 0; i < 32; i += 4)
    tracks[0].steps[i].active = true;
}

void Sequencer::process(int numSamples, const juce::AudioPlayHead *playHead) {
  // 1. Process Pending Note Offs (Gate Logic)
  auto it = pendingNoteOffs.begin();
  while (it != pendingNoteOffs.end()) {
    it->samplesRemaining -= numSamples;
    if (it->samplesRemaining <= 0) {
      int trackIdx = it->noteNumber - 36;
      if (trackIdx >= 0 && trackIdx < 8)
        synths[trackIdx].noteOff(1, it->noteNumber, 0.0f, true);
      it = pendingNoteOffs.erase(it);
    } else {
      ++it;
    }
  }

  bool hostIsPlaying = false;
  bool hasHost = false;

  if (playHead) {
    auto position = playHead->getPosition();
    if (position) {
      hasHost = true;
      hostIsPlaying = position->getIsPlaying();

      if (position->getBpm().hasValue()) {
        double bpm = *position->getBpm();
        samplesPerStep = (synths[0].getSampleRate() * 60.0) / (bpm * 4.0);
      }

      if (hostIsPlaying) {
        if (position->getPpqPosition().hasValue()) {
          double ppq = *position->getPpqPosition();
          double currentStepFloat = ppq * 4.0;
          int step = (int)std::floor(currentStepFloat) % sequenceLength;

          if (step != currentStepIndex) {
            currentStepIndex = step;
            triggerStep(currentStepIndex);
          }
          lastPpq = ppq;
          return;
        }
      }
    }
  }

  // If we have a host but it's not playing, stop the sequencer.
  if (hasHost && !hostIsPlaying) {
    accumulator = 0;
    return;
  }

  // Fallback: Internal Clock (only if no host or host not providing play state)
  if (samplesPerStep <= 0)
    samplesPerStep = (synths[0].getSampleRate() * 60.0) / (120.0 * 4.0);

  accumulator += numSamples;
  while (accumulator >= samplesPerStep) {
    accumulator -= samplesPerStep;
    currentStepIndex = (currentStepIndex + 1) % sequenceLength;
    triggerStep(currentStepIndex);
  }
}

void Sequencer::triggerStep(int stepIdx) {
  // Check Solos
  bool anySolo = false;
  for (int t = 0; t < 8; ++t) {
    if (tracks[t].isSoloed)
      anySolo = true;
  }

  for (int t = 0; t < 8; ++t) {
    if (tracks[t].steps[stepIdx].active) {
      bool shouldPlay = true;
      if (anySolo) {
        if (!tracks[t].isSoloed)
          shouldPlay = false;
      } else {
        if (tracks[t].isMuted)
          shouldPlay = false;
      }

      if (shouldPlay) {
        int note = 36 + t;
        float vel = tracks[t].steps[stepIdx].velocity / 127.0f;
        synths[t].noteOn(1, note, vel);

        // Schedule Note Off (50ms gate for ADSR)
        int gateSamples = (int)(0.050 * synths[t].getSampleRate());
        pendingNoteOffs.push_back({note, gateSamples});
      }
    }
  }
}

void Sequencer::toggleStep(int trackIdx, int stepIdx) {
  if (trackIdx >= 0 && trackIdx < 8 && stepIdx >= 0 && stepIdx < 32)
    tracks[trackIdx].steps[stepIdx].active =
        !tracks[trackIdx].steps[stepIdx].active;
}

bool Sequencer::getStepActive(int trackIdx, int stepIdx) {
  if (trackIdx >= 0 && trackIdx < 8 && stepIdx >= 0 && stepIdx < 32)
    return tracks[trackIdx].steps[stepIdx].active;
  return false;
}

void Sequencer::triggerTrack(int trackIdx) {
  if (trackIdx >= 0 && trackIdx < 8) {
    int note = 36 + trackIdx;
    synths[trackIdx].noteOn(1, note, 1.0f);

    // Schedule Note Off (50ms gate)
    int gateSamples = (int)(0.050 * synths[trackIdx].getSampleRate());
    pendingNoteOffs.push_back({note, gateSamples});
  }
}
