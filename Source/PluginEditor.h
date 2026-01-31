#pragma once
#include "DrumParams.h"
#include "KretzLookAndFeel.h"
#include "PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>

// Base class for a group of controls
class ControlGroup : public juce::Component {
public:
  ControlGroup(const juce::String &title);
  void paint(juce::Graphics &g) override;
  void addControl(juce::Component *comp) { addAndMakeVisible(comp); }

protected:
  juce::Label groupLabel;
};

// Unified Slider for all Effects & Param sections (Matches Screenshot look)
struct EffectSlider : public juce::Component {
  juce::Slider slider;
  juce::Label nameLabel;
  juce::Label middleLabel; // Formatted value (e.g. "12:1", "-24 dB")
  juce::Label valueBox;    // Numeric input box look

  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
      attachment;

  EffectSlider(const juce::String &name, const juce::String &suffix = "") {
    nameLabel.setText(name, juce::dontSendNotification);
    nameLabel.setFont(juce::Font(13.0f, juce::Font::bold));
    nameLabel.setColour(juce::Label::textColourId, juce::Colours::white);

    middleLabel.setFont(juce::Font(13.0f));
    middleLabel.setColour(juce::Label::textColourId,
                          juce::Colours::white.withAlpha(0.8f));
    middleLabel.setJustificationType(juce::Justification::centred);

    valueBox.setFont(juce::Font(13.0f));
    valueBox.setJustificationType(juce::Justification::centred);
    valueBox.setColour(juce::Label::backgroundColourId,
                       juce::Colour(0xff222222));
    valueBox.setColour(juce::Label::textColourId, juce::Colours::white);
    valueBox.setColour(juce::Label::outlineColourId,
                       juce::Colours::grey.withAlpha(0.2f));

    addAndMakeVisible(slider);
    addAndMakeVisible(nameLabel);
    addAndMakeVisible(middleLabel);
    addAndMakeVisible(valueBox);

    slider.setSliderStyle(juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);

    slider.onValueChange = [this, suffix] {
      float val = slider.getValue();
      valueBox.setText(juce::String(val, 1), juce::dontSendNotification);

      // Formatted middle label logic
      if (suffix == ":1") {
        middleLabel.setText(juce::String(val, 1) + ":1",
                            juce::dontSendNotification);
      } else if (suffix == "dB") {
        middleLabel.setText(juce::String(val, 1) + " dB",
                            juce::dontSendNotification);
      } else if (suffix == "Hz") {
        middleLabel.setText(juce::String((int)val) + " Hz",
                            juce::dontSendNotification);
      } else if (suffix == "ms") {
        middleLabel.setText(juce::String(val, 1) + " ms",
                            juce::dontSendNotification);
      } else if (suffix == "%") {
        middleLabel.setText(juce::String((int)val) + "%",
                            juce::dontSendNotification);
      } else if (suffix == " CC") {
        middleLabel.setText((val > 0 ? "R " : (val < 0 ? "L " : "")) +
                                juce::String(std::abs((int)val)),
                            juce::dontSendNotification);
      } else {
        middleLabel.setText(juce::String(val, 1) + suffix,
                            juce::dontSendNotification);
      }
    };
  }

  void resized() override {
    auto bounds = getLocalBounds();
    auto header = bounds.removeFromTop(20);

    nameLabel.setBounds(header.removeFromLeft(120));
    valueBox.setBounds(header.removeFromRight(50).reduced(2));
    middleLabel.setBounds(header); // Remaining middle

    slider.setBounds(bounds.reduced(0, 5));
  }
};

// Track Selection Component
class TrackSelector : public juce::Component, public juce::Button::Listener {
public:
  TrackSelector(KretzDrumVSTAudioProcessor &p);
  void resized() override;
  void buttonClicked(juce::Button *b) override;

  std::function<void(int)> onTrackSelected;

  void updateState(); // Updates solo/mute styles

private:
  KretzDrumVSTAudioProcessor &processor;

  juce::OwnedArray<juce::TextButton> trackButtons;
  juce::OwnedArray<juce::TextButton> muteButtons;
  juce::OwnedArray<juce::TextButton> soloButtons;

  int currentSelection = 0;
};

// Controls for the selected track
class TrackControls : public juce::Component {
public:
  TrackControls(KretzDrumVSTAudioProcessor &p);
  void resized() override;

  void setTrackIndex(int index);

private:
  KretzDrumVSTAudioProcessor &processor;
  int trackIndex = 0;

  juce::OwnedArray<ControlGroup> groups;
  juce::OwnedArray<EffectSlider> sliders;
  juce::OwnedArray<juce::Label> headers;

  juce::ComboBox waveformCombo;
  juce::ComboBox lfoShapeCombo;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>
      waveAttachment;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>
      lfoShapeAttachment;
  juce::ComboBox lfoDestCombo;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>
      lfoDestAttachment;

  void addSlider(ControlGroup *group, const juce::String &paramId,
                 const juce::String &name, const juce::String &suffix = "");
};

// Sequencer Grid
class SequencerGrid : public juce::Component, public juce::Timer {

public:
  SequencerGrid(KretzDrumVSTAudioProcessor &p);
  void paint(juce::Graphics &g) override;
  void resized() override;
  void mouseDown(const juce::MouseEvent &e) override;
  void timerCallback() override;

private:
  KretzDrumVSTAudioProcessor &processor;

  // 8 Tracks x 32 Steps
  // We will draw it manually for performance instead of 256 components
  juce::Rectangle<int> getStepBounds(int track, int step);

  int playingStep = -1;
};

// Master Section Controls
class MasterControls : public juce::Component {
public:
  MasterControls(KretzDrumVSTAudioProcessor &p);
  void resized() override;

private:
  KretzDrumVSTAudioProcessor &processor;

  juce::OwnedArray<EffectSlider> sliders;
  juce::OwnedArray<ControlGroup> groups;
  juce::OwnedArray<juce::Label> headers;

  juce::ComboBox delayTimeCombo;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>
      delayTimeAttachment;

  juce::ToggleButton seqActiveBtn;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>
      seqActiveAttachment;

  void add(ControlGroup *group, const juce::String &paramId,
           const juce::String &name, const juce::String &suffix = "");
  void addLabel(ControlGroup *group, const juce::String &text,
                bool isSubHeader = false);
};

// Main Editor

class KretzDrumVSTAudioProcessorEditor : public juce::AudioProcessorEditor {
public:
  KretzDrumVSTAudioProcessorEditor(KretzDrumVSTAudioProcessor &);
  ~KretzDrumVSTAudioProcessorEditor() override;

  void paint(juce::Graphics &) override;
  void resized() override;

private:
  KretzDrumVSTAudioProcessor &audioProcessor;
  KretzLookAndFeel lookAndFeel;

  TrackSelector trackSelector;
  TrackControls trackControls;
  MasterControls masterControls;
  SequencerGrid sequencerGrid;

  // New Global Controls
  juce::ToggleButton seqActiveBtn;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>
      seqActiveAttachment;

  // Patch Save/Load
  juce::TextButton saveBtn{"SAVE"};
  juce::TextButton loadBtn{"LOAD"};
  std::unique_ptr<juce::FileChooser> chooser;

  // Master Section could be separate, but fits in editor

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KretzDrumVSTAudioProcessorEditor)
};
