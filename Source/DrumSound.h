#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>

class DrumSound : public juce::SynthesiserSound {
public:
  DrumSound(int trackIndex, int midiNote)
      : trackIndex(trackIndex), midiNote(midiNote) {}

  bool appliesToNote(int midiNoteNumber) override {
    return midiNoteNumber == midiNote;
  }
  bool appliesToChannel(int midiChannel) override { return true; }

  int getTrackIndex() const { return trackIndex; }

private:
  int trackIndex;
  int midiNote;
};
