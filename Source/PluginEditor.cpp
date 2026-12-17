#include "PluginEditor.h"
#include <cmath>

void JapaneseGardenLookAndFeel::drawRotarySlider(
    juce::Graphics& g, int x, int y, int width, int height,
    float sliderPosProportional, float rotaryStartAngle,
    float rotaryEndAngle, juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                        static_cast<float>(width), static_cast<float>(height)).reduced(4.0f);
    const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    if (radius <= 4.0f)
        return;

    const auto centre = bounds.getCentre();
    const float knobRadius = radius * 0.72f;
    const float arcRadius = radius * 0.89f;
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // Subtle outer moss/jade arc track
    juce::Path trackArc;
    trackArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius,
                         0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0x66b8d8be));
    g.strokePath(trackArc, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active progress arc (sakura/amber-jade blend)
    if (sliderPosProportional > 0.005f)
    {
        juce::Path valueArc;
        valueArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius,
                             0.0f, rotaryStartAngle, angle, true);
        g.setColour(juce::Colour(0xffe5989b));
        g.strokePath(valueArc, juce::PathStrokeType(2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Soft drop shadow under knob cap
    g.setColour(juce::Colour(0x660b1917));
    g.fillEllipse(centre.x - knobRadius, centre.y - knobRadius + 3.0f, knobRadius * 2.0f, knobRadius * 2.0f);

    // Brushed slate-jade knob body
    juce::ColourGradient capGrad(juce::Colour(0xff2c423f), centre.x - knobRadius * 0.4f, centre.y - knobRadius * 0.5f,
                              juce::Colour(0xff142220), centre.x + knobRadius * 0.5f, centre.y + knobRadius * 0.6f, false);
    g.setGradientFill(capGrad);
    g.fillEllipse(centre.x - knobRadius, centre.y - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);

    // Fine rim highlight
    g.setColour(juce::Colour(0x88cde6d5));
    g.drawEllipse(centre.x - knobRadius + 0.5f, centre.y - knobRadius + 0.5f,
                  knobRadius * 2.0f - 1.0f, knobRadius * 2.0f - 1.0f, 1.0f);

    // Indicator pointer line
    juce::Path pointer;
    const float innerR = knobRadius * 0.28f;
    const float outerR = knobRadius * 0.84f;
    pointer.startNewSubPath(centre.x + innerR * std::sin(angle), centre.y - innerR * std::cos(angle));
    pointer.lineTo(centre.x + outerR * std::sin(angle), centre.y - outerR * std::cos(angle));

    g.setColour(juce::Colour(0xfff7ede2));
    g.strokePath(pointer, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::ignoreUnused(slider);
}

void JapaneseGardenLookAndFeel::drawComboBox(
    juce::Graphics& g, int width, int height, bool,
    int, int, int, int, juce::ComboBox&)
{
    auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);

    g.setColour(juce::Colour(0xcc122422));
    g.fillRoundedRectangle(bounds, 6.0f);

    g.setColour(juce::Colour(0x77b8d8be));
    g.drawRoundedRectangle(bounds, 6.0f, 1.0f);

    // Minimalist chevron
    const float arrowX = bounds.getRight() - 14.0f;
    const float arrowY = bounds.getCentreY();
    juce::Path chevron;
    chevron.startNewSubPath(arrowX - 4.0f, arrowY - 2.0f);
    chevron.lineTo(arrowX, arrowY + 2.5f);
    chevron.lineTo(arrowX + 4.0f, arrowY - 2.0f);
    g.setColour(juce::Colour(0xffe5989b));
    g.strokePath(chevron, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

SrvDriveAudioProcessorEditor::SrvDriveAudioProcessorEditor(SrvDriveAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&gardenLnf);

    setupKnob(knobs[0], "drive",    "DRIVE");
    setupKnob(knobs[1], "tone",     "TONE");
    setupKnob(knobs[2], "boost",    "BOOST");
    setupKnob(knobs[3], "level",    "LEVEL");
    setupKnob(knobs[4], "body",     "BODY");
    setupKnob(knobs[5], "bite",     "BITE");
    setupKnob(knobs[6], "mid",      "MID");
    setupKnob(knobs[7], "presence", "PRESENCE");
    setupKnob(knobs[8], "air",      "AIR");

    setupCombo(deviceBox, deviceLabel, "clip_device", "DEVICE",
               { "Germanium BJT", "Silicon BJT", "JFET", "MOSFET" }, deviceAttachment);
    setupCombo(topologyBox, topologyLabel, "clip_topology", "TOPOLOGY",
               { "Stage Saturation", "Hard Clip", "Soft Clip", "Asymmetric" }, topologyAttachment);

    setSize(700, 380);
}

SrvDriveAudioProcessorEditor::~SrvDriveAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

void SrvDriveAudioProcessorEditor::setupKnob(KnobSlot& slot, const juce::String& paramId, const juce::String& text)
{
    slot.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slot.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 76, 19);
    slot.slider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xfff4efe6));
    slot.slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0x5510201e));
    slot.slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0x33b8d8be));
    addAndMakeVisible(slot.slider);

    slot.label.setText(text, juce::dontSendNotification);
    slot.label.setJustificationType(juce::Justification::centred);
    slot.label.setFont(juce::FontOptions(12.0f, juce::Font::bold));
    slot.label.setColour(juce::Label::textColourId, juce::Colour(0xffe8f3ec));
    addAndMakeVisible(slot.label);

    slot.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, paramId, slot.slider);
}

void SrvDriveAudioProcessorEditor::setupCombo(
    juce::ComboBox& box, juce::Label& label,
    const juce::String& paramId, const juce::String& text,
    const juce::StringArray& items,
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>& attachment)
{
    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centredLeft);
    label.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    label.setColour(juce::Label::textColourId, juce::Colour(0xffcfe5d7));
    addAndMakeVisible(label);

    box.addItemList(items, 1);
    box.setColour(juce::ComboBox::textColourId, juce::Colour(0xfff4efe6));
    addAndMakeVisible(box);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor.apvts, paramId, box);
}

void SrvDriveAudioProcessorEditor::rebuildSceneryPaths(juce::Rectangle<float> b)
{
    const float w = b.getWidth();
    const float h = b.getHeight();
    const float x0 = b.getX();
    const float y0 = b.getY();

    // Distant misty mountain range
    farMountainsPath.clear();
    farMountainsPath.startNewSubPath(x0, y0 + h * 0.42f);
    farMountainsPath.lineTo(x0 + w * 0.14f, y0 + h * 0.16f);
    farMountainsPath.lineTo(x0 + w * 0.27f, y0 + h * 0.31f);
    farMountainsPath.lineTo(x0 + w * 0.45f, y0 + h * 0.12f);
    farMountainsPath.lineTo(x0 + w * 0.63f, y0 + h * 0.27f);
    farMountainsPath.lineTo(x0 + w * 0.81f, y0 + h * 0.15f);
    farMountainsPath.lineTo(x0 + w, y0 + h * 0.34f);
    farMountainsPath.lineTo(x0 + w, y0 + h);
    farMountainsPath.lineTo(x0, y0 + h);
    farMountainsPath.closeSubPath();

    // Mid-ground ridges
    midMountainsPath.clear();
    midMountainsPath.startNewSubPath(x0, y0 + h * 0.54f);
    midMountainsPath.cubicTo(x0 + w * 0.18f, y0 + h * 0.26f,
                             x0 + w * 0.30f, y0 + h * 0.46f,
                             x0 + w * 0.52f, y0 + h * 0.28f);
    midMountainsPath.cubicTo(x0 + w * 0.72f, y0 + h * 0.16f,
                             x0 + w * 0.86f, y0 + h * 0.38f,
                             x0 + w, y0 + h * 0.44f);
    midMountainsPath.lineTo(x0 + w, y0 + h);
    midMountainsPath.lineTo(x0, y0 + h);
    midMountainsPath.closeSubPath();

    // Gentle forest tree-line silhouette
    forestRidgePath.clear();
    forestRidgePath.startNewSubPath(x0, y0 + h * 0.62f);
    const int steps = 44;
    for (int i = 0; i <= steps; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(steps);
        const float px = x0 + t * w;
        const float crownWave = 6.0f * std::sin(t * 46.0f) + 3.5f * std::cos(t * 97.0f);
        const float baseCurve = y0 + h * (0.49f + 0.09f * std::sin(t * 4.5f + 0.6f));
        forestRidgePath.lineTo(px, baseCurve + crownWave * 0.45f);
    }
    forestRidgePath.lineTo(x0 + w, y0 + h);
    forestRidgePath.lineTo(x0, y0 + h);
    forestRidgePath.closeSubPath();

    // Winding garden stream ribbon
    streamRibbonPath.clear();
    streamRibbonPath.startNewSubPath(x0 + w * 0.12f, y0 + h * 0.52f);
    streamRibbonPath.cubicTo(x0 + w * 0.28f, y0 + h * 0.64f,
                             x0 + w * 0.16f, y0 + h * 0.78f,
                             x0 + w * 0.44f, y0 + h * 0.86f);
    streamRibbonPath.cubicTo(x0 + w * 0.68f, y0 + h * 0.93f,
                             x0 + w * 0.78f, y0 + h * 0.74f,
                             x0 + w * 0.94f, y0 + h * 0.68f);

    streamHighlightPath.clear();
    streamHighlightPath.startNewSubPath(x0 + w * 0.20f, y0 + h * 0.68f);
    streamHighlightPath.cubicTo(x0 + w * 0.34f, y0 + h * 0.79f,
                                x0 + w * 0.56f, y0 + h * 0.87f,
                                x0 + w * 0.76f, y0 + h * 0.77f);

    // Lower moss bank framing bottom controls
    mossBankPath.clear();
    mossBankPath.startNewSubPath(x0, y0 + h * 0.84f);
    mossBankPath.cubicTo(x0 + w * 0.25f, y0 + h * 0.77f,
                         x0 + w * 0.52f, y0 + h * 0.91f,
                         x0 + w * 0.78f, y0 + h * 0.82f);
    mossBankPath.lineTo(x0 + w, y0 + h * 0.85f);
    mossBankPath.lineTo(x0 + w, y0 + h);
    mossBankPath.lineTo(x0, y0 + h);
    mossBankPath.closeSubPath();
}

void SrvDriveAudioProcessorEditor::drawSakuraBlossom(
    juce::Graphics& g, float cx, float cy, float radius, float rotationRad, float alpha) const
{
    g.saveState();
    g.addTransform(juce::AffineTransform::rotation(rotationRad, cx, cy));

    for (int p = 0; p < 5; ++p)
    {
        const float angle = p * juce::MathConstants<float>::twoPi / 5.0f;
        juce::Path petal;
        petal.addEllipse(-radius * 0.34f, -radius * 0.95f, radius * 0.68f, radius * 0.82f);
        petal.applyTransform(juce::AffineTransform::rotation(angle).translated(cx, cy));

        g.setColour(juce::Colour(0xfff4acb7).withAlpha(alpha));
        g.fillPath(petal);
    }

    g.setColour(juce::Colour(0xffffd166).withAlpha(std::min(1.0f, alpha * 1.15f)));
    g.fillEllipse(cx - radius * 0.16f, cy - radius * 0.16f, radius * 0.32f, radius * 0.32f);

    g.restoreState();
}

void SrvDriveAudioProcessorEditor::paint(juce::Graphics& g)
{
    auto full = getLocalBounds().toFloat();
    auto frame = full.reduced(8.0f);

    // Dawn / misty mountain sky gradient
    juce::ColourGradient skyGrad(juce::Colour(0xff172a2e), frame.getX(), frame.getY(),
                               juce::Colour(0xff38514e), frame.getX(), frame.getBottom(), false);
    skyGrad.addColour(0.45, juce::Colour(0xff253f40));
    g.setGradientFill(skyGrad);
    g.fillRoundedRectangle(frame, 14.0f);

    // Soft warm sun/moon disc in misty upper sky
    const float sunX = frame.getX() + frame.getWidth() * 0.78f;
    const float sunY = frame.getY() + frame.getHeight() * 0.20f;
    g.setColour(juce::Colour(0x33fff1d0));
    g.fillEllipse(sunX - 44.0f, sunY - 44.0f, 88.0f, 88.0f);
    g.setColour(juce::Colour(0x88fff1d0));
    g.fillEllipse(sunX - 24.0f, sunY - 24.0f, 48.0f, 48.0f);

    // Mountain & forest layers
    g.setColour(juce::Colour(0x66345456));
    g.fillPath(farMountainsPath);

    g.setColour(juce::Colour(0x88244242));
    g.fillPath(midMountainsPath);

    g.setColour(juce::Colour(0xbb18302c));
    g.fillPath(forestRidgePath);

    // Winding stream ribbon
    g.setColour(juce::Colour(0x7776b5b8));
    g.strokePath(streamRibbonPath, juce::PathStrokeType(16.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(juce::Colour(0x99d8f3dc));
    g.strokePath(streamHighlightPath, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Mossy foreground bank
    g.setColour(juce::Colour(0xaa122620));
    g.fillPath(mossBankPath);

    // Translucent dark-jade control panel so knobs and labels stay crisp over scenery
    auto controlBacking = frame.reduced(10.0f);
    controlBacking.removeFromTop(44.0f);
    g.setColour(juce::Colour(0x8c0e1c1b));
    g.fillRoundedRectangle(controlBacking, 10.0f);
    g.setColour(juce::Colour(0x44d8f3dc));
    g.drawRoundedRectangle(controlBacking, 10.0f, 1.0f);

    // Decorative cherry blossoms & drifting petals
    drawSakuraBlossom(g, frame.getX() + 34.0f, frame.getY() + 30.0f, 11.0f, 0.25f, 0.72f);
    drawSakuraBlossom(g, frame.getX() + 56.0f, frame.getY() + 44.0f, 7.5f, 0.90f, 0.55f);
    drawSakuraBlossom(g, frame.getX() + frame.getWidth() * 0.52f, frame.getY() + 22.0f, 6.5f, 0.40f, 0.45f);
    drawSakuraBlossom(g, frame.getRight() - 42.0f, frame.getBottom() - 28.0f, 9.0f, 1.10f, 0.50f);

    // Outer border
    g.setColour(juce::Colour(0x99b8d8be));
    g.drawRoundedRectangle(frame, 14.0f, 1.4f);

    // Title
    g.setColour(juce::Colour(0xfff4efe6));
    g.setFont(juce::FontOptions(19.0f, juce::Font::bold));
    g.drawText("SRV DRIVE  |  ZEN GARDEN", static_cast<int>(frame.getX()) + 68,
               static_cast<int>(frame.getY()) + 12, 260, 28, juce::Justification::centredLeft);
}

void SrvDriveAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds().toFloat().reduced(8.0f);
    rebuildSceneryPaths(bounds);

    auto area = getLocalBounds().reduced(22);

    auto headerRow = area.removeFromTop(36);
    auto selectorsArea = headerRow.removeFromRight(365);

    auto devCol = selectorsArea.removeFromLeft(178);
    deviceLabel.setBounds(devCol.removeFromTop(13));
    deviceBox.setBounds(devCol);

    selectorsArea.removeFromLeft(9);

    auto topCol = selectorsArea;
    topologyLabel.setBounds(topCol.removeFromTop(13));
    topologyBox.setBounds(topCol);

    area.removeFromTop(12);

    const int rowHeight = area.getHeight() / 2;
    auto topRow = area.removeFromTop(rowHeight);
    auto bottomRow = area;

    const int topCols = 4;
    const int topColWidth = topRow.getWidth() / topCols;
    for (int i = 0; i < topCols; ++i)
    {
        auto cell = topRow.removeFromLeft(topColWidth).reduced(6);
        knobs[i].label.setBounds(cell.removeFromTop(19));
        knobs[i].slider.setBounds(cell);
    }

    const int botCols = 5;
    const int botColWidth = bottomRow.getWidth() / botCols;
    for (int i = 0; i < botCols; ++i)
    {
        auto cell = bottomRow.removeFromLeft(botColWidth).reduced(4);
        auto& slot = knobs[topCols + i];
        slot.label.setBounds(cell.removeFromTop(19));
        slot.slider.setBounds(cell);
    }
}
