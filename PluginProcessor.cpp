#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

//==============================================================================
// Constructor
//==============================================================================
SaichanProcessor::SaichanProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createParameterLayout())
{
    pRate      = apvts.getRawParameterValue ("rate");
    pSemitones = apvts.getRawParameterValue ("semitones");
    pHighPass  = apvts.getRawParameterValue ("highpass");
    pLowPass   = apvts.getRawParameterValue ("lowpass");
    pLowPassAuto = apvts.getRawParameterValue ("lowpassauto");
    pLowPassBars = apvts.getRawParameterValue ("lowpassbars");
    pHighPassAuto = apvts.getRawParameterValue ("highpassauto");
    pHighPassBars = apvts.getRawParameterValue ("highpassbars");
    pNoise     = apvts.getRawParameterValue ("noise");
    pNoiseSync = apvts.getRawParameterValue ("noisesync");
    pDepth     = apvts.getRawParameterValue ("depth");
    pGlide     = apvts.getRawParameterValue ("glide");
    pNoiseHighPass = apvts.getRawParameterValue ("noisehp");
    pNoiseLowPass  = apvts.getRawParameterValue ("noiselp");
    pOutput    = apvts.getRawParameterValue ("output");
    pEchoMix = apvts.getRawParameterValue ("echomix");
    pEchoTime = apvts.getRawParameterValue ("echotime");
    pEchoFeedback = apvts.getRawParameterValue ("echofeedback");
    pEchoFilter = apvts.getRawParameterValue ("echofilter");
}

//==============================================================================
// Parameters
//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout
SaichanProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "rate", 1 },
        "RATE",
        juce::NormalisableRange<float> (0.0f, 32.0f, 0.01f),
        8.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "semitones", 1 },
        "SEMITONES",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.01f),
        0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "highpass", 1 },
        "HIGH PASS",
        juce::NormalisableRange<float> (20.0f, 2000.0f, 0.01f, 0.3f),
        20.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "lowpass", 1 },
        "LOW PASS",
        juce::NormalisableRange<float> (200.0f, 20000.0f, 0.01f, 0.3f),
        20000.0f));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "lowpassauto", 1 }, "LOW PASS AUTO RISE", false));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "lowpassbars", 1 }, "LOW PASS RISE BARS",
        juce::StringArray { "4 BARS", "8 BARS", "16 BARS" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "highpassauto", 1 }, "HIGH PASS AUTO RISE", false));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "highpassbars", 1 }, "HIGH PASS RISE BARS",
        juce::StringArray { "4 BARS", "8 BARS", "16 BARS" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "noise", 1 },
        "NOISE",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f),
        0.0f));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "noisesync", 1 },
        "NOISE SYNC",
        true));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "depth", 1 },
        "VOLUME",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f),
        1.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "glide", 1 }, "GLIDE",
        juce::NormalisableRange<float> (0.0f, 2000.0f, 1.0f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "noisehp", 1 }, "NOISE HP",
        juce::NormalisableRange<float> (20.0f, 20000.0f, 0.01f, 0.3f), 20.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "noiselp", 1 }, "NOISE LP",
        juce::NormalisableRange<float> (200.0f, 20000.0f, 0.01f, 0.3f), 20000.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "output", 1 }, "OUTPUT",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.01f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "echomix", 1 }, "DUB ECHO MIX",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "echotime", 1 }, "DUB ECHO TIME",
        juce::NormalisableRange<float> (50.0f, 1000.0f, 1.0f), 375.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "echofeedback", 1 }, "DUB ECHO FEEDBACK",
        juce::NormalisableRange<float> (0.0f, 0.90f, 0.001f), 0.35f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "echofilter", 1 }, "DUB ECHO FILTER",
        juce::NormalisableRange<float> (300.0f, 12000.0f, 1.0f, 0.35f), 6000.0f));

    return { params.begin(), params.end() };
}

//==============================================================================
// Bus layout
//==============================================================================
bool SaichanProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

//==============================================================================
// Filters
//==============================================================================
void SaichanProcessor::updateFilters (double hpFreq, double lpFreq)
{
    const double limit = sampleRate * 0.45;
    hpFreq = juce::jlimit (20.0, limit, hpFreq);
    lpFreq = juce::jlimit (20.0, limit, lpFreq);

    if (hpFreq != lastHpFreq)
    {
        lastHpFreq = hpFreq;

        for (int ch = 0; ch < 2; ++ch)
            for (int s = 0; s < filterStages; ++s)
                hpFilters[ch][s].setHighPass (sampleRate, hpFreq, butterworthQ[s]);
    }

    if (lpFreq != lastLpFreq)
    {
        lastLpFreq = lpFreq;

        for (int ch = 0; ch < 2; ++ch)
            for (int s = 0; s < filterStages; ++s)
                lpFilters[ch][s].setLowPass (sampleRate, lpFreq, butterworthQ[s]);
    }
}

void SaichanProcessor::updateNoiseFilters (double hpFreq, double lpFreq)
{
    const double limit = sampleRate * 0.45;
    hpFreq = juce::jlimit (20.0, limit, hpFreq);
    lpFreq = juce::jlimit (20.0, limit, lpFreq);

    if (hpFreq != lastNoiseHpFreq)
    {
        lastNoiseHpFreq = hpFreq;
        for (int ch = 0; ch < 2; ++ch)
            noiseHpFilters[ch].setHighPass (sampleRate, hpFreq, 0.70710678);
    }

    if (lpFreq != lastNoiseLpFreq)
    {
        lastNoiseLpFreq = lpFreq;
        for (int ch = 0; ch < 2; ++ch)
            noiseLpFilters[ch].setLowPass (sampleRate, lpFreq, 0.70710678);
    }
}

//==============================================================================
// Prepare
//==============================================================================
void SaichanProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    pumpPhase = 0.0;
    currentGain = 1.0f;
    pitchPhase = 0.0f;
    pitchWritePosition = 0;
    smoothedRateHz = 2.0f;
    smoothedSemitones = 0.0f;
    noiseInputEnvelope = 0.0f;
    lowPassRiseTriggered = false;
    highPassRiseTriggered = false;
    lowPassRiseWasEnabled = false;
    highPassRiseWasEnabled = false;
    lowPassRiseElapsedBeats = 0.0;
    highPassRiseElapsedBeats = 0.0;
    lowPassRiseLastBars = -1;
    highPassRiseLastBars = -1;

    pitchDelayBuffer.setSize (2, juce::jmax (2048, (int) (sampleRate * 0.25)));
    pitchDelayBuffer.clear();
    echoDelayBuffer.setSize (2, juce::jmax (2, (int) std::ceil (sampleRate * 2.0)));
    echoDelayBuffer.clear();
    echoWritePosition = 0;
    echoFilterStateL = echoFilterStateR = 0.0f;

    for (int ch = 0; ch < 2; ++ch)
        for (int s = 0; s < filterStages; ++s)
        {
            hpFilters[ch][s].reset();
            lpFilters[ch][s].reset();
        }

    lastHpFreq = -1.0;
    lastLpFreq = -1.0;
    lastNoiseHpFreq = -1.0;
    lastNoiseLpFreq = -1.0;

    if (auto* playHead = getPlayHead())
    {
        if (auto position = playHead->getPosition())
        {
            if (auto hostBpm = position->getBpm())
                bpm = *hostBpm;
        }
    }
}

//==============================================================================
// Audio processing
//==============================================================================
void SaichanProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                     juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();

    if (buffer.getNumChannels() < 2 || numSamples == 0)
        return;

    const float requestedRate = pRate->load();
    const float requestedSemitones = pSemitones->load();
    const float glideMs = pGlide->load();
    const float outputDb = pOutput->load();
    const float noiseLevel = pNoise->load();
    const bool noiseFollowsRate = pNoiseSync->load() > 0.5f;

    // Cuánto se aplica el efecto de pumping (VOLUME): 0 = nada, 1 = completo
    const float depth = juce::jlimit (0.0f, 1.0f, pDepth->load());
    const float minimumGain = 1.0f - depth * (1.0f - 0.22f);

    // Curva cuadrática: el volumen sube de forma suave con la perilla
    const float noiseGain = noiseLevel * noiseLevel * 0.25f;

    // El tempo del host define cuánto duran los BARS, pero el conteo
    // comienza únicamente cuando el detector recibe audio en la entrada.
    if (auto* playHead = getPlayHead())
    {
        if (auto position = playHead->getPosition())
        {
            if (auto hostBpm = position->getBpm())
                bpm = juce::jlimit (30.0, 300.0, *hostBpm);
        }
    }

    const bool lowPassAutoEnabled = pLowPassAuto->load() > 0.5f;
    const bool highPassAutoEnabled = pHighPassAuto->load() > 0.5f;
    const int barsChoices[] = { 4, 8, 16 };
    const int lowPassBarsIndex = juce::jlimit (0, 2, juce::roundToInt (pLowPassBars->load()));
    const int highPassBarsIndex = juce::jlimit (0, 2, juce::roundToInt (pHighPassBars->load()));
    const int lowPassRiseBars = barsChoices[lowPassBarsIndex];
    const int highPassRiseBars = barsChoices[highPassBarsIndex];
    const double lowPassRiseDurationBeats = (double) lowPassRiseBars * 4.0;
    const double highPassRiseDurationBeats = (double) highPassRiseBars * 4.0;
    const double beatsPerSample = bpm / (60.0 * sampleRate);
    const double manualHighPass = pHighPass->load();
    const double manualLowPass = pLowPass->load();

    // Cambiar BARS o apagar/encender un barrido lo rearma: espera audio nuevo.
    if (! lowPassAutoEnabled)
    {
        lowPassRiseTriggered = false;
        lowPassRiseElapsedBeats = 0.0;
    }
    else if (! lowPassRiseWasEnabled || lowPassRiseBars != lowPassRiseLastBars)
    {
        lowPassRiseTriggered = false;
        lowPassRiseElapsedBeats = 0.0;
    }

    if (! highPassAutoEnabled)
    {
        highPassRiseTriggered = false;
        highPassRiseElapsedBeats = 0.0;
    }
    else if (! highPassRiseWasEnabled || highPassRiseBars != highPassRiseLastBars)
    {
        highPassRiseTriggered = false;
        highPassRiseElapsedBeats = 0.0;
    }

    lowPassRiseWasEnabled = lowPassAutoEnabled;
    highPassRiseWasEnabled = highPassAutoEnabled;
    lowPassRiseLastBars = lowPassRiseBars;
    highPassRiseLastBars = highPassRiseBars;

    // Los filtros principales se ajustan sample-accurate dentro del loop de audio.
    updateNoiseFilters (pNoiseHighPass->load(), pNoiseLowPass->load());

    // RATE funciona exclusivamente en Hz (0 = apagado).
    const bool requestedPumpEnabled = requestedRate > 0.001f;
    const double frequency = juce::jlimit (0.01, 32.0, (double) requestedRate);
    const double targetCycleSeconds = requestedPumpEnabled ? 1.0 / frequency : 0.5;
    const float targetRateHz = requestedPumpEnabled
        ? (float) (1.0 / targetCycleSeconds) : 0.0f;

    const float glideSeconds = glideMs * 0.001f;
    const float glideCoefficient = glideSeconds <= 0.0001f ? 1.0f
        : 1.0f - std::exp (-1.0f / (float) (glideSeconds * sampleRate));

    const float targetForSmoothing = targetRateHz;
    const float semitoneCoefficient = glideCoefficient;

    // El pitch y el rate siguen el tiempo de glide elegido.
    const float outputGain = juce::Decibels::decibelsToGain (outputDb);

    const int delaySize = pitchDelayBuffer.getNumSamples();
    const float windowSamples = (float) (sampleRate * 0.08);
    const float minimumDelay = (float) (sampleRate * 0.005);


    float* left = buffer.getWritePointer (0);
    float* right = buffer.getWritePointer (1);

    float* delayL = pitchDelayBuffer.getWritePointer (0);
    float* delayR = pitchDelayBuffer.getWritePointer (1);

    auto readInterpolated = [] (const float* data, int size, float position)
    {
        while (position < 0.0f)
            position += (float) size;

        while (position >= (float) size)
            position -= (float) size;

        const int index1 = (int) position;
        const int index2 = (index1 + 1) % size;
        const float fraction = position - (float) index1;

        return data[index1] + fraction * (data[index2] - data[index1]);
    };

    for (int i = 0; i < numSamples; ++i)
    {
        // Detectar audio de entrada (no el inicio de la canción/playhead).
        // El umbral evita disparos por ruido digital muy bajo.
        const float rawInputLevel = juce::jmax (std::abs (left[i]), std::abs (right[i]));
        constexpr float autoRiseDetectionThreshold = 0.001f; // aprox. -60 dBFS

        if (rawInputLevel >= autoRiseDetectionThreshold)
        {
            if (lowPassAutoEnabled && ! lowPassRiseTriggered)
            {
                lowPassRiseTriggered = true;
                lowPassRiseElapsedBeats = 0.0;
            }
            if (highPassAutoEnabled && ! highPassRiseTriggered)
            {
                highPassRiseTriggered = true;
                highPassRiseElapsedBeats = 0.0;
            }
        }

        double lowPassProgress = 0.0;
        double highPassProgress = 0.0;

        if (lowPassAutoEnabled && lowPassRiseTriggered)
        {
            lowPassProgress = juce::jlimit (0.0, 1.0,
                lowPassRiseElapsedBeats / lowPassRiseDurationBeats);
            if (lowPassRiseElapsedBeats < lowPassRiseDurationBeats)
                lowPassRiseElapsedBeats += beatsPerSample;
        }

        if (highPassAutoEnabled && highPassRiseTriggered)
        {
            highPassProgress = juce::jlimit (0.0, 1.0,
                highPassRiseElapsedBeats / highPassRiseDurationBeats);
            if (highPassRiseElapsedBeats < highPassRiseDurationBeats)
                highPassRiseElapsedBeats += beatsPerSample;
        }

        // Barridos logarítmicos: LP 20 Hz -> 20 kHz; HP 20 kHz -> valor de la perilla.
        const double automatedLowPass = lowPassAutoEnabled
            ? 20.0 * std::pow (1000.0, lowPassProgress) : manualLowPass;
        const double automatedHighPass = highPassAutoEnabled
            ? 20000.0 * std::pow (juce::jmax (0.001, manualHighPass / 20000.0), highPassProgress)
            : manualHighPass;

        if ((i % 16) == 0)
            updateFilters (automatedHighPass, automatedLowPass);

        // Silencio digital total al comienzo; abre suavemente durante el barrido.
        double autoRiseGain = 1.0;
        if (lowPassAutoEnabled)
            autoRiseGain = juce::jmin (autoRiseGain, lowPassProgress);
        if (highPassAutoEnabled)
            autoRiseGain = juce::jmin (autoRiseGain, highPassProgress);
        autoRiseGain = autoRiseGain * autoRiseGain * (3.0 - 2.0 * autoRiseGain);

        smoothedRateHz += (targetForSmoothing - smoothedRateHz) * glideCoefficient;
        smoothedSemitones += (requestedSemitones - smoothedSemitones) * semitoneCoefficient;

        const bool pumpEnabled = smoothedRateHz > 0.001f;
        const double phaseIncrement = pumpEnabled ? (double) smoothedRateHz / sampleRate : 0.0;
        const float pitchRatio = std::pow (2.0f, smoothedSemitones / 12.0f);
        const bool pitchEnabled = std::abs (smoothedSemitones) > 0.01f;
        const float pitchPhaseIncrement = pitchEnabled
            ? std::abs (pitchRatio - 1.0f) / windowSamples : 0.0f;

        // 1. Pumping rítmico
        float pumpShape = 0.0f;

        if (pumpEnabled)
        {
            const float phase = (float) pumpPhase;

            const float curve = phase * phase;
            currentGain = minimumGain + (1.0f - minimumGain) * curve;
            pumpShape = 1.0f - curve;

            pumpPhase += phaseIncrement;

            if (pumpPhase >= 1.0)
                pumpPhase -= 1.0;
        }
        else
        {
            currentGain = 1.0f;
        }

        // 2. Pitch
        float inputL = left[i];
        float inputR = right[i];

        if (pitchEnabled)
        {
            delayL[pitchWritePosition] = inputL;
            delayR[pitchWritePosition] = inputR;

            const float phaseA = (float) pitchPhase;
            const float phaseB = std::fmod (phaseA + 0.5f, 1.0f);

            const float direction = (smoothedSemitones > 0.0f) ? -1.0f : 1.0f;

            const float delayA = minimumDelay
                + (direction > 0.0f ? phaseA : 1.0f - phaseA) * windowSamples;

            const float delayB = minimumDelay
                + (direction > 0.0f ? phaseB : 1.0f - phaseB) * windowSamples;

            const float readA = (float) pitchWritePosition - delayA;
            const float readB = (float) pitchWritePosition - delayB;

            const float fadeA = 0.5f - 0.5f * std::cos (
                phaseA * juce::MathConstants<float>::twoPi);

            const float fadeB = 1.0f - fadeA;

            const float shiftedL =
                readInterpolated (delayL, delaySize, readA) * fadeA
                + readInterpolated (delayL, delaySize, readB) * fadeB;

            const float shiftedR =
                readInterpolated (delayR, delaySize, readA) * fadeA
                + readInterpolated (delayR, delaySize, readB) * fadeB;

            inputL = shiftedL;
            inputR = shiftedR;

            pitchPhase += pitchPhaseIncrement;

            if (pitchPhase >= 1.0f)
                pitchPhase -= 1.0f;
        }
        else
        {
            delayL[pitchWritePosition] = inputL;
            delayR[pitchWritePosition] = inputR;
        }

        // 3. Aplicar pumping
        float outL = inputL * currentGain;
        float outR = inputR * currentGain;

        // 4. High pass y low pass, 8.º orden cada uno
        for (int s = 0; s < filterStages; ++s)
        {
            outL = hpFilters[0][s].process (outL);
            outR = hpFilters[1][s].process (outR);
        }

        for (int s = 0; s < filterStages; ++s)
        {
            outL = lpFilters[0][s].process (outL);
            outR = lpFilters[1][s].process (outR);
        }

        // 5. Noise: se habilita solo mientras haya señal en la entrada.
        // Detector con ataque rápido y release suave para evitar cortes bruscos.
        const float inputLevel = juce::jmax (std::abs (inputL), std::abs (inputR));
        constexpr float noiseGateAttackMs = 5.0f;
        constexpr float noiseGateReleaseMs = 70.0f;
        constexpr float noiseGateThreshold = 0.0005f; // aprox. -66 dBFS
        constexpr float noiseGateFullLevel = 0.0063f;  // aprox. -44 dBFS

        const float gateTimeMs = inputLevel > noiseInputEnvelope
            ? noiseGateAttackMs : noiseGateReleaseMs;
        const float gateCoefficient = std::exp (
            -1.0f / (float) (0.001 * gateTimeMs * sampleRate));
        noiseInputEnvelope = inputLevel + gateCoefficient * (noiseInputEnvelope - inputLevel);

        const float inputGate = juce::jlimit (0.0f, 1.0f,
            (noiseInputEnvelope - noiseGateThreshold)
            / (noiseGateFullLevel - noiseGateThreshold));

        const float noiseEnvelope = noiseFollowsRate
            ? (pumpEnabled ? pumpShape : 0.0f)
            : 1.0f;

        const float amp = noiseGain * noiseEnvelope * inputGate;
        float noiseL = (noiseRandom.nextFloat() * 2.0f - 1.0f) * amp;
        float noiseR = (noiseRandom.nextFloat() * 2.0f - 1.0f) * amp;

        noiseL = noiseHpFilters[0].process (noiseL);
        noiseR = noiseHpFilters[1].process (noiseR);
        noiseL = noiseLpFilters[0].process (noiseL);
        noiseR = noiseLpFilters[1].process (noiseR);

        outL = (outL + noiseL) * outputGain * (float) autoRiseGain;
        outR = (outR + noiseR) * outputGain * (float) autoRiseGain;

        left[i] = outL;
        right[i] = outR;

        // 6. Avanzar el buffer de delay
        pitchWritePosition = (pitchWritePosition + 1) % delaySize;
    }

    // DUB ECHO estéreo al final de la cadena.
    const float echoMix = juce::jlimit (0.0f, 1.0f, pEchoMix->load());
    const float echoFeedback = juce::jlimit (0.0f, 0.90f, pEchoFeedback->load());
    const float echoTimeMs = juce::jlimit (50.0f, 1000.0f, pEchoTime->load());
    const float echoCutoff = juce::jlimit (300.0f, 12000.0f, pEchoFilter->load());
    const int echoDelaySamples = juce::jlimit (1, echoDelayBuffer.getNumSamples() - 1,
        (int) std::round (echoTimeMs * 0.001 * sampleRate));
    const float echoFilterCoefficient = 1.0f - std::exp (
        -2.0f * juce::MathConstants<float>::pi * echoCutoff / (float) sampleRate);

    for (int i = 0; i < numSamples; ++i)
    {
        const int readPosition = (echoWritePosition - echoDelaySamples
                                  + echoDelayBuffer.getNumSamples())
                                  % echoDelayBuffer.getNumSamples();

        const float dryL = left[i];
        const float dryR = right[i];
        const float delayedL = echoDelayBuffer.getSample (0, readPosition);
        const float delayedR = echoDelayBuffer.getSample (1, readPosition);

        echoFilterStateL += echoFilterCoefficient * (delayedL - echoFilterStateL);
        echoFilterStateR += echoFilterCoefficient * (delayedR - echoFilterStateR);

        // Feedback cruzado para un efecto ping-pong estéreo.
        echoDelayBuffer.setSample (0, echoWritePosition, dryL + echoFilterStateR * echoFeedback);
        echoDelayBuffer.setSample (1, echoWritePosition, dryR + echoFilterStateL * echoFeedback);

        left[i] = dryL * (1.0f - echoMix) + delayedL * echoMix;
        right[i] = dryR * (1.0f - echoMix) + delayedR * echoMix;

        echoWritePosition = (echoWritePosition + 1) % echoDelayBuffer.getNumSamples();
    }

    meter.store (1.0f - currentGain);
    visualPhase.store ((float) pumpPhase);
}

//==============================================================================
// Editor
//==============================================================================
juce::AudioProcessorEditor* SaichanProcessor::createEditor()
{
    return new SaichanEditor (*this);
}

//==============================================================================
// Save and restore
//==============================================================================
void SaichanProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void SaichanProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));

    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
// Plugin entry point
//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SaichanProcessor();
}
