#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>

class SrvDriveAudioProcessor : public juce::AudioProcessor
{
public:
    enum class ClipDevice
    {
        GermaniumBJT = 0,
        SiliconBJT,
        JFET,
        MOSFET
    };

    enum class ClipTopology
    {
        StageSaturation = 0,
        HardClip,
        SoftClip,
        Asymmetric
    };

    SrvDriveAudioProcessor();
    ~SrvDriveAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    static constexpr int maxChannels = 2;
    static constexpr int osStages = 2; // 2^2 = 4x oversampling

    struct ChannelState
    {
        juce::dsp::IIR::Filter<float> bodyFilter;
        juce::dsp::IIR::Filter<float> biteFilter;

        juce::dsp::IIR::Filter<float> hp720;
        juce::dsp::IIR::Filter<float> hp60;
        juce::dsp::IIR::Filter<float> opampLp;
        juce::dsp::IIR::Filter<float> toneLp;

        juce::dsp::IIR::Filter<float> postHp80;
        juce::dsp::IIR::Filter<float> midFilter;
        juce::dsp::IIR::Filter<float> presenceFilter;
        juce::dsp::IIR::Filter<float> airFilter;
        juce::dsp::IIR::Filter<float> postLp11k;

        void reset()
        {
            bodyFilter.reset();
            biteFilter.reset();
            hp720.reset();
            hp60.reset();
            opampLp.reset();
            toneLp.reset();
            postHp80.reset();
            midFilter.reset();
            presenceFilter.reset();
            airFilter.reset();
            postLp11k.reset();
        }
    };

    void updateCoefficients(double baseFs, double osFs,
                            float drive, float tone, float boostDb,
                            float bodyDb, float biteDb, float midDb,
                            float presenceDb, float airDb);

    static juce::dsp::IIR::Coefficients<float>::Ptr makeButterworth2ndOrder(
        bool isHighPass, double sampleRate, double cutoffHz);

    static float evalClipper(float x, float baseAsym, ClipDevice device, ClipTopology topology);

    double currentSampleRate = 44100.0;
    std::array<ChannelState, maxChannels> channels;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedLevelGain { 0.70794578f };

    float lastDrive = -1e9f, lastTone = -1e9f, lastBoost = -1e9f;
    float lastBody = -1e9f, lastBite = -1e9f, lastMid = -1e9f;
    float lastPresence = -1e9f, lastAir = -1e9f;
    double lastFs = -1.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SrvDriveAudioProcessor)
};
