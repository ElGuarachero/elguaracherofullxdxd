#pragma once

#include "PluginProcessor.h"

//==============================================================================
// Estética azul celeste con neón
//==============================================================================
class NeonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    static inline const juce::Colour sky     { 0xff7fd9ff };
    static inline const juce::Colour skyCore { 0xffd9f5ff };
    static inline const juce::Colour track   { 0xff0c2033 };
    static inline const juce::Colour body    { 0xf0060c16 };

    NeonLookAndFeel();

    void drawRotarySlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPos,
                           float rotaryStartAngle,
                           float rotaryEndAngle,
                           juce::Slider& slider) override;
};

//==============================================================================
// Gráfico Kickstart: muestra la curva del sidechain y el punto actual
//==============================================================================
class KickstartGraph : public juce::Component
{
public:
    KickstartGraph (SaichanProcessor& p, juce::Slider& depth, juce::Slider& rate);
    void paint (juce::Graphics&) override;

private:
    SaichanProcessor& processor;
    juce::Slider& depthKnob;
    juce::Slider& rateKnob;
};

//==============================================================================
// Plugin Editor
//==============================================================================
class SaichanEditor : public juce::AudioProcessorEditor,
                      private juce::Timer
{
public:
    explicit SaichanEditor (SaichanProcessor&);
    ~SaichanEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    SaichanProcessor& processor;
    NeonLookAndFeel laf;

    juce::Image background;
    juce::Image logo;

    juce::Slider rateKnob;
    juce::Slider volumeKnob;
    juce::Slider semitonesKnob;
    juce::Slider highPassKnob;
    juce::Slider lowPassKnob;
    juce::Slider noiseKnob;
    juce::Slider glideKnob;
    juce::Slider outputKnob;
    juce::Slider noiseHpKnob;
    juce::Slider noiseLpKnob;
    juce::Slider reverbMixKnob;
    juce::Slider reverbSizeKnob;
    juce::Slider reverbDampingKnob;
    juce::Slider reverbWidthKnob;

    juce::Label rateLabel;
    juce::Label volumeLabel;
    juce::Label semitonesLabel;
    juce::Label highPassLabel;
    juce::Label lowPassLabel;
    juce::Label noiseLabel;
    juce::Label glideLabel;
    juce::Label outputLabel;
    juce::Label noiseHpLabel;
    juce::Label noiseLpLabel;
    juce::Label reverbTitleLabel;
    juce::Label reverbMixLabel;
    juce::Label reverbSizeLabel;
    juce::Label reverbDampingLabel;
    juce::Label reverbWidthLabel;

    juce::ToggleButton noiseSyncButton { "NOISE SYNC" };
    juce::ToggleButton highPassAutoButton { "AUTO RISE" };
    juce::ComboBox highPassBarsBox;
    juce::ToggleButton lowPassAutoButton { "AUTO RISE" };
    juce::ComboBox lowPassBarsBox;

    KickstartGraph kickstart;


    using SliderAttachment =
        juce::AudioProcessorValueTreeState::SliderAttachment;

    using ButtonAttachment =
        juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> rateAttachment;
    std::unique_ptr<SliderAttachment> volumeAttachment;
    std::unique_ptr<SliderAttachment> semitonesAttachment;
    std::unique_ptr<SliderAttachment> highPassAttachment;
    std::unique_ptr<SliderAttachment> lowPassAttachment;
    std::unique_ptr<SliderAttachment> noiseAttachment;
    std::unique_ptr<SliderAttachment> glideAttachment;
    std::unique_ptr<SliderAttachment> outputAttachment;
    std::unique_ptr<SliderAttachment> noiseHpAttachment;
    std::unique_ptr<SliderAttachment> noiseLpAttachment;
    std::unique_ptr<SliderAttachment> reverbMixAttachment;
    std::unique_ptr<SliderAttachment> reverbSizeAttachment;
    std::unique_ptr<SliderAttachment> reverbDampingAttachment;
    std::unique_ptr<SliderAttachment> reverbWidthAttachment;

    std::unique_ptr<ButtonAttachment> noiseSyncAttachment;
    std::unique_ptr<ButtonAttachment> highPassAutoAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> highPassBarsAttachment;
    std::unique_ptr<ButtonAttachment> lowPassAutoAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> lowPassBarsAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SaichanEditor)
};
