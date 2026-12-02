#pragma once
#include <juce_core/juce_core.h>

namespace SaichanLicense
{
    bool loadOfflineLicense (juce::String& error);
    bool activateOnline (const juce::String& serial, juce::String& error);
    bool isLicensed() noexcept;
    juce::String getStatus();
}
