#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class TollLookAndFeel : public juce::LookAndFeel_V4
{
public:
    TollLookAndFeel();

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider& slider) override;

    void drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox& box) override;

    void drawPopupMenuBackground (juce::Graphics& g, int width, int height) override;
    void drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area,
                            bool isSeparator, bool isActive, bool isHighlighted,
                            bool isTicked, bool hasSubMenu, const juce::String& text,
                            const juce::String& shortcutKeyText, const juce::Drawable* icon,
                            const juce::Colour* textColour) override;

    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Label* createSliderTextBox (juce::Slider&) override;

    static juce::Colour obsidian()    { return juce::Colour (0xff0b0b0d); }
    static juce::Colour faceplate()   { return juce::Colour (0xff141518); }
    static juce::Colour panel()       { return juce::Colour (0xff1b1c20); }
    static juce::Colour pewter()      { return juce::Colour (0xff8d8982); }
    static juce::Colour silver()      { return juce::Colour (0xffc9c4ba); }
    static juce::Colour warmSilver()  { return juce::Colour (0xffddd6c8); }
    static juce::Colour ink()         { return juce::Colour (0xffece7de); }
    static juce::Colour mute()        { return juce::Colour (0xff9a948a); }
};
