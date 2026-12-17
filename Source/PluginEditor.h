#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include <array>
#include <memory>

class JapaneseGardenLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override;
};

class SrvDriveAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit SrvDriveAudioProcessorEditor(SrvDriveAudioProcessor&);
    ~SrvDriveAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    struct KnobSlot
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void setupKnob(KnobSlot& slot, const juce::String& paramId, const juce::String& text);
    void setupCombo(juce::ComboBox& box, juce::Label& label,
                    const juce::String& paramId, const juce::String& text,
                    const juce::StringArray& items,
                    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>& attachment);

    void rebuildSceneryPaths(juce::Rectangle<float> bounds);
    void drawSakuraBlossom(juce::Graphics& g, float cx, float cy, float radius, float rotationRad, float alpha) const;

    SrvDriveAudioProcessor& audioProcessor;
    JapaneseGardenLookAndFeel gardenLnf;

    std::array<KnobSlot, 9> knobs;

    juce::Label deviceLabel;
    juce::ComboBox deviceBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> deviceAttachment;

    juce::Label topologyLabel;
    juce::ComboBox topologyBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> topologyAttachment;

    juce::Path farMountainsPath;
    juce::Path midMountainsPath;
    juce::Path forestRidgePath;
    juce::Path streamRibbonPath;
    juce::Path streamHighlightPath;
    juce::Path mossBankPath;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SrvDriveAudioProcessorEditor)
};
