#pragma once
// Retro game styling and the original character KADE
static juce::Font pixelFont(float size) {
  return juce::Font(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), size, juce::Font::bold));
}
struct GameLook : juce::LookAndFeel_V4 {
  const juce::Colour ink{0xff0e0b16}, panel{0xff1c1730}, neon{0xff4de8c2}, violet{0xff8f6bff};
  GameLook() {
    setColour(juce::Label::textColourId, juce::Colour(0xffe8e4ff));
    setColour(juce::ComboBox::backgroundColourId, panel);
    setColour(juce::ComboBox::outlineColourId, violet);
    setColour(juce::PopupMenu::backgroundColourId, panel);
    setColour(juce::TextEditor::backgroundColourId, panel);
    setColour(juce::TextEditor::outlineColourId, violet);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
  }
  juce::Font getLabelFont(juce::Label&) override { return pixelFont(13); }
  juce::Font getTextButtonFont(juce::TextButton&, int) override { return pixelFont(13); }
  juce::Font getComboBoxFont(juce::ComboBox&) override { return pixelFont(14); }
  void drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override {
    auto r = b.getLocalBounds();
    g.setColour(down ? neon.darker() : over ? violet.brighter() : violet); g.fillRect(r);
    g.setColour(ink); g.drawRect(r, 2);
  }
  // sliders drawn as segmented energy bars
  void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                        juce::Slider::SliderStyle, juce::Slider&) override {
    for (int px = x; px + 6 <= x + w; px += 8) {
      g.setColour(px < pos ? neon : panel);
      g.fillRect(px, y + h / 2 - 6, 6, 12);
    }
  }
};
static void drawKade(juce::Graphics& g, juce::Rectangle<int> area, bool mouthOpen) {
  // h hood, t headphones, s skin, v visor, d shadow, m mouth, j jacket, z zip
  static const char* rows[] = {
    "....hhhhhh....", "..hhhhhhhhhh..", ".hhhddddddhhh.", ".thddssssddht.", "tthdssssssdhtt",
    "tthvvvvvvvvhtt", "tthdssssssdhtt", ".thdssmmssdht.", "..hddssssddh..", "...hddddddh...",
    "..jjjjzzjjjj..", ".jjjjjzzjjjjj.", "jjjjjjzzjjjjjj", "jjjjjjzzjjjjjj"};
  int px = juce::jmin(area.getWidth() / 14, area.getHeight() / 14);
  for (int y = 0; y < 14; ++y)
    for (int x = 0; x < 14; ++x) {
      char c = rows[y][x];
      if (c == '.') continue;
      juce::uint32 col = c == 'h' ? 0xff5b3fa8 : c == 't' ? 0xff4de8c2 : c == 's' ? 0xffc98e6b : c == 'v' ? 0xffffd166
                       : c == 'd' ? 0xff2a1f4d : c == 'm' ? (mouthOpen ? 0xff3a1420 : 0xff9c5f4d) : c == 'z' ? 0xff4de8c2 : 0xff342763;
      g.setColour(juce::Colour(col));
      g.fillRect(area.getX() + x * px, area.getY() + y * px, px, px);
    }
}
