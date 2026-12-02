#include "PluginEditor.h"
#include "BinaryData.h"
#include <cmath>

namespace
{
    constexpr int windowSize = 800;
    constexpr int knobW = 132;
    constexpr int knobGap = 12;
    constexpr int rowX0 = 32;
    constexpr int knobH = 104;
    constexpr int row1LabelY = 430;
    constexpr int row1KnobY = 450;
    constexpr int row1ButtonY = 552;
    constexpr int row2LabelY = 600;
    constexpr int row2KnobY = 620;
    constexpr int row2ButtonY = 724;

    int cellX (int index) { return rowX0 + index * (knobW + knobGap); }

    struct FacePoint
    {
        float x, y, radius;
    };

    constexpr FacePoint eyeLeft  { 0.478f, 0.195f, 0.045f };
    constexpr FacePoint eyeRight { 0.570f, 0.195f, 0.045f };
    constexpr FacePoint nose     { 0.522f, 0.245f, 0.035f };
    constexpr FacePoint mouth    { 0.522f, 0.300f, 0.050f };
    constexpr FacePoint earLeft  { 0.410f, 0.255f, 0.040f };
    constexpr FacePoint earRight { 0.626f, 0.255f, 0.040f };

    float proportion (const juce::Slider& s)
    {
        const double range = s.getMaximum() - s.getMinimum();

        if (range <= 0.0)
            return 0.0f;

        return (float) ((s.getValue() - s.getMinimum()) / range);
    }

    juce::String formatFrequency (double hz)
    {
        if (hz >= 1000.0)
            return juce::String (hz / 1000.0, 2) + " kHz";

        return juce::String (juce::roundToInt (hz)) + " Hz";
    }

    void drawBulge (juce::Graphics& g, const juce::Image& photo,
                    const FacePoint& spot, float amount)
    {
        if (amount < 0.01f || ! photo.isValid())
            return;

        const float cx = spot.x * windowSize;
        const float cy = spot.y * windowSize;
        const float r  = spot.radius * windowSize;
        const float strength = 0.5f * amount;

        const int x0 = juce::jmax (0, (int) std::floor (cx - r));
        const int y0 = juce::jmax (0, (int) std::floor (cy - r));
        const int x1 = juce::jmin (photo.getWidth(),  (int) std::ceil (cx + r));
        const int y1 = juce::jmin (photo.getHeight(), (int) std::ceil (cy + r));

        const int w = x1 - x0;
        const int h = y1 - y0;

        if (w <= 0 || h <= 0)
            return;

        juce::Image bulged (juce::Image::RGB, w, h, false);

        for (int y = 0; y < h; ++y)
        {
            for (int x = 0; x < w; ++x)
            {
                const float dx = (float) (x0 + x) + 0.5f - cx;
                const float dy = (float) (y0 + y) + 0.5f - cy;
                const float d  = std::sqrt (dx * dx + dy * dy);

                float k = 1.0f;

                if (d < r)
                {
                    const float t = d / r;
                    k = 1.0f - strength * (1.0f - t * t);
                }

                const int sx = juce::jlimit (0, photo.getWidth()  - 1, (int) (cx + dx * k));
                const int sy = juce::jlimit (0, photo.getHeight() - 1, (int) (cy + dy * k));

                bulged.setPixelAt (x, y, photo.getPixelAt (sx, sy));
            }
        }

        g.drawImageAt (bulged, x0, y0);
    }
}

//==============================================================================
// Look & Feel
//==============================================================================
NeonLookAndFeel::NeonLookAndFeel()
{
    setColour (juce::Label::textColourId, juce::Colours::white);
    setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff050c16));
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::ToggleButton::textColourId, juce::Colours::white);
    setColour (juce::ToggleButton::tickColourId, sky);
    setColour (juce::ToggleButton::tickDisabledColourId, track);
    setColour (juce::ComboBox::textColourId, juce::Colours::white);
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff0c2033));
    setColour (juce::ComboBox::outlineColourId, sky.withAlpha (0.75f));
    setColour (juce::ComboBox::arrowColourId, sky);
}

void NeonLookAndFeel::drawRotarySlider (
    juce::Graphics& g,
    int x, int y, int width, int height,
    float sliderPos,
    float startAngle,
    float endAngle,
    juce::Slider&)
{
    auto bounds = juce::Rectangle<float> (
        (float) x, (float) y, (float) width, (float) height).reduced (12.0f);

    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = startAngle + sliderPos * (endAngle - startAngle);

    juce::Path trackArc;
    trackArc.addCentredArc (centre.x, centre.y, radius, radius,
                            0.0f, startAngle, endAngle, true);

    g.setColour (track);
    g.strokePath (trackArc,
        juce::PathStrokeType (6.0f, juce::PathStrokeType::curved,
                              juce::PathStrokeType::rounded));

    juce::Path activeArc;
    activeArc.addCentredArc (centre.x, centre.y, radius, radius,
                             0.0f, startAngle, angle, true);

    for (int i = 4; i >= 1; --i)
    {
        g.setColour (sky.withAlpha (0.10f * (float) i));
        g.strokePath (activeArc,
            juce::PathStrokeType (5.0f + (float) i * 3.0f,
                juce::PathStrokeType::curved,
                juce::PathStrokeType::rounded));
    }

    g.setColour (skyCore);
    g.strokePath (activeArc,
        juce::PathStrokeType (4.0f, juce::PathStrokeType::curved,
                              juce::PathStrokeType::rounded));

    const float knobRadius = radius * 0.68f;

    auto knobArea = juce::Rectangle<float> (
        centre.x - knobRadius, centre.y - knobRadius,
        knobRadius * 2.0f, knobRadius * 2.0f);

    for (int i = 3; i >= 1; --i)
    {
        g.setColour (sky.withAlpha (0.08f * (float) i));
        g.drawEllipse (knobArea.expanded ((float) i * 2.0f), 2.0f);
    }

    g.setColour (body);
    g.fillEllipse (knobArea);

    g.setColour (sky);
    g.drawEllipse (knobArea, 2.0f);

    const float innerRadius = radius * 0.28f;
    const float outerRadius = radius * 0.57f;

    const float px = centre.x + std::sin (angle) * innerRadius;
    const float py = centre.y - std::cos (angle) * innerRadius;
    const float qx = centre.x + std::sin (angle) * outerRadius;
    const float qy = centre.y - std::cos (angle) * outerRadius;

    g.setColour (skyCore);
    g.drawLine (px, py, qx, qy, 3.5f);
}

//==============================================================================
// Kickstart graph
//==============================================================================
KickstartGraph::KickstartGraph (SaichanProcessor& p,
                                juce::Slider& depth,
                                juce::Slider& rate)
    : processor (p), depthKnob (depth), rateKnob (rate)
{
}

void KickstartGraph::paint (juce::Graphics& g)
{
    const auto box = getLocalBounds().toFloat();

    g.setColour (juce::Colour (0xc8020811));
    g.fillRoundedRectangle (box, 12.0f);

    g.setColour (NeonLookAndFeel::sky.withAlpha (0.5f));
    g.drawRoundedRectangle (box.reduced (0.5f), 12.0f, 1.2f);

    const auto plot = box.reduced (14.0f, 12.0f);

    const float depth = (float) depthKnob.getValue();
    const float minGain = 1.0f - depth * (1.0f - 0.22f);
    const bool active = rateKnob.getValue() > 0.01;

    auto gainAt = [minGain, active] (float x)
    {
        return active ? minGain + (1.0f - minGain) * x * x : 1.0f;
    };

    auto toY = [plot] (float gain)
    {
        return plot.getBottom() - (gain - 0.22f) / 0.78f * plot.getHeight();
    };

    juce::Path curve;

    for (int i = 0; i <= 64; ++i)
    {
        const float x = (float) i / 64.0f;
        const juce::Point<float> p (plot.getX() + x * plot.getWidth(),
                                    toY (gainAt (x)));

        if (i == 0)
            curve.startNewSubPath (p);
        else
            curve.lineTo (p);
    }

    for (int i = 4; i >= 1; --i)
    {
        g.setColour (NeonLookAndFeel::sky.withAlpha (0.12f * (float) i));
        g.strokePath (curve, juce::PathStrokeType ((float) i * 3.0f));
    }

    g.setColour (NeonLookAndFeel::skyCore);
    g.strokePath (curve, juce::PathStrokeType (2.0f));

    if (active)
    {
        const float phase = processor.getVisualPhase();
        const float dotX = plot.getX() + phase * plot.getWidth();
        const float dotY = toY (gainAt (phase));

        g.setColour (NeonLookAndFeel::sky.withAlpha (0.35f));
        g.fillEllipse (dotX - 10.0f, dotY - 10.0f, 20.0f, 20.0f);

        g.setColour (NeonLookAndFeel::skyCore);
        g.fillEllipse (dotX - 5.0f, dotY - 5.0f, 10.0f, 10.0f);
    }
}

//==============================================================================
// Editor
//==============================================================================
SaichanEditor::SaichanEditor (SaichanProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      background (juce::ImageFileFormat::loadFrom (BinaryData::fede_rodriguez_jpg,
                                                   BinaryData::fede_rodriguez_jpgSize)),
      logo (juce::ImageFileFormat::loadFrom (BinaryData::logo_png,
                                             BinaryData::logo_pngSize)),
      kickstart (p, volumeKnob, rateKnob)
{
    setLookAndFeel (&laf);
    setSize (windowSize, windowSize);

    serialEntry.setTextToShowWhenEmpty (
        juce::String::fromUTF8 ("INGRES" "\xC3\x81" " TU N" "\xC3\x9A" "MERO DE SERIE"),
        juce::Colours::lightgrey);
    serialEntry.setInputRestrictions (39, "0123456789abcdefABCDEF-");
    serialEntry.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff0c2033));
    serialEntry.setColour (juce::TextEditor::outlineColourId, NeonLookAndFeel::sky);
    serialEntry.setColour (juce::TextEditor::textColourId, juce::Colours::white);
    addAndMakeVisible (serialEntry);

    activateButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff0c2033));
    activateButton.setColour (juce::TextButton::textColourOffId, NeonLookAndFeel::skyCore);
    activateButton.onClick = [this]
    {
        activateButton.setEnabled (false);
        licenseStatusLabel.setText ("CONECTANDO CON EL SERVIDOR...", juce::dontSendNotification);
        juce::String message;
        const bool ok = processor.activateLicense (serialEntry.getText(), message);
        if (ok)
        {
            serialEntry.setVisible (false);
            activateButton.setVisible (false);
            licenseStatusLabel.setText ("LICENCIA ACTIVADA", juce::dontSendNotification);
            licenseStatusLabel.setBounds (300, 38, 245, 36);
        }
        else
        {
            licenseStatusLabel.setText (message, juce::dontSendNotification);
        }

        licenseStatusLabel.setColour (juce::Label::textColourId,
                                      ok ? juce::Colours::lightgreen : juce::Colours::orange);
        licenseStatusLabel.setColour (juce::Label::backgroundColourId,
                                      juce::Colour (0xd0102418));
        licenseStatusLabel.setColour (juce::Label::outlineColourId,
                                      ok ? juce::Colours::limegreen : NeonLookAndFeel::sky);
        licenseStatusLabel.setBorderSize (juce::BorderSize<int> (1));
        activateButton.setEnabled (true);
        repaint();
    };
    addAndMakeVisible (activateButton);

    const bool alreadyLicensed = processor.isLicenseActive();
    if (alreadyLicensed)
    {
        serialEntry.setVisible (false);
        activateButton.setVisible (false);
        licenseStatusLabel.setBounds (300, 38, 245, 36);
    }

    licenseStatusLabel.setText (alreadyLicensed ? "LICENCIA ACTIVADA" : processor.getLicenseStatus(),
                                juce::dontSendNotification);
    licenseStatusLabel.setJustificationType (juce::Justification::centred);
    licenseStatusLabel.setFont (juce::Font (12.0f, juce::Font::bold));
    licenseStatusLabel.setColour (juce::Label::textColourId,
                                  alreadyLicensed ? juce::Colours::lightgreen : NeonLookAndFeel::sky);
    licenseStatusLabel.setColour (juce::Label::backgroundColourId, juce::Colour (0xd0102418));
    licenseStatusLabel.setColour (juce::Label::outlineColourId,
                                  alreadyLicensed ? juce::Colours::limegreen : NeonLookAndFeel::sky);
    licenseStatusLabel.setBorderSize (juce::BorderSize<int> (1));
    addAndMakeVisible (licenseStatusLabel);

    if (background.isValid())
        background = background.rescaled (windowSize, windowSize,
                                          juce::Graphics::highResamplingQuality);

    // Convierte el logo original en una silueta negra y prepara su capa de neón celeste.
    if (logo.isValid())
    {
        juce::Image blackLogo (juce::Image::ARGB, logo.getWidth(), logo.getHeight(), true);
        logoGlow = juce::Image (juce::Image::ARGB, logo.getWidth(), logo.getHeight(), true);

        for (int y = 0; y < logo.getHeight(); ++y)
        {
            for (int x = 0; x < logo.getWidth(); ++x)
            {
                const auto sourcePixel = logo.getPixelAt (x, y);
                const auto alpha = sourcePixel.getAlpha();
                blackLogo.setPixelAt (x, y, juce::Colour (0xff000000).withAlpha (alpha / 255.0f));
                logoGlow.setPixelAt (x, y, NeonLookAndFeel::skyCore.withAlpha (alpha / 255.0f));
            }
        }

        logo = blackLogo;
    }

    auto styleKnob = [] (juce::Slider& s)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, knobW, 20);
    };

    auto setupLabel = [this] (juce::Label& label, const juce::String& text)
    {
        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (juce::Font (14.0f, juce::Font::bold));
        addAndMakeVisible (label);
    };

    styleKnob (rateKnob);
    rateKnob.setDoubleClickReturnValue (true, 8.0);

    rateKnob.textFromValueFunction = [this] (double value)
    {
        if (value < 0.01)
            return juce::String ("OFF");

        return juce::String (value, 2) + " Hz";
    };
    addAndMakeVisible (rateKnob);

    styleKnob (volumeKnob);
    volumeKnob.setRange (0.0, 1.0, 0.01);
    volumeKnob.setDoubleClickReturnValue (true, 1.0);
    volumeKnob.textFromValueFunction = [] (double value)
    {
        return juce::String (juce::roundToInt (value * 100.0)) + " %";
    };
    addAndMakeVisible (volumeKnob);

    styleKnob (semitonesKnob);
    semitonesKnob.setRange (-12.0, 12.0, 0.01);
    semitonesKnob.setDoubleClickReturnValue (true, 0.0);
    semitonesKnob.textFromValueFunction = [] (double value)
    {
        return juce::String (value, 1) + " st";
    };
    addAndMakeVisible (semitonesKnob);

    styleKnob (highPassKnob);
    highPassKnob.setNormalisableRange (juce::NormalisableRange<double> (20.0, 2000.0, 0.01, 0.3));
    highPassKnob.setDoubleClickReturnValue (true, 20.0);
    highPassKnob.textFromValueFunction = [] (double value) { return formatFrequency (value); };
    addAndMakeVisible (highPassKnob);

    styleKnob (lowPassKnob);
    lowPassKnob.setNormalisableRange (juce::NormalisableRange<double> (200.0, 20000.0, 0.01, 0.3));
    lowPassKnob.setDoubleClickReturnValue (true, 20000.0);
    lowPassKnob.textFromValueFunction = [] (double value) { return formatFrequency (value); };
    addAndMakeVisible (lowPassKnob);

    styleKnob (noiseKnob);
    noiseKnob.setRange (0.0, 1.0, 0.001);
    noiseKnob.setDoubleClickReturnValue (true, 0.0);
    noiseKnob.textFromValueFunction = [] (double value)
    {
        if (value < 0.001)
            return juce::String ("OFF");

        return juce::String (juce::roundToInt (value * 100.0)) + " %";
    };
    addAndMakeVisible (noiseKnob);

    styleKnob (glideKnob);
    glideKnob.setRange (0.0, 2000.0, 1.0);
    glideKnob.setDoubleClickReturnValue (true, 0.0);
    glideKnob.textFromValueFunction = [] (double v)
    { return v < 1.0 ? juce::String ("OFF") : juce::String (juce::roundToInt (v)) + " ms"; };
    addAndMakeVisible (glideKnob);

    styleKnob (outputKnob);
    outputKnob.setRange (-24.0, 12.0, 0.01);
    outputKnob.setDoubleClickReturnValue (true, 0.0);
    outputKnob.textFromValueFunction = [] (double v) { return juce::String (v, 1) + " dB"; };
    addAndMakeVisible (outputKnob);

    auto setupFrequencyKnob = [&] (juce::Slider& slider, double min, double max, double def)
    {
        styleKnob (slider);
        slider.setNormalisableRange (juce::NormalisableRange<double> (min, max, 0.01, 0.3));
        slider.setDoubleClickReturnValue (true, def);
        slider.textFromValueFunction = [] (double v) { return formatFrequency (v); };
        addAndMakeVisible (slider);
    };
    setupFrequencyKnob (noiseHpKnob, 20.0, 20000.0, 20.0);
    setupFrequencyKnob (noiseLpKnob, 200.0, 20000.0, 20000.0);


    setupLabel (rateLabel, "RATE");
    setupLabel (volumeLabel, "VOLUME");
    setupLabel (semitonesLabel, "SEMITONES");
    setupLabel (highPassLabel, "HIGH PASS");
    setupLabel (lowPassLabel, "LOW PASS");
    setupLabel (noiseLabel, "NOISE");
    setupLabel (glideLabel, "GLIDE");
    setupLabel (outputLabel, "OUTPUT");
    setupLabel (noiseHpLabel, "NOISE HP");
    setupLabel (noiseLpLabel, "NOISE LP");


    noiseSyncButton.setClickingTogglesState (true);
    addAndMakeVisible (noiseSyncButton);

    highPassAutoButton.setClickingTogglesState (true);
    addAndMakeVisible (highPassAutoButton);
    highPassBarsBox.addItemList (
        juce::StringArray { "4 BARS", "8 BARS", "16 BARS" }, 1);
    addAndMakeVisible (highPassBarsBox);

    lowPassAutoButton.setClickingTogglesState (true);
    addAndMakeVisible (lowPassAutoButton);
    lowPassBarsBox.addItemList (
        juce::StringArray { "4 BARS", "8 BARS", "16 BARS" }, 1);
    addAndMakeVisible (lowPassBarsBox);

    addAndMakeVisible (kickstart);

    rateAttachment = std::make_unique<SliderAttachment> (
        processor.apvts, "rate", rateKnob);

    volumeAttachment = std::make_unique<SliderAttachment> (
        processor.apvts, "depth", volumeKnob);

    semitonesAttachment = std::make_unique<SliderAttachment> (
        processor.apvts, "semitones", semitonesKnob);

    highPassAttachment = std::make_unique<SliderAttachment> (
        processor.apvts, "highpass", highPassKnob);

    lowPassAttachment = std::make_unique<SliderAttachment> (
        processor.apvts, "lowpass", lowPassKnob);

    noiseAttachment = std::make_unique<SliderAttachment> (
        processor.apvts, "noise", noiseKnob);
    glideAttachment = std::make_unique<SliderAttachment> (
        processor.apvts, "glide", glideKnob);
    outputAttachment = std::make_unique<SliderAttachment> (
        processor.apvts, "output", outputKnob);
    noiseHpAttachment = std::make_unique<SliderAttachment> (
        processor.apvts, "noisehp", noiseHpKnob);
    noiseLpAttachment = std::make_unique<SliderAttachment> (
        processor.apvts, "noiselp", noiseLpKnob);

    noiseSyncAttachment = std::make_unique<ButtonAttachment> (
        processor.apvts, "noisesync", noiseSyncButton);

    highPassAutoAttachment = std::make_unique<ButtonAttachment> (
        processor.apvts, "highpassauto", highPassAutoButton);
    highPassBarsAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.apvts, "highpassbars", highPassBarsBox);

    lowPassAutoAttachment = std::make_unique<ButtonAttachment> (
        processor.apvts, "lowpassauto", lowPassAutoButton);
    lowPassBarsAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.apvts, "lowpassbars", lowPassBarsBox);

    startTimerHz (30);
}

SaichanEditor::~SaichanEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void SaichanEditor::timerCallback()
{
    repaint();
}

void SaichanEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    if (background.isValid())
        g.drawImage (background, bounds);
    else
        g.fillAll (juce::Colour (0xff050a14));

    drawBulge (g, background, eyeLeft,  proportion (rateKnob));
    drawBulge (g, background, eyeRight, proportion (rateKnob));
    drawBulge (g, background, mouth,    proportion (noiseKnob));
    drawBulge (g, background, nose,     proportion (noiseKnob));
    drawBulge (g, background, earLeft,  proportion (highPassKnob));
    drawBulge (g, background, earRight, proportion (lowPassKnob));

    // Logo separado del personaje, ubicado a la derecha con halo de neón celeste.
    if (logo.isValid())
    {
        const juce::Rectangle<int> logoArea (574, 112, 190, 190);

        if (logoGlow.isValid())
        {
            g.setOpacity (0.18f);
            for (int offset = -5; offset <= 5; offset += 2)
                g.drawImageWithin (logoGlow, logoArea.getX() + offset, logoArea.getY() + offset,
                                   logoArea.getWidth(), logoArea.getHeight(),
                                   juce::RectanglePlacement::centred);
            g.setOpacity (1.0f);
        }

        g.drawImageWithin (logo, logoArea.getX(), logoArea.getY(),
                           logoArea.getWidth(), logoArea.getHeight(),
                           juce::RectanglePlacement::centred);
    }


    g.setColour (NeonLookAndFeel::sky.withAlpha (0.7f));
    g.drawRoundedRectangle (bounds.reduced (7.0f), 17.0f, 2.0f);

    auto plate = juce::Rectangle<float> (20.0f, 414.0f, 760.0f, 374.0f);

    g.setColour (juce::Colour (0xc4020811));
    g.fillRoundedRectangle (plate, 16.0f);

    g.setColour (NeonLookAndFeel::sky.withAlpha (0.45f));
    g.drawRoundedRectangle (plate.reduced (0.5f), 16.0f, 1.2f);
}

void SaichanEditor::resized()
{
    kickstart.setBounds (24, 24, 260, 118);
    serialEntry.setBounds (300, 38, 245, 30);
    activateButton.setBounds (300, 76, 110, 30);
    licenseStatusLabel.setBounds (300, 110, 245, 24);

    // Fila superior: RATE, VOLUME, SEMITONES, GLIDE, OUTPUT
    juce::Slider* topSliders[] = { &rateKnob, &volumeKnob, &semitonesKnob, &glideKnob, &outputKnob };
    juce::Label* topLabels[] = { &rateLabel, &volumeLabel, &semitonesLabel, &glideLabel, &outputLabel };
    for (int i = 0; i < 5; ++i)
    {
        const int x = cellX (i);
        topLabels[i]->setBounds (x, row1LabelY, knobW, 20);
        topSliders[i]->setBounds (x, row1KnobY, knobW, knobH);
    }

    // Fila inferior: HIGH PASS, LOW PASS, NOISE, NOISE HP, NOISE LP
    juce::Slider* bottomSliders[] = { &highPassKnob, &lowPassKnob, &noiseKnob, &noiseHpKnob, &noiseLpKnob };
    juce::Label* bottomLabels[] = { &highPassLabel, &lowPassLabel, &noiseLabel, &noiseHpLabel, &noiseLpLabel };
    for (int i = 0; i < 5; ++i)
    {
        const int x = cellX (i);
        bottomLabels[i]->setBounds (x, row2LabelY, knobW, 20);
        bottomSliders[i]->setBounds (x, row2KnobY, knobW, knobH);
    }
    noiseSyncButton.setBounds (cellX (2) + 12, row2ButtonY, 108, 24);
    highPassAutoButton.setBounds (cellX (0), row2ButtonY, 74, 24);
    highPassBarsBox.setBounds (cellX (0) + 76, row2ButtonY, 56, 24);
    lowPassAutoButton.setBounds (cellX (1), row2ButtonY, 74, 24);
    lowPassBarsBox.setBounds (cellX (1) + 76, row2ButtonY, 56, 24);

}
