#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

SrvDriveAudioProcessor::SrvDriveAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    oversampling = std::make_unique<juce::dsp::Oversampling<float>>(
        maxChannels, osStages,
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,
        true);
}

juce::AudioProcessorValueTreeState::ParameterLayout SrvDriveAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "drive", "Drive", juce::NormalisableRange<float>(0.0f, 15.0f, 0.01f), 7.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "tone", "Tone", juce::NormalisableRange<float>(0.0f, 10.0f, 0.01f), 6.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "boost", "Boost", juce::NormalisableRange<float>(-12.0f, 24.0f, 0.1f), 0.0f, "dB"));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "level", "Level", juce::NormalisableRange<float>(-36.0f, 12.0f, 0.1f), -3.0f, "dB"));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "body", "Body", juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 2.5f, "dB"));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "bite", "Bite", juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 3.0f, "dB"));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "mid", "Mid", juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 3.0f, "dB"));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "presence", "Presence", juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 4.0f, "dB"));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "air", "Air", juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 2.0f, "dB"));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "clip_device", "Clip Device",
        juce::StringArray { "Germanium BJT", "Silicon BJT", "JFET", "MOSFET" }, 1));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "clip_topology", "Topology",
        juce::StringArray { "Stage Saturation", "Hard Clip", "Soft Clip", "Asymmetric" }, 3));

    return { params.begin(), params.end() };
}

juce::dsp::IIR::Coefficients<float>::Ptr SrvDriveAudioProcessor::makeButterworth2ndOrder(
    bool isHighPass, double sampleRate, double cutoffHz)
{
    const double nyquist = sampleRate * 0.5;
    const double clampedFc = std::clamp(cutoffHz, 10.0, nyquist * 0.95);
    const double w0 = 2.0 * juce::MathConstants<double>::pi * clampedFc / sampleRate;
    const double cw = std::cos(w0);
    const double sw = std::sin(w0);
    const double q = 1.0 / std::sqrt(2.0);
    const double alpha = sw / (2.0 * q);

    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a0 = 1.0, a1 = 0.0, a2 = 0.0;

    if (isHighPass)
    {
        b0 = (1.0 + cw) * 0.5;
        b1 = -(1.0 + cw);
        b2 = (1.0 + cw) * 0.5;
    }
    else
    {
        b0 = (1.0 - cw) * 0.5;
        b1 = 1.0 - cw;
        b2 = (1.0 - cw) * 0.5;
    }

    a0 = 1.0 + alpha;
    a1 = -2.0 * cw;
    a2 = 1.0 - alpha;

    return new juce::dsp::IIR::Coefficients<float>(
        static_cast<float>(b0 / a0),
        static_cast<float>(b1 / a0),
        static_cast<float>(b2 / a0),
        1.0f,
        static_cast<float>(a1 / a0),
        static_cast<float>(a2 / a0));
}

float SrvDriveAudioProcessor::evalClipper(float x, float baseAsym, ClipDevice device, ClipTopology topology)
{
    float asym = baseAsym;
    float deviceGain = 1.0f;
    float biasOffset = 0.0f;
    float knee = 1.0f;

    switch (device)
    {
        case ClipDevice::GermaniumBJT:
            deviceGain = 0.80f;
            biasOffset = 0.06f;
            knee = 0.72f;
            asym += 0.12f;
            break;
        case ClipDevice::SiliconBJT:
            deviceGain = 1.15f;
            biasOffset = 0.0f;
            knee = 1.25f;
            asym += 0.02f;
            break;
        case ClipDevice::JFET:
            deviceGain = 0.95f;
            biasOffset = 0.02f;
            knee = 0.85f;
            asym += 0.08f;
            break;
        case ClipDevice::MOSFET:
            deviceGain = 1.08f;
            biasOffset = -0.03f;
            knee = 1.40f;
            asym += 0.10f;
            break;
    }

    if (topology == ClipTopology::Asymmetric)
        asym = std::clamp(asym + 0.28f, 0.0f, 0.65f);
    else if (topology == ClipTopology::HardClip)
        asym = std::max(0.0f, asym * 0.35f);

    float s = x * deviceGain + biasOffset;

    if (device == ClipDevice::JFET && topology == ClipTopology::StageSaturation)
    {
        const float quad = s * std::abs(s) * 0.7f + s * 0.5f;
        return std::tanh(quad * knee);
    }

    switch (topology)
    {
        case ClipTopology::StageSaturation:
        {
            const float shaped = s * knee;
            return std::tanh(shaped) * 0.85f + std::tanh(shaped * 0.5f) * 0.25f;
        }
        case ClipTopology::HardClip:
        {
            const float driveHard = s * (2.6f * knee);
            const float hardChop = std::clamp(driveHard, -0.85f, 0.85f);
            return 0.75f * hardChop + 0.25f * std::tanh(driveHard * 1.5f);
        }
        case ClipTopology::SoftClip:
        {
            const float softIn = s * (0.85f * knee);
            return std::tanh(softIn * 1.1f);
        }
        case ClipTopology::Asymmetric:
        {
            const float gainSide = (s >= 0.0f) ? (1.0f + asym) : (1.0f - asym);
            const float y = std::tanh(s * gainSide * knee);
            return (s >= 0.0f) ? y : (y * (1.0f - 0.20f * asym));
        }
    }

    return std::tanh(s);
}

void SrvDriveAudioProcessor::updateCoefficients(
    double baseFs, double osFs,
    float drive, float tone, float boostDb,
    float bodyDb, float biteDb, float midDb,
    float presenceDb, float airDb)
{
    auto bodyCoeffs = juce::dsp::IIR::Coefficients<float>::makeLowShelf(
        baseFs, 200.0, 0.7, juce::Decibels::decibelsToGain(bodyDb));
    auto biteCoeffs = juce::dsp::IIR::Coefficients<float>::makePeakFilter(
        baseFs, 2200.0, 1.0, juce::Decibels::decibelsToGain(biteDb));

    auto hp720Coeffs = juce::dsp::IIR::Coefficients<float>::makeFirstOrderHighPass(osFs, 720.0);
    auto hp60Coeffs  = juce::dsp::IIR::Coefficients<float>::makeFirstOrderHighPass(osFs, 60.0);

    const double opampFc = 1700.0 + 800.0 * std::min(static_cast<double>(drive) / 10.0, 1.5);
    auto opampLpCoeffs = juce::dsp::IIR::Coefficients<float>::makeFirstOrderLowPass(osFs, opampFc);

    const double rawToneFc = 1800.0 * std::pow(5.0, static_cast<double>(tone) / 10.0);
    const double clampedToneFc = std::min(rawToneFc, osFs * 0.5 - 1000.0);
    auto toneLpCoeffs = juce::dsp::IIR::Coefficients<float>::makeFirstOrderLowPass(
        osFs, std::max(20.0, clampedToneFc));

    auto postHp80Coeffs   = makeButterworth2ndOrder(true,  baseFs, 80.0);
    auto midCoeffs        = juce::dsp::IIR::Coefficients<float>::makePeakFilter(
        baseFs, 850.0, 0.9, juce::Decibels::decibelsToGain(midDb));
    auto presenceCoeffs   = juce::dsp::IIR::Coefficients<float>::makePeakFilter(
        baseFs, 3200.0, 1.1, juce::Decibels::decibelsToGain(presenceDb));
    auto airCoeffs        = juce::dsp::IIR::Coefficients<float>::makeHighShelf(
        baseFs, 7000.0, 0.7, juce::Decibels::decibelsToGain(airDb));
    auto postLp11kCoeffs  = makeButterworth2ndOrder(false, baseFs, 11000.0);

    for (auto& ch : channels)
    {
        ch.bodyFilter.coefficients     = bodyCoeffs;
        ch.biteFilter.coefficients     = biteCoeffs;
        ch.hp720.coefficients          = hp720Coeffs;
        ch.hp60.coefficients           = hp60Coeffs;
        ch.opampLp.coefficients        = opampLpCoeffs;
        ch.toneLp.coefficients         = toneLpCoeffs;
        ch.postHp80.coefficients       = postHp80Coeffs;
        ch.midFilter.coefficients      = midCoeffs;
        ch.presenceFilter.coefficients = presenceCoeffs;
        ch.airFilter.coefficients      = airCoeffs;
        ch.postLp11k.coefficients      = postLp11kCoeffs;
    }

    lastDrive = drive;
    lastTone = tone;
    lastBoost = boostDb;
    lastBody = bodyDb;
    lastBite = biteDb;
    lastMid = midDb;
    lastPresence = presenceDb;
    lastAir = airDb;
    lastFs = baseFs;
}

void SrvDriveAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    oversampling->initProcessing(static_cast<size_t>(samplesPerBlock));

    const int latency = juce::roundToInt(oversampling->getLatencyInSamples());
    setLatencySamples(latency);

    smoothedLevelGain.reset(sampleRate, 0.02);

    for (auto& ch : channels)
        ch.reset();

    lastFs = -1.0;
}

void SrvDriveAudioProcessor::releaseResources()
{
    oversampling->reset();
}

bool SrvDriveAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& mainIn  = layouts.getMainInputChannelSet();
    const auto& mainOut = layouts.getMainOutputChannelSet();

    if (mainIn.isDisabled() || mainOut.isDisabled())
        return false;
    if (mainIn != mainOut)
        return false;
    return mainIn == juce::AudioChannelSet::mono() || mainIn == juce::AudioChannelSet::stereo();
}

void SrvDriveAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = std::min(buffer.getNumChannels(), maxChannels);
    const int numSamples  = buffer.getNumSamples();
    if (numChannels == 0 || numSamples == 0)
        return;

    const float drive    = apvts.getRawParameterValue("drive")->load();
    const float tone     = apvts.getRawParameterValue("tone")->load();
    const float boostDb  = apvts.getRawParameterValue("boost")->load();
    const float levelDb  = apvts.getRawParameterValue("level")->load();
    const float bodyDb   = apvts.getRawParameterValue("body")->load();
    const float biteDb   = apvts.getRawParameterValue("bite")->load();
    const float midDb    = apvts.getRawParameterValue("mid")->load();
    const float presDb   = apvts.getRawParameterValue("presence")->load();
    const float airDb    = apvts.getRawParameterValue("air")->load();

    const int deviceIdx   = static_cast<int>(apvts.getRawParameterValue("clip_device")->load());
    const int topologyIdx = static_cast<int>(apvts.getRawParameterValue("clip_topology")->load());

    const auto device   = static_cast<ClipDevice>(std::clamp(deviceIdx, 0, 3));
    const auto topology = static_cast<ClipTopology>(std::clamp(topologyIdx, 0, 3));

    const double osFs = currentSampleRate * oversampling->getOversamplingFactor();

    if (currentSampleRate != lastFs ||
        drive != lastDrive || tone != lastTone || boostDb != lastBoost ||
        bodyDb != lastBody || biteDb != lastBite || midDb != lastMid ||
        presDb != lastPresence || airDb != lastAir)
    {
        updateCoefficients(currentSampleRate, osFs, drive, tone, boostDb,
                           bodyDb, biteDb, midDb, presDb, airDb);
    }

    for (int c = 0; c < numChannels; ++c)
    {
        auto* data = buffer.getWritePointer(c);
        for (int i = 0; i < numSamples; ++i)
        {
            float s = channels[c].bodyFilter.processSample(data[i]);
            data[i] = channels[c].biteFilter.processSample(s);
        }
    }

    juce::dsp::AudioBlock<float> block(buffer);
    auto osBlock = oversampling->processSamplesUp(block);
    const size_t osNumSamples = osBlock.getNumSamples();

    const float baseAsym = 0.15f;
    const float gainStage = (1.0f + (drive / 10.0f) * 300.0f) *
                            juce::Decibels::decibelsToGain(boostDb);

    for (size_t c = 0; c < static_cast<size_t>(numChannels); ++c)
    {
        auto* osData = osBlock.getChannelPointer(c);
        auto& chState = channels[c];

        for (size_t i = 0; i < osNumSamples; ++i)
        {
            const float xo = osData[i];

            float band = chState.hp720.processSample(xo);
            band = chState.hp60.processSample(band);

            const float driven = gainStage * band;
            const float clipped = evalClipper(driven, baseAsym, device, topology) * 0.35f;

            float y = xo + clipped;
            const float opampFiltered = chState.opampLp.processSample(y);
            y = 0.5f * opampFiltered + 0.5f * y;

            y = std::tanh(1.6f * y);
            y = chState.toneLp.processSample(y);

            osData[i] = y;
        }
    }

    oversampling->processSamplesDown(block);

    smoothedLevelGain.setTargetValue(juce::Decibels::decibelsToGain(levelDb));

    for (int c = 0; c < numChannels; ++c)
    {
        auto* data = buffer.getWritePointer(c);
        auto& chState = channels[c];

        for (int i = 0; i < numSamples; ++i)
        {
            float y = chState.postHp80.processSample(data[i]);
            y = chState.midFilter.processSample(y);
            y = chState.presenceFilter.processSample(y);
            y = chState.airFilter.processSample(y);
            y = chState.postLp11k.processSample(y);

            const float outGain = (c == 0) ? smoothedLevelGain.getNextValue() : smoothedLevelGain.getCurrentValue();
            data[i] = y * outGain;
        }
    }
}

juce::AudioProcessorEditor* SrvDriveAudioProcessor::createEditor()
{
    return new SrvDriveAudioProcessorEditor(*this);
}

void SrvDriveAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void SrvDriveAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SrvDriveAudioProcessor();
}
