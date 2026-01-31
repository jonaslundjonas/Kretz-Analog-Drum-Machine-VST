#pragma once

#include "DrumParams.h"
#include "DrumVoice.h"
#include "Sequencer.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

class KretzDrumVSTAudioProcessor : public juce::AudioProcessor {
public:
  //==============================================================================
  KretzDrumVSTAudioProcessor();
  ~KretzDrumVSTAudioProcessor() override;

  //==============================================================================
  void prepareToPlay(double sampleRate, int samplesPerBlock) override;
  void releaseResources() override;

#ifndef JucePlugin_PreferredChannelConfigurations
  bool isBusesLayoutSupported(const BusesLayout &layouts) const override;
#endif

  void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

  //==============================================================================
  juce::AudioProcessorEditor *createEditor() override;
  bool hasEditor() const override;

  //==============================================================================
  const juce::String getName() const override;

  bool acceptsMidi() const override;
  bool producesMidi() const override;
  bool isMidiEffect() const override;
  double getTailLengthSeconds() const override;

  //==============================================================================
  int getNumPrograms() override;
  int getCurrentProgram() override;
  void setCurrentProgram(int index) override;
  const juce::String getProgramName(int index) override;
  void changeProgramName(int index, const juce::String &newName) override;

  //==============================================================================
  void getStateInformation(juce::MemoryBlock &destData) override;
  void setStateInformation(const void *data, int sizeInBytes) override;

  void savePatch(const juce::File &file);
  void loadPatch(const juce::File &file);


  // Accessor
  juce::AudioProcessorValueTreeState &getAPVTS() { return apvts; }
  Sequencer &getSequencer() { return sequencer; }

private:
  // APVTS
  juce::AudioProcessorValueTreeState apvts;
  juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

  // Audio Engine
  juce::Synthesiser synths[8];
  Sequencer sequencer;

  // Per-Track Effects Structure
  struct TrackEffects {
    juce::dsp::Reverb reverb;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear>
        delayLine{96000};
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear>
        preDelayLine{48000};
    juce::dsp::Chorus<float> flanger;
    juce::dsp::Compressor<float> compressor;

    void prepare(const juce::dsp::ProcessSpec &spec) {
      reverb.prepare(spec);
      delayLine.prepare(spec);
      preDelayLine.prepare(spec);
      flanger.prepare(spec);
      compressor.prepare(spec);

      delayLine.setMaximumDelayInSamples(spec.sampleRate * 2.0);
      preDelayLine.setMaximumDelayInSamples(spec.sampleRate * 0.5);
    }
  };

  TrackEffects trackEffects[8];

  // Buffers for parallel processing
  juce::AudioBuffer<float> trackBuffers[8];
  juce::AudioBuffer<float> delayBuffer;
  juce::AudioBuffer<float> reverbBuffer;
  juce::AudioBuffer<float> flangerBuffer;

  void processTrackEffects(int trackIdx, juce::AudioBuffer<float> &buffer);

  //==============================================================================
  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KretzDrumVSTAudioProcessor)
};
