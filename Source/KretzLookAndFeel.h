#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

class KretzLookAndFeel : public juce::LookAndFeel_V4 {
public:
  KretzLookAndFeel() {
    setColour(juce::Slider::thumbColourId, juce::Colour(0xffBB86FC));
    setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffBB86FC));
    setColour(juce::Slider::rotarySliderOutlineColourId,
              juce::Colour(0xff2F2F2F));

    setColour(juce::TextButton::buttonColourId, juce::Colour(0xffBB86FC));
    setColour(juce::TextButton::textColourOffId, juce::Colours::black);
    setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff9965F4));

    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff424242));
    setColour(juce::ComboBox::textColourId, juce::Colours::white);
    setColour(juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
  }

  void drawRotarySlider(juce::Graphics &g, int x, int y, int width, int height,
                        float sliderPos, const float rotaryStartAngle,
                        const float rotaryEndAngle,
                        juce::Slider &slider) override {
    auto radius = (float)juce::jmin(width / 2, height / 2) - 4.0f;
    auto centreX = (float)x + (float)width * 0.5f;
    auto centreY = (float)y + (float)height * 0.5f;
    auto rx = centreX - radius;
    auto ry = centreY - radius;
    auto rw = radius * 2.0f;
    auto angle =
        rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Fill
    g.setColour(juce::Colour(0xff2F2F2F));
    g.fillEllipse(rx, ry, rw, rw);

    // Outline
    g.setColour(juce::Colour(0xff444444));
    g.drawEllipse(rx, ry, rw, rw, 1.0f);

    // Arc
    juce::Path p;
    auto arcRadius = radius - 2.0f;
    bool isBipolar = slider.getProperties()["isBipolar"];
    float startAngle = rotaryStartAngle;

    if (isBipolar) {
      // Center is 12 o'clock (approx mid angle)
      // Or usually (start + end) / 2
      startAngle = (rotaryStartAngle + rotaryEndAngle) * 0.5f;
    }

    // From start to current
    juce::Path valueArc;
    valueArc.addCentredArc(centreX, centreY, arcRadius, arcRadius, 0.0f,
                           startAngle, angle, true);

    g.setColour(findColour(juce::Slider::rotarySliderFillColourId));
    g.strokePath(valueArc,
                 juce::PathStrokeType(4.0f, juce::PathStrokeType::curved,
                                      juce::PathStrokeType::rounded));

    // Thumb (Dot)
    // ...
  }

  void drawLinearSlider(juce::Graphics &g, int x, int y, int width, int height,
                        float sliderPos, float minSliderPos, float maxSliderPos,
                        const juce::Slider::SliderStyle style,
                        juce::Slider &slider) override {
    auto trackHeight = 6.0f;
    auto trackArea = juce::Rectangle<float>(
        x, y + (height - trackHeight) * 0.5f, width, trackHeight);

    // Track Trough
    g.setColour(juce::Colour(0xff333333));
    g.fillRoundedRectangle(trackArea, 3.0f);

    // Active Part (Optional, but web app seems to just have a thumb)
    // Thumb
    auto thumbWidth = 14.0f;
    auto thumbHeight = 14.0f;
    auto thumbX = sliderPos - thumbWidth * 0.5f;
    auto thumbY = y + (height - thumbHeight) * 0.5f;

    g.setColour(juce::Colour(0xffBB86FC)); // Purple
    g.fillEllipse(thumbX, thumbY, thumbWidth, thumbHeight);
  }

  void drawComboBox(juce::Graphics &g, int width, int height, bool isButtonDown,
                    int buttonX, int buttonY, int buttonW, int buttonH,
                    juce::ComboBox &box) override {
    g.setColour(juce::Colour(0xff333333));
    g.fillRoundedRectangle(0, 0, width, height, 4.0f);

    g.setColour(juce::Colours::white);
    g.setFont(14.0f);
    g.drawText(box.getText(), 10, 0, width - 30, height,
               juce::Justification::centredLeft);

    // Arrow
    g.setColour(juce::Colour(0xffBB86FC));
    juce::Path p;
    p.addTriangle(width - 20, height * 0.4f, width - 10, height * 0.4f,
                  width - 15, height * 0.6f);
    g.fillPath(p);
  }
};
