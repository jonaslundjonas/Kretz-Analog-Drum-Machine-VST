#pragma once
#include <juce_core/juce_core.h>

namespace Params {
inline juce::String getParamID(int trackIdx, const juce::String &paramID) {
  return "T" + juce::String(trackIdx) + "_" + paramID;
}

// Master Params
const juce::String MasterVolume = "MasterVolume";
const juce::String CompThreshold = "CompThreshold";
const juce::String CompRatio = "CompRatio";
const juce::String SequencerActive = "SequencerActive";

// Master Reverb
const juce::String RevPreDelay = "RevPreDelay";
const juce::String RevTone = "RevTone";

// Master Delay
const juce::String DelayFeedback = "DelayFeedback";

const juce::String DelayTime = "DelayTime"; // Dropdown 1/16, 1/8, etc.

// Master Flanger
const juce::String FlangerRate = "FlangerRate";
const juce::String FlangerDepth = "FlangerDepth";
const juce::String FlangerDelay = "FlangerDelay";
const juce::String FlangerFeedback = "FlangerFeedback";

// Track Params
const juce::String Waveform =
    "Waveform"; // 0:Sine, 1:Square, 2:Saw, 3:Noise, 4:Random
const juce::String Punch = "Punch";
const juce::String Pitch = "Pitch";
const juce::String Octave = "Octave";

// Amp Env
const juce::String AmpAttack = "AmpAttack";
const juce::String AmpDecay = "AmpDecay";
const juce::String AmpSustain = "AmpSustain";
const juce::String AmpRelease = "AmpRelease";

// Filters
const juce::String Cutoff = "Cutoff";
const juce::String Resonance = "Resonance";
const juce::String FilterEnv = "FilterEnv";
const juce::String HPCutoff = "HPCutoff";
const juce::String HPResonance = "HPResonance";
const juce::String HPFilterEnv = "HPFilterEnv";

// Pitch Env
const juce::String PitchEnvAmount = "PitchEnvAmount";
const juce::String PitchSpeed = "PitchSpeed";
const juce::String PitchAttack = "PitchAttack";
const juce::String PitchDecay = "PitchDecay";
const juce::String PitchSustain = "PitchSustain";
const juce::String PitchRelease = "PitchRelease";

// LFO
const juce::String OscLfoShape = "OscLfoShape";
const juce::String OscLfoRate = "OscLfoRate";
const juce::String OscLfoAmount = "OscLfoAmount";
const juce::String OscLfoDest = "OscLfoDest"; // 0:Pitch, 1:Filter, 2:Amp

// Effects/Mix
const juce::String Distortion = "Distortion";
const juce::String TrackVolume = "TrackVolume";
const juce::String Pan = "Pan";
const juce::String ReverbSend = "ReverbSend";
const juce::String DelaySend = "DelaySend";
const juce::String FlangerSend = "FlangerSend";
} // namespace Params
