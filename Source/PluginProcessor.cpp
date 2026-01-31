#include "PluginProcessor.h"
#include "DrumSound.h"
#include "PluginEditor.h"

//==============================================================================
KretzDrumVSTAudioProcessor::KretzDrumVSTAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(BusesProperties().withOutput(
          "Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout()),
      sequencer(apvts, synths) // Sequencer now takes the array of 8 synths

#endif
{
  // Add Voices to 8 separate synths
  for (int track = 0; track < 8; track++) {
    for (int v = 0; v < 2; v++) {
      synths[track].addVoice(new DrumVoice(apvts, track));
    }
    // Add Sound to each synth
    synths[track].addSound(new DrumSound(track, 36 + track));
  }
}

KretzDrumVSTAudioProcessor::~KretzDrumVSTAudioProcessor() {}

juce::AudioProcessorValueTreeState::ParameterLayout
KretzDrumVSTAudioProcessor::createParameterLayout() {
  juce::AudioProcessorValueTreeState::ParameterLayout layout;

  // Helper to add float param
  auto addFloat = [&](const juce::String &id, const juce::String &name,
                      float min, float max, float def) {
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID(id, 1), name, min, max, def));
  };

  // Master Params
  addFloat(Params::MasterVolume, "Master Volume", 0.0f, 100.0f, 100.0f);
  addFloat(Params::CompThreshold, "Comp Threshold", -60.0f, 0.0f, 0.0f);
  addFloat(Params::CompRatio, "Comp Ratio", 1.0f, 20.0f,
           1.0f); // Default 1:1 (off)
  addFloat(Params::SequencerActive, "Sequencer Active", 0.0f, 1.0f, 1.0f);

  // Master Reverb
  addFloat(Params::RevPreDelay, "Rev Pre-Delay", 0.0f, 200.0f, 10.0f);
  addFloat(Params::RevTone, "Rev Tone", 20.0f, 15000.0f, 4000.0f);

  // Master Delay
  addFloat(Params::DelayFeedback, "Delay Fbk", 0.0f, 99.0f, 50.0f);

  // Delay Time Dropdown (0:1/16, 1:1/8, 2:1/4, 3:1/2)
  layout.add(std::make_unique<juce::AudioParameterChoice>(
      juce::ParameterID(Params::DelayTime, 1), "Delay Time",
      juce::StringArray{"1/16", "1/8", "1/4", "1/2"}, 1));

  // Master Flanger

  // Master Flanger (EXTREME)
  addFloat(Params::FlangerRate, "Flanger Rate", 0.01f, 50.0f, 0.5f);
  addFloat(Params::FlangerDepth, "Flanger Depth", 0.0f, 100.0f, 10.0f);
  addFloat(Params::FlangerDelay, "Flanger Delay", 0.1f, 50.0f, 5.0f);
  addFloat(Params::FlangerFeedback, "Flanger Fbk", -99.0f, 99.0f, 50.0f);

  // Track Params (Loop 0-7)
  for (int i = 0; i < 8; ++i) {
    using namespace Params;
    // Waveform: 0:Sine, 1:Square, 2:Saw, 3:Noise, 4:Random
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID(getParamID(i, Waveform), 1),
        "T" + juce::String(i + 1) + " Waveform", 0.0f, 4.0f, 0.0f));

    addFloat(getParamID(i, Punch), "T" + juce::String(i + 1) + " Punch", 0.0f,
             100.0f, 0.0f);

    // Use logarithmic-like mapping for Pitch (Skew factor 0.3-0.5 is good for
    // Hz)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID(getParamID(i, Pitch), 1),
        "T" + juce::String(i + 1) + " Pitch",
        juce::NormalisableRange<float>(20.0f, 2000.0f, 0.1f, 0.4f), 60.0f));

    addFloat(getParamID(i, Octave), "T" + juce::String(i + 1) + " Octave", 0.0f,
             10.0f, 5.0f);

    addFloat(getParamID(i, AmpAttack),
             "T" + juce::String(i + 1) + " Amp Attack", 0.0f, 1000.0f, 1.0f);
    addFloat(getParamID(i, AmpDecay), "T" + juce::String(i + 1) + " Amp Decay",
             0.0f, 1000.0f, 150.0f);
    addFloat(getParamID(i, AmpSustain),
             "T" + juce::String(i + 1) + " Amp Sustain", 0.0f, 100.0f, 0.0f);
    addFloat(getParamID(i, AmpRelease),
             "T" + juce::String(i + 1) + " Amp Release", 0.0f, 2000.0f, 100.0f);

    addFloat(getParamID(i, Cutoff), "T" + juce::String(i + 1) + " LP Cutoff",
             20.0f, 10000.0f, 5000.0f);
    addFloat(getParamID(i, Resonance), "T" + juce::String(i + 1) + " LP Res",
             0.0f, 20.0f, 5.0f);
    addFloat(getParamID(i, FilterEnv), "T" + juce::String(i + 1) + " LP Env",
             0.0f, 100.0f, 50.0f);

    // Highpass Filter
    addFloat(getParamID(i, HPCutoff), "T" + juce::String(i + 1) + " HP Cutoff",
             20.0f, 10000.0f, 20.0f);
    addFloat(getParamID(i, HPResonance), "T" + juce::String(i + 1) + " HP Res",
             0.0f, 20.0f, 0.0f);
    addFloat(getParamID(i, HPFilterEnv), "T" + juce::String(i + 1) + " HP Env",
             0.0f, 100.0f, 0.0f);

    addFloat(getParamID(i, Distortion),
             "T" + juce::String(i + 1) + " Distortion", 0.0f, 100.0f, 0.0f);
    addFloat(getParamID(i, TrackVolume), "T" + juce::String(i + 1) + " Volume",
             0.0f, 100.0f, 100.0f);
    addFloat(getParamID(i, Pan), "T" + juce::String(i + 1) + " Pan", -100.0f,
             100.0f, 0.0f);

    addFloat(getParamID(i, ReverbSend), "T" + juce::String(i + 1) + " Rev Send",
             0.0f, 100.0f, 0.0f);
    addFloat(getParamID(i, DelaySend),
             "T" + juce::String(i + 1) + " Delay Send", 0.0f, 100.0f, 0.0f);
    addFloat(getParamID(i, FlangerSend),
             "T" + juce::String(i + 1) + " Flanger Send", 0.0f, 100.0f, 0.0f);

    // Oscillator LFO (Vibrato)
    addFloat(getParamID(i, OscLfoShape),
             "T" + juce::String(i + 1) + " LFO Shape", 0.0f, 3.0f, 0.0f);
    addFloat(getParamID(i, OscLfoRate), "T" + juce::String(i + 1) + " LFO Rate",
             0.1f, 30.0f, 5.0f);
    addFloat(getParamID(i, OscLfoAmount),
             "T" + juce::String(i + 1) + " LFO Amt", 0.0f, 100.0f, 0.0f);

    // Pitch Sweep (Sync with Web App Defaults)
    addFloat(getParamID(i, PitchEnvAmount),
             "T" + juce::String(i + 1) + " Sweep Amt", -100.0f, 100.0f, 100.0f);
    addFloat(getParamID(i, PitchSpeed),
             "T" + juce::String(i + 1) + " Sweep Speed", -100.0f, 100.0f,
             100.0f);
    addFloat(getParamID(i, PitchAttack),
             "T" + juce::String(i + 1) + " Sweep Att", 0.0f, 1000.0f, 1.0f);
    addFloat(getParamID(i, PitchDecay),
             "T" + juce::String(i + 1) + " Sweep Dec", 0.0f, 1000.0f, 56.0f);
    addFloat(getParamID(i, PitchSustain),
             "T" + juce::String(i + 1) + " Sweep Sus", 0.0f, 100.0f, 0.0f);
    addFloat(getParamID(i, PitchRelease),
             "T" + juce::String(i + 1) + " Sweep Rel", 0.0f, 2000.0f, 50.0f);
  }

  return layout;
}

//==============================================================================
const juce::String KretzDrumVSTAudioProcessor::getName() const {
  return JucePlugin_Name;
}

bool KretzDrumVSTAudioProcessor::acceptsMidi() const {
#if JucePlugin_WantsMidiInput
  return true;
#else
  return false;
#endif
}

bool KretzDrumVSTAudioProcessor::producesMidi() const {
#if JucePlugin_ProducesMidiOutput
  return true;
#else
  return false;
#endif
}

bool KretzDrumVSTAudioProcessor::isMidiEffect() const {
#if JucePlugin_IsMidiEffect
  return true;
#else
  return false;
#endif
}

double KretzDrumVSTAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int KretzDrumVSTAudioProcessor::getNumPrograms() { return 1; }

int KretzDrumVSTAudioProcessor::getCurrentProgram() { return 0; }

void KretzDrumVSTAudioProcessor::setCurrentProgram(int index) {}

const juce::String KretzDrumVSTAudioProcessor::getProgramName(int index) {
  return {};
}

void KretzDrumVSTAudioProcessor::changeProgramName(
    int index, const juce::String &newName) {}

//==============================================================================
void KretzDrumVSTAudioProcessor::prepareToPlay(double sampleRate,
                                               int samplesPerBlock) {
  juce::dsp::ProcessSpec spec;
  spec.sampleRate = sampleRate;
  spec.maximumBlockSize = samplesPerBlock;
  spec.numChannels = 2;

  for (int i = 0; i < 8; ++i) {
    synths[i].setCurrentPlaybackSampleRate(sampleRate);
    trackEffects[i].prepare(spec);
    trackBuffers[i].setSize(2, samplesPerBlock);
  }

  delayBuffer.setSize(2, samplesPerBlock);
  reverbBuffer.setSize(2, samplesPerBlock);
  flangerBuffer.setSize(2, samplesPerBlock);
}

void KretzDrumVSTAudioProcessor::releaseResources() {}

#ifndef JucePlugin_PreferredChannelConfigurations
bool KretzDrumVSTAudioProcessor::isBusesLayoutSupported(
    const BusesLayout &layouts) const {
#if JucePlugin_IsMidiEffect
  juce::ignoreUnused(layouts);
  return true;
#else
  if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono() &&
      layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
    return false;

#if !JucePlugin_IsSynth
  if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
    return false;
#endif

  return true;
#endif
}
#endif

void KretzDrumVSTAudioProcessor::processBlock(juce::AudioBuffer<float> &buffer,
                                              juce::MidiBuffer &midiMessages) {
  juce::ScopedNoDenormals noDenormals;
  buffer.clear();

  // 1. Process Sequencer
  // We need to pass midi messages to the correct synths.
  // However, Sequencer currently calls synth.noteOn.
  // 1. Process Sequencer (if active)
  bool seqActive =
      apvts.getRawParameterValue(Params::SequencerActive)->load() > 0.5f;
  if (seqActive) {
    sequencer.process(buffer.getNumSamples(), getPlayHead());
  }

  // 2. Render and Process each track
  for (int i = 0; i < 8; ++i) {
    trackBuffers[i].clear();
    synths[i].renderNextBlock(trackBuffers[i], midiMessages, 0,
                              buffer.getNumSamples());

    // Process Track Effects
    processTrackEffects(i, trackBuffers[i]);

    // Sum to Master
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
      buffer.addFrom(ch, 0, trackBuffers[i].getReadPointer(ch),
                     buffer.getNumSamples());
    }
  }

  // 3. Master Volume
  float masterVol =
      apvts.getRawParameterValue(Params::MasterVolume)->load() / 100.0f;
  buffer.applyGain(masterVol);
}

void KretzDrumVSTAudioProcessor::processTrackEffects(
    int trackIdx, juce::AudioBuffer<float> &buffer) {
  const int numSamples = buffer.getNumSamples();
  const double sampleRate = getSampleRate();
  auto &effects = trackEffects[trackIdx];

  juce::dsp::AudioBlock<float> block(buffer);
  juce::dsp::ProcessContextReplacing<float> context(block);

  // 1. Per-Track Compressor
  float threshold = apvts.getRawParameterValue(Params::CompThreshold)->load();
  float ratio = apvts.getRawParameterValue(Params::CompRatio)->load();
  effects.compressor.setThreshold(threshold);
  effects.compressor.setRatio(ratio);
  effects.compressor.process(context);

  // 2. Per-Track Flanger (Chorus-based)
  float flgWet = apvts
                     .getRawParameterValue(
                         Params::getParamID(trackIdx, Params::FlangerSend))
                     ->load() /
                 100.0f;
  if (flgWet > 0.01f) {
    flangerBuffer.makeCopyOf(buffer);
    effects.flanger.setRate(
        apvts.getRawParameterValue(Params::FlangerRate)->load());
    effects.flanger.setDepth(
        apvts.getRawParameterValue(Params::FlangerDepth)->load() / 10.0f);
    effects.flanger.setCentreDelay(
        apvts.getRawParameterValue(Params::FlangerDelay)->load());
    effects.flanger.setFeedback(
        apvts.getRawParameterValue(Params::FlangerFeedback)->load() / 100.0f);

    juce::dsp::AudioBlock<float> flgBlock(flangerBuffer);
    juce::dsp::ProcessContextReplacing<float> flgContext(flgBlock);
    effects.flanger.process(flgContext);

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
      buffer.addFromWithRamp(ch, 0, flangerBuffer.getReadPointer(ch),
                             numSamples, flgWet, flgWet);
  }

  // 3. Per-Track Delay (Synced)
  float dlyWet =
      apvts
          .getRawParameterValue(Params::getParamID(trackIdx, Params::DelaySend))
          ->load() /
      100.0f;
  if (dlyWet > 0.01f) {
    delayBuffer.clear();
    float bpm = 120.0f;
    if (auto pos = getPlayHead()->getPosition()) {
      if (pos->getBpm().hasValue())
        bpm = (float)*pos->getBpm();
    }

    int dlyIdx = (int)apvts.getRawParameterValue(Params::DelayTime)->load();
    float div = 1.0f; // 1/16
    if (dlyIdx == 1)
      div = 2.0f; // 1/8
    else if (dlyIdx == 2)
      div = 4.0f; // 1/4
    else if (dlyIdx == 3)
      div = 8.0f; // 1/2

    float delayTimeS = (60.0f / bpm) / (4.0f / div);
    float fb =
        apvts.getRawParameterValue(Params::DelayFeedback)->load() / 100.0f;

    for (int i = 0; i < numSamples; ++i) {
      for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
        float input = buffer.getSample(ch, i);
        float delayed =
            effects.delayLine.popSample(ch, delayTimeS * (float)sampleRate);
        effects.delayLine.pushSample(ch, input + delayed * fb);
        delayBuffer.setSample(ch, i, delayed);
      }
    }

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
      buffer.addFromWithRamp(ch, 0, delayBuffer.getReadPointer(ch), numSamples,
                             dlyWet, dlyWet);
  }

  // 4. Per-Track Reverb (with Pre-delay and Tone)
  float revWet = apvts
                     .getRawParameterValue(
                         Params::getParamID(trackIdx, Params::ReverbSend))
                     ->load() /
                 100.0f;
  if (revWet > 0.01f) {
    reverbBuffer.makeCopyOf(buffer);
    float preDelayMs = apvts.getRawParameterValue(Params::RevPreDelay)->load();
    float preDelayS = preDelayMs / 1000.0f;

    for (int i = 0; i < numSamples; ++i) {
      for (int ch = 0; ch < reverbBuffer.getNumChannels(); ++ch) {
        float input = reverbBuffer.getSample(ch, i);
        effects.preDelayLine.pushSample(ch, input);
        reverbBuffer.setSample(
            ch, i,
            effects.preDelayLine.popSample(ch, preDelayS * (float)sampleRate));
      }
    }

    juce::dsp::Reverb::Parameters rp;
    rp.roomSize = 0.8f;
    rp.damping =
        1.0f - (apvts.getRawParameterValue(Params::RevTone)->load() / 15000.0f);
    rp.wetLevel = 1.0f;
    rp.dryLevel = 0.0f;
    effects.reverb.setParameters(rp);

    juce::dsp::AudioBlock<float> revBlock(reverbBuffer);
    juce::dsp::ProcessContextReplacing<float> revContext(revBlock);
    effects.reverb.process(revContext);

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
      buffer.addFromWithRamp(ch, 0, reverbBuffer.getReadPointer(ch), numSamples,
                             revWet, revWet);
  }
}

//==============================================================================
bool KretzDrumVSTAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor *KretzDrumVSTAudioProcessor::createEditor() {
  return new KretzDrumVSTAudioProcessorEditor(*this);
}

//==============================================================================
void KretzDrumVSTAudioProcessor::getStateInformation(
    juce::MemoryBlock &destData) {
  auto state = apvts.copyState();
  std::unique_ptr<juce::XmlElement> xml(state.createXml());

  // Add sequencer data
  auto *seqXml = xml->createNewChildElement("Sequencer");
  for (int t = 0; t < 8; ++t) {
    auto *trackXml = seqXml->createNewChildElement("Track");
    trackXml->setAttribute("id", t);
    juce::String stepsStr;
    for (int s = 0; s < 32; ++s) {
      stepsStr += (sequencer.tracks[t].steps[s].active ? "1" : "0");
    }
    trackXml->setAttribute("steps", stepsStr);
  }

  copyXmlToBinary(*xml, destData);
}

void KretzDrumVSTAudioProcessor::setStateInformation(const void *data,
                                                     int sizeInBytes) {
  std::unique_ptr<juce::XmlElement> xmlState(
      getXmlFromBinary(data, sizeInBytes));
  if (xmlState.get() != nullptr) {
    if (xmlState->hasTagName(apvts.state.getType())) {
      apvts.replaceState(juce::ValueTree::fromXml(*xmlState));

      // Load sequencer data
      if (auto *seqXml = xmlState->getChildByName("Sequencer")) {
        for (auto *trackXml : seqXml->getChildIterator()) {
          int t = trackXml->getIntAttribute("id");
          juce::String stepsStr = trackXml->getStringAttribute("steps");
          if (t >= 0 && t < 8) {
            for (int s = 0; s < 32 && s < stepsStr.length(); ++s) {
              sequencer.tracks[t].steps[s].active = (stepsStr[s] == '1');
            }
          }
        }
      }
    }
  }
}

void KretzDrumVSTAudioProcessor::savePatch(const juce::File &file) {
  juce::MemoryBlock mb;
  getStateInformation(mb);
  file.replaceWithData(mb.getData(), mb.getSize());
}

void KretzDrumVSTAudioProcessor::loadPatch(const juce::File &file) {
  juce::MemoryBlock mb;
  if (file.loadFileAsData(mb)) {
    setStateInformation(mb.getData(), (int)mb.getSize());
  }
}

//==============================================================================
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() {
  return new KretzDrumVSTAudioProcessor();
}
