#include "PluginEditor.h"

//==============================================================================
// Control Group
ControlGroup::ControlGroup(const juce::String &title) {
  groupLabel.setText(title, juce::dontSendNotification);
  groupLabel.setFont(juce::Font(16.0f, juce::Font::bold));
  groupLabel.setColour(juce::Label::textColourId, juce::Colours::white);
  groupLabel.setJustificationType(juce::Justification::centredLeft);
  addAndMakeVisible(groupLabel);
}

void ControlGroup::paint(juce::Graphics &g) {
  // Web App Background for groups
  g.setColour(juce::Colour(0xff181818));
  g.fillRoundedRectangle(getLocalBounds().toFloat(), 8.0f);
}

//==============================================================================
// Track Selector
TrackSelector::TrackSelector(KretzDrumVSTAudioProcessor &p) : processor(p) {
  for (int i = 0; i < 8; ++i) {
    auto *btn =
        trackButtons.add(new juce::TextButton("T" + juce::String(i + 1)));
    btn->setClickingTogglesState(true);
    btn->setRadioGroupId(1001);
    btn->addListener(this);
    addAndMakeVisible(btn);

    auto *mute = muteButtons.add(new juce::TextButton("M"));
    mute->setClickingTogglesState(true);
    mute->setColour(juce::TextButton::buttonOnColourId,
                    juce::Colours::red.darker());
    mute->addListener(this);
    addAndMakeVisible(mute);

    auto *solo = soloButtons.add(new juce::TextButton("S"));
    solo->setClickingTogglesState(true);
    solo->setColour(juce::TextButton::buttonOnColourId,
                    juce::Colours::green.darker());
    solo->addListener(this);
    addAndMakeVisible(solo);

    solo->addListener(this);
    addAndMakeVisible(solo);

    if (i == 0)

      btn->setToggleState(true, juce::dontSendNotification);
  }
}

void TrackSelector::resized() {
  auto area = getLocalBounds();
  int btnW = 40;
  int h = 30;

  for (int i = 0; i < 8; ++i) {
    int x = i * (btnW * 2 + 10);
    trackButtons[i]->setBounds(x, 0, btnW, h);
    muteButtons[i]->setBounds(x + btnW, 0, btnW / 2, h);
    soloButtons[i]->setBounds(x + btnW + btnW / 2, 0, btnW / 2, h);
  }
}

void TrackSelector::buttonClicked(juce::Button *b) {
  // Check Track Selection
  for (int i = 0; i < 8; ++i) {
    if (b == trackButtons[i]) {
      currentSelection = i;
      if (onTrackSelected)
        onTrackSelected(i);
      processor.getSequencer().triggerTrack(i);
      break;
    }

    // Update Mute/Solo logic in Sequencer immediately
    // (Visual refresh only, logic is handled by button state)
    if (b == muteButtons[i]) {
      processor.getSequencer().tracks[i].isMuted =
          muteButtons[i]->getToggleState();
    }
    if (b == soloButtons[i]) {
      processor.getSequencer().tracks[i].isSoloed =
          soloButtons[i]->getToggleState();
    }
  }
}

void TrackSelector::updateState() {
  // Refresh UI from Processor if needed (e.g. automation)
}

//==============================================================================
// Track Controls
TrackControls::TrackControls(KretzDrumVSTAudioProcessor &p) : processor(p) {
  // Initial Build
  setTrackIndex(0);
}

void TrackControls::addSlider(ControlGroup *group, const juce::String &paramId,
                              const juce::String &name,
                              const juce::String &suffix) {
  auto *s = sliders.add(new EffectSlider(name, suffix));
  group->addControl(s);
  auto id = Params::getParamID(trackIndex, paramId);
  s->attachment.reset(new juce::AudioProcessorValueTreeState::SliderAttachment(
      processor.getAPVTS(), id, s->slider));
  s->slider.onValueChange();
}

void TrackControls::setTrackIndex(int index) {
  trackIndex = index;
  sliders.clear();
  groups.clear();
  headers.clear();
  waveAttachment.reset();
  lfoShapeAttachment.reset();
  lfoDestAttachment.reset();

  using namespace Params;

  // 1. Oscillator Column
  auto *oscGroup = groups.add(new ControlGroup("Oscillator"));
  addAndMakeVisible(oscGroup);

  // Waveform
  oscGroup->addControl(&waveformCombo);
  waveformCombo.clear();
  waveformCombo.addItem("Sine", 1);
  waveformCombo.addItem("Square", 2);
  waveformCombo.addItem("Sawtooth", 3);
  waveformCombo.addItem("Noise", 4);
  waveformCombo.addItem("Random", 5);
  waveAttachment.reset(
      new juce::AudioProcessorValueTreeState::ComboBoxAttachment(
          processor.getAPVTS(), getParamID(trackIndex, Waveform),
          waveformCombo));

  addSlider(oscGroup, Punch, "Punch Amt");
  addSlider(oscGroup, Octave, "Octave");
  addSlider(oscGroup, Pitch, "Pitch (Fine)");

  // LFO Section in Osc
  oscGroup->addControl(&lfoShapeCombo);
  lfoShapeCombo.clear();
  lfoShapeCombo.addItem("Sine", 1);
  lfoShapeCombo.addItem("Square", 2);
  lfoShapeCombo.addItem("Sawtooth", 3);
  lfoShapeCombo.addItem("Triangle", 4);
  lfoShapeAttachment.reset(
      new juce::AudioProcessorValueTreeState::ComboBoxAttachment(
          processor.getAPVTS(), getParamID(trackIndex, OscLfoShape),
          lfoShapeCombo));

  // LFO Dest
  oscGroup->addControl(&lfoDestCombo);
  lfoDestCombo.clear();
  lfoDestCombo.addItem("Pitch", 1);
  lfoDestCombo.addItem("Filter", 2);
  lfoDestCombo.addItem("Amp", 3);
  lfoDestAttachment.reset(
      new juce::AudioProcessorValueTreeState::ComboBoxAttachment(
          processor.getAPVTS(), getParamID(trackIndex, OscLfoDest),
          lfoDestCombo));

  addSlider(oscGroup, OscLfoRate, "Rate (Hz)");
  addSlider(oscGroup, OscLfoAmount, "Amount (%)");

  // 2. Amplitude Env Column
  auto *ampGroup = groups.add(new ControlGroup("Amplitude Env"));
  addAndMakeVisible(ampGroup);
  addSlider(ampGroup, AmpAttack, "Attack");
  addSlider(ampGroup, AmpDecay, "Decay");
  addSlider(ampGroup, AmpSustain, "Sustain Lvl");
  addSlider(ampGroup, AmpRelease, "Release");

  // 3. Filters Column
  auto *filterGroup = groups.add(new ControlGroup("Filters"));
  addAndMakeVisible(filterGroup);
  addSlider(filterGroup, Cutoff, "LP Cutoff");
  addSlider(filterGroup, Resonance, "LP Res");
  addSlider(filterGroup, FilterEnv, "LP Env Amt");
  addSlider(filterGroup, HPCutoff, "HP Cutoff");
  addSlider(filterGroup, HPResonance, "HP Res");
  addSlider(filterGroup, HPFilterEnv, "HP Env Amt");

  // 4. Pitch Env Column
  auto *pitchGroup = groups.add(new ControlGroup("Pitch Env"));
  addAndMakeVisible(pitchGroup);
  addSlider(pitchGroup, PitchEnvAmount, "Amount", "%");
  addSlider(pitchGroup, PitchSpeed, "Speed", "%");
  addSlider(pitchGroup, PitchAttack, "Attack", "ms");
  addSlider(pitchGroup, PitchDecay, "Decay", "ms");
  addSlider(pitchGroup, PitchSustain, "Sustain", "%");
  addSlider(pitchGroup, PitchRelease, "Release", "ms");

  // 5. Effects & Sends Column (New!)
  auto *effGroup = groups.add(new ControlGroup("Track Effects & Sends"));
  addAndMakeVisible(effGroup);
  addSlider(effGroup, Distortion, "Distortion", "%");
  addSlider(effGroup, TrackVolume, "Volume", "%");
  addSlider(effGroup, Pan, "Pan", " CC");

  auto *sendLbl = new juce::Label("", "Sends");
  sendLbl->setFont(juce::Font(14.0f, juce::Font::bold));
  sendLbl->setColour(juce::Label::textColourId, juce::Colours::grey);
  headers.add(sendLbl); // Note: using headers from Master for convenience
                        // or add to Track
  effGroup->addControl(sendLbl);

  addSlider(effGroup, ReverbSend, "Reverb Send", "%");
  addSlider(effGroup, DelaySend, "Delay Send", "%");
  addSlider(effGroup, FlangerSend, "Flanger Send", "%");

  resized();
}

void TrackControls::resized() {
  auto area = getLocalBounds();
  int colW = area.getWidth() / 5;

  for (int i = 0; i < groups.size(); ++i) {
    auto colArea = area.removeFromLeft(colW).reduced(2);
    groups[i]->setBounds(colArea);

    // Layout inside group
    auto gBounds = groups[i]->getLocalBounds().reduced(10);
    gBounds.removeFromTop(30); // Header space

    // Layout children of group
    int childY = 40;
    for (int c = 0; c < groups[i]->getChildren().size(); ++c) {
      auto *child = groups[i]->getChildren()[c];
      if (child == &waveformCombo || child == &lfoShapeCombo ||
          child == &lfoDestCombo) {
        child->setBounds(10, childY, colArea.getWidth() - 20, 25);
        childY += 35;
      } else if (dynamic_cast<juce::Label *>(child)) {

        child->setBounds(10, childY, colArea.getWidth() - 20, 20);
        childY += 25;
      } else {
        child->setBounds(10, childY, colArea.getWidth() - 20,
                         40); // 2-row height
        childY += 45;
      }
    }
  }
}

//==============================================================================
// Sequencer Grid
SequencerGrid::SequencerGrid(KretzDrumVSTAudioProcessor &p) : processor(p) {
  startTimerHz(30); // UI Refresh
}

void SequencerGrid::paint(juce::Graphics &g) {
  g.fillAll(juce::Colour(0xff1E1E1E));

  auto &seq = processor.getSequencer();

  int stepW = getWidth() / 32;
  int trackH = getHeight() / 8;

  int currentSeqStep = seq.getCurrentStep();

  for (int t = 0; t < 8; ++t) {
    for (int s = 0; s < 32; ++s) {
      auto bounds =
          juce::Rectangle<int>(s * stepW, t * trackH, stepW - 2, trackH - 2);

      bool active = seq.getStepActive(t, s);

      if (active)
        g.setColour(juce::Colour(0xffBB86FC));
      else
        g.setColour(juce::Colour(0xff333333));

      // Highlight playing step
      if (s == currentSeqStep) {
        if (active)
          g.setColour(juce::Colour(0xff9965F4)); // brighter active
        else
          g.setColour(juce::Colour(0xff555555)); // brighter empty
      }

      g.fillRect(bounds);

      if (active) {
        g.setColour(juce::Colours::black);
        g.setFont(8.0f);
        // g.drawText... velocity
      }
    }
  }
}

void SequencerGrid::resized() {}

void SequencerGrid::mouseDown(const juce::MouseEvent &e) {
  int stepW = getWidth() / 32;
  int trackH = getHeight() / 8;

  int step = e.x / stepW;
  int track = e.y / trackH;

  if (step >= 0 && step < 32 && track >= 0 && track < 8) {
    processor.getSequencer().toggleStep(track, step);
    repaint();
  }
}

void SequencerGrid::timerCallback() {
  int seqStep = processor.getSequencer().getCurrentStep();
  if (seqStep != playingStep) {
    playingStep = seqStep;
    repaint();
  }
}

//==============================================================================
// Master Controls
MasterControls::MasterControls(KretzDrumVSTAudioProcessor &p) : processor(p) {
  using namespace Params;

  auto *masterGroup = groups.add(new ControlGroup("Master"));
  addAndMakeVisible(masterGroup);

  // Remove the sequential Master adding logic that includes Wet

  // SPLIT Master into 2 Groups? No, just 2 columns within one group.

  addLabel(masterGroup, "Compressor");
  add(masterGroup, CompThreshold, "Comp Thresh", "dB");
  add(masterGroup, CompRatio, "Comp Ratio", ":1");

  addLabel(masterGroup, "Reverb");

  add(masterGroup, RevPreDelay, "Pre-Delay", "ms");
  add(masterGroup, RevTone, "Tone (LPF)", "Hz");

  addLabel(masterGroup, "Delay");
  masterGroup->addControl(&delayTimeCombo);
  delayTimeCombo.addItem("1/16", 1);
  delayTimeCombo.addItem("1/8", 2);
  delayTimeCombo.addItem("1/4", 3);
  delayTimeCombo.addItem("1/2", 4);
  delayTimeAttachment.reset(
      new juce::AudioProcessorValueTreeState::ComboBoxAttachment(
          processor.getAPVTS(), DelayTime, delayTimeCombo));

  add(masterGroup, DelayFeedback, "Delay Fbk", "%");

  addLabel(masterGroup, "Flanger");
  add(masterGroup, FlangerRate, "Rate", "Hz");
  add(masterGroup, FlangerDepth, "Depth", "ms");
  add(masterGroup, FlangerDelay, "Delay", "ms");
  add(masterGroup, FlangerFeedback, "Feedback", "%");

  addLabel(masterGroup, "Master Output");
  add(masterGroup, MasterVolume, "Master Vol", "%");
}

void MasterControls::add(ControlGroup *group, const juce::String &paramId,
                         const juce::String &name, const juce::String &suffix) {
  auto *s = sliders.add(new EffectSlider(name, suffix));
  group->addControl(s);
  s->attachment.reset(new juce::AudioProcessorValueTreeState::SliderAttachment(
      processor.getAPVTS(), paramId, s->slider));
  s->slider.onValueChange();
}

void MasterControls::addLabel(ControlGroup *group, const juce::String &text,
                              bool isSubHeader) {
  auto *lbl = headers.add(new juce::Label("", text));
  lbl->setFont(juce::Font(isSubHeader ? 12.0f : 15.0f, juce::Font::bold));
  lbl->setColour(juce::Label::textColourId,
                 isSubHeader ? juce::Colours::grey : juce::Colours::white);
  group->addControl(lbl);
}

void MasterControls::resized() {
  if (groups.size() > 0) {
    groups[0]->setBounds(getLocalBounds());

    // Multi-Column Layout
    auto area = groups[0]->getLocalBounds().reduced(10);
    area.removeFromTop(30); // Header

    // Col 1: Seq + Comp + Vol
    auto col1 = area.removeFromLeft(area.getWidth() / 2);
    // Col 2: FX
    auto col2 = area;

    // Manual Layout of children
    // We need to know which is which.
    // Seq Button = First Child usually?

    int y1 = 0;
    int y2 = 0;

    seqActiveBtn.setBounds(col1.getX(), col1.getY() + y1, col1.getWidth(), 30);
    y1 += 40;

    // Iterate sliders and place them
    for (auto *s : sliders) {
      // Heuristic: Distinguish by name
      juce::String n =
          s->getName(); // Slider has no name? EffectSlider has label.
      // This is tricky. Let's just stack them and hope or restructure.
      // Better: Layout by index.
    }

    // Fallback: Just simple grid. 2 Columns.
    int childY = 40;
    bool useCol2 = false;
    int midPoint = groups[0]->getChildren().size() / 2;

    int c1_y = 40;
    int c2_y = 40;
    int w = (getWidth() - 30) / 2;

    for (int i = 0; i < groups[0]->getChildren().size(); ++i) {
      auto *child = groups[0]->getChildren()[i];
      // Ensure button is top left

      if (c1_y < 400) { // Fill col 1 first
        if (dynamic_cast<juce::Label *>(child)) {
          child->setBounds(10, c1_y, w, 20);
          c1_y += 25;
        } else if (child == &delayTimeCombo) {
          child->setBounds(10, c1_y, w, 25);
          c1_y += 35;
        } else {
          child->setBounds(10, c1_y, w, 40);
          c1_y += 45;
        }
      } else { // Fill col 2
        if (dynamic_cast<juce::Label *>(child)) {
          child->setBounds(15 + w, c2_y, w, 20);
          c2_y += 25;
        } else if (child == &delayTimeCombo) {
          child->setBounds(15 + w, c2_y, w, 25);
          c2_y += 35;
        } else {
          child->setBounds(15 + w, c2_y, w, 40);
          c2_y += 45;
        }
      }
    }
  }
}

//==============================================================================
KretzDrumVSTAudioProcessorEditor::KretzDrumVSTAudioProcessorEditor(
    KretzDrumVSTAudioProcessor &p)
    : AudioProcessorEditor(&p), audioProcessor(p), trackSelector(p),
      trackControls(p), masterControls(p), sequencerGrid(p) {

  juce::LookAndFeel::setDefaultLookAndFeel(&lookAndFeel);

  addAndMakeVisible(trackSelector);
  addAndMakeVisible(trackControls);
  addAndMakeVisible(masterControls);
  addAndMakeVisible(sequencerGrid);

  addAndMakeVisible(seqActiveBtn);
  seqActiveBtn.setButtonText("SEQUENCER ON/OFF");
  seqActiveAttachment.reset(
      new juce::AudioProcessorValueTreeState::ButtonAttachment(
          p.getAPVTS(), Params::SequencerActive, seqActiveBtn));

  // Save/Load Buttons
  addAndMakeVisible(saveBtn);
  addAndMakeVisible(loadBtn);

  saveBtn.onClick = [this] {
    chooser = std::make_unique<juce::FileChooser>(
        "Save Drumkit Patch",
        juce::File::getSpecialLocation(juce::File::userHomeDirectory),
        "*.kretz;*.xml");

    auto chooserFlags = juce::FileBrowserComponent::saveMode |
                        juce::FileBrowserComponent::canSelectFiles;

    chooser->launchAsync(chooserFlags, [this](const juce::FileChooser &fc) {
      auto file = fc.getResult();
      if (file != juce::File{}) {
        audioProcessor.savePatch(file);
      }
    });
  };

  loadBtn.onClick = [this] {
    chooser = std::make_unique<juce::FileChooser>(
        "Load Drumkit Patch",
        juce::File::getSpecialLocation(juce::File::userHomeDirectory),
        "*.kretz;*.xml");

    auto chooserFlags = juce::FileBrowserComponent::openMode |
                        juce::FileBrowserComponent::canSelectFiles;

    chooser->launchAsync(chooserFlags, [this](const juce::FileChooser &fc) {
      auto file = fc.getResult();
      if (file != juce::File{}) {
        audioProcessor.loadPatch(file);
        // Refresh UI
        trackControls.setTrackIndex(0);
        trackSelector.updateState();
        repaint();
      }
    });
  };

  trackSelector.onTrackSelected = [this](int idx) {
    trackControls.setTrackIndex(idx);
  };

  setSize(1000, 850);
}

KretzDrumVSTAudioProcessorEditor::~KretzDrumVSTAudioProcessorEditor() {
  juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
}

void KretzDrumVSTAudioProcessorEditor::paint(juce::Graphics &g) {
  g.fillAll(juce::Colour(0xff121212));

  g.setColour(juce::Colours::white);
  g.setFont(20.0f);
  g.drawText("Kretz analog drum machine", 20, 10, 400, 30,
             juce::Justification::left, true);
}

void KretzDrumVSTAudioProcessorEditor::resized() {
  auto area = getLocalBounds().reduced(20);

  // Title / Logo Area
  auto titleArea = area.removeFromTop(40);

  area.removeFromTop(10);
  auto trackSelArea = area.removeFromTop(40);
  trackSelector.setBounds(trackSelArea);

  area.removeFromTop(10);

  // Main Controls Row: [Track Controls (80%)] [Master Controls (20%)]
  auto mainRow = area.removeFromTop(480);
  trackControls.setBounds(mainRow.removeFromLeft(mainRow.getWidth() * 0.8));
  masterControls.setBounds(mainRow.reduced(5, 0));

  area.removeFromTop(10);

  // New Seq Toggle Row
  auto seqToggleArea = area.removeFromTop(30);
  seqActiveBtn.setBounds(seqToggleArea.removeFromLeft(200));

  // Save/Load Buttons at the far right of the top row (actually let's put them
  // in the very top area above everything else if possible, or just in this
  // row)
  loadBtn.setBounds(seqToggleArea.removeFromRight(80).reduced(2));
  saveBtn.setBounds(seqToggleArea.removeFromRight(80).reduced(2));

  area.removeFromTop(5);

  sequencerGrid.setBounds(area);
}
