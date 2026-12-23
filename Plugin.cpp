#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "Tune.h"
#include "Comp.h"
#include "Look.h"
void startDictation();
void speak(const wchar_t*);
void stopVoice();
using APVTS = juce::AudioProcessorValueTreeState;

struct Info { const char* id; const char* name; float lo, hi, def; };
static const Info info[] = {
 {"hp","Low cut Hz",40,400,100}, {"mud","Mud dB",-12,6,-3}, {"pres","Presence dB",-6,12,3},
 {"air","Air dB",-6,12,3}, {"comp","Comp threshold",-40,0,-20}, {"drive","Drive dB",0,30,6},
 {"delay","Delay mix",0,0.6f,0.1f}, {"verb","Reverb mix",0,0.8f,0.15f}, {"out","Output dB",-24,6,-4},
 {"speed","Retune ms",0,200,10}, {"tune","Autotune amount",0,1,1},
 {"ratio","Comp ratio",1,20,4}, {"atk","Comp attack ms",0.1f,50,3}, {"rel","Comp release ms",20,500,80},
 {"makeup","Comp makeup dB",0,18,3},
 {"low","EQ body dB",-12,12,0}, {"midf","EQ mid Hz",200,8000,2500}, {"midg","EQ mid dB",-12,12,0},
 {"midq","EQ mid width (Q)",0.3f,8,2}, {"lpf","EQ high cut Hz",3000,20000,20000},
 {"dtime","Delay ms",50,600,220}, {"dfb","Delay feedback",0,0.8f,0.3f}};
constexpr int N = 22;

// Order: hp, mud, pres, air, comp, drive, delay, verb, out
struct Preset { const char* name; float v[N]; };
static const Preset presets[] = {
 {"nettspend",  {149,-4, 6, 4,-28,16,.20f,.45f,-7,0,1,8,1,60,4}},
 {"osamason",   {180,-5, 7, 5,-30,20,.08f,.08f,-9,0,1,10,0.5,50,5}},
 {"che",        {140,-3, 8, 3,-30,22,.12f,.10f,-10,0,1,10,0.5,50,5}},
 {"slayr",      {170,-4, 4, 8,-26,10,.22f,.30f,-6,8,1,6,2,80,4}},
 {"jaydes",     {120,-2, 2, 4,-22, 7,.20f,.38f,-4,25,1,4,8,150,3}},
 {"daikarii",   {190,-5, 5, 7,-27,12,.25f,.22f,-6,0,1,8,1,70,4}},
 {"slimegetem", {110,-2, 5, 2,-26,14,.10f,.14f,-7,5,1,6,3,70,4}},
 {"noid4l",     {220,-6, 6, 6,-29,18,.18f,.26f,-9,0,1,8,1,60,5}},
 {"jaeychino",  {150,-4, 3, 6,-24, 8,.28f,.28f,-5,20,1,4,5,120,3}},
 {"jody boof",  {130,-3, 4, 3,-25,12,.14f,.16f,-6,30,1,5,5,90,3}},
 {"prettifuns", {200,-4, 3, 9,-25, 8,.24f,.34f,-5,5,1,5,3,110,3}}};

static APVTS::ParameterLayout layout() {
  APVTS::ParameterLayout l;
  for (auto& i : info) l.add(std::make_unique<juce::AudioParameterFloat>(
      juce::ParameterID{i.id,1}, i.name, i.lo, i.hi, i.def));
  l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"key",1}, "Key",
      juce::StringArray{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"}, 0));
  l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"scale",1}, "Scale",
      juce::StringArray{"Major","Minor","Chromatic"}, 2));
  return l;
}

class Vox : public juce::AudioProcessor {
public:
  APVTS state{*this, nullptr, "S", layout()};
  Vox() : AudioProcessor(BusesProperties()
      .withInput("In", juce::AudioChannelSet::stereo()).withOutput("Out", juce::AudioChannelSet::stereo())) {}

  float get(int i) { return state.getRawParameterValue(info[i].id)->load(); }
  void set(int i, float v) {
    auto* p = state.getParameter(info[i].id);
    p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(info[i].lo, info[i].hi, v)));
  }
  int last = -1;
  static juce::File saved(int n) {
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("UGVox").getChildFile(juce::String(presets[n].name) + ".txt");
  }
  bool save() {
    if (last < 0) return false;
    juce::StringArray v;
    for (int i = 0; i < N; ++i) v.add(juce::String(get(i)));
    auto f = saved(last);
    return f.getParentDirectory().createDirectory().wasOk() && f.replaceWithText(v.joinIntoString(" "));
  }
  void load(int n) { for (int i = 0; i < N; ++i) set(i, i < 15 ? presets[n].v[i] : info[i].def);
    if (n == 0) { set(20, 309); set(21, 0.51f); }  // nettspend: published delay figures
    last = n;
    auto v = juce::StringArray::fromTokens(saved(n).loadFileAsString(), " ", "");
    if (v.size() == N) for (int i = 0; i < N; ++i) set(i, v[i].getFloatValue());
  }

  juce::String describe(const juce::String& text) {
    auto t = " " + text.toLowerCase().retainCharacters("abcdefghijklmnopqrstuvwxyz0123456789# ") + " ";
    auto has = [&](const char* w) { return t.contains(" " + juce::String(w) + " "); };
    juce::StringArray did;
    for (int n = 0; n < (int) std::size(presets); ++n)
      if (has(presets[n].name) || has(juce::String(presets[n].name).removeCharacters(" ").toRawUTF8())) {
        load(n); did.add(presets[n].name); break;
      }
    auto choose = [&](const char* id, int v) {
      auto* p = state.getParameter(id); p->setValueNotifyingHost(p->convertTo0to1((float) v)); };
    static const char* notes[] = {"c","c#","d","d#","e","f","f#","g","g#","a","a#","b"};
    auto k = t.replace(" sharp ", "# ");
    for (int n = 0; n < 12; ++n) for (int m = 0; m < 2; ++m)
      if (k.contains(" " + juce::String(notes[n]) + (m ? " minor " : " major "))) {
        choose("key", n); choose("scale", m); did.add(juce::String(notes[n]) + (m ? " minor" : " major"));
      }
    if (has("hard tune")) { set(9,0); set(10,1); did.add("hard tune"); }
    if (has("natural")) { set(9,60); set(10,0.7f); did.add("natural tune"); }
    if (has("no autotune")) { set(10,0); did.add("autotune off"); }
    struct Word { const char* w; int i; float d; };
    static const Word words[] = {
      {"bright",3,4}, {"crispy",2,3}, {"dark",3,-6}, {"warm",1,3}, {"thin",0,80},
      {"distorted",5,8}, {"blown",5,12}, {"aggressive",5,6}, {"clean",5,-10},
      {"reverb",7,.15f}, {"spacey",7,.25f}, {"echo",6,.15f}, {"delay",6,.15f},
      {"compressed",4,-6}, {"squashed",11,6}, {"punchy",12,12}, {"body",15,3}, {"harsh",17,4}, {"muffled",19,-12000}, {"loud",8,3}, {"quiet",8,-4}};
    for (auto& w : words) if (has(w.w)) {
      bool less = t.contains(" less " + juce::String(w.w) + " ") || t.contains(" no " + juce::String(w.w) + " ");
      set(w.i, get(w.i) + (less ? -w.d : w.d));
      did.add((less ? "less " : "") + juce::String(w.w));
    }
    if (has("dry")) { set(6,0); set(7,0); did.add("dry"); }
    return did.isEmpty() ? "No match. Try: che, more reverb, less distorted" : "Applied: " + did.joinIntoString(", ");
  }

  using Filter = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>>;
  Filter hp, mud, pres, air, low, mid, lp;
  Comp comp;
  juce::dsp::DelayLine<float> line{384000};
  juce::dsp::Reverb verb;
  double sr = 44100;
  Tune tuner;
  std::atomic<float> meter{0};

  void prepareToPlay(double rate, int block) override {
    sr = rate; tuner.prepare(rate);
    juce::dsp::ProcessSpec s{rate, (juce::uint32) block, 2};
    hp.prepare(s); mud.prepare(s); pres.prepare(s); air.prepare(s);
    low.prepare(s); mid.prepare(s); lp.prepare(s);
    line.prepare(s); verb.prepare(s);
    comp.prepare(rate);
  }
  void processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer&) override {
    juce::ScopedNoDenormals nd;
    using C = juce::dsp::IIR::ArrayCoefficients<float>;
    auto g = [](float db) { return juce::Decibels::decibelsToGain(db); };
    *hp.state = C::makeHighPass(sr, get(0));
    *mud.state = C::makePeakFilter(sr, 350, 1.0f, g(get(1)));
    *pres.state = C::makePeakFilter(sr, 3500, 0.8f, g(get(2)));
    *air.state = C::makeHighShelf(sr, 10000, 0.7f, g(get(3)));
    int key = (int) *state.getRawParameterValue("key"), scale = (int) *state.getRawParameterValue("scale");
    for (int i = 0; i < b.getNumSamples(); ++i) {
      float y = tuner.process(b.getSample(0, i), key, scale, get(9), get(10));
      for (int ch = 0; ch < b.getNumChannels(); ++ch) b.setSample(ch, i, y);
    }
    *low.state = C::makeLowShelf(sr, 180, 0.7f, g(get(15)));
    *mid.state = C::makePeakFilter(sr, get(16), get(18), g(get(17)));
    *lp.state = C::makeLowPass(sr, juce::jmin(get(19), (float) sr * 0.45f));
    juce::dsp::AudioBlock<float> block(b);
    juce::dsp::ProcessContextReplacing<float> ctx(block);
    hp.process(ctx); mud.process(ctx); pres.process(ctx); air.process(ctx);
    low.process(ctx); mid.process(ctx); lp.process(ctx);
    for (int i = 0; i < b.getNumSamples(); ++i) {
      float peak = 0;
      for (int ch = 0; ch < b.getNumChannels(); ++ch) peak = juce::jmax(peak, std::abs(b.getSample(ch, i)));
      float cg = comp.gain(peak, get(4), get(11), get(12), get(13), get(14));
      for (int ch = 0; ch < b.getNumChannels(); ++ch) b.setSample(ch, i, b.getSample(ch, i) * cg);
    }
    meter.store(comp.reduction);
    float drive = g(get(5)), norm = 0.7f / std::tanh(juce::jmax(1.0f, drive) * 0.7f);
    float mix = get(6);
    line.setDelay((float) (sr * get(20) / 1000));
    for (int ch = 0; ch < b.getNumChannels(); ++ch) {
      auto* d = b.getWritePointer(ch);
      for (int i = 0; i < b.getNumSamples(); ++i) {
        float x = std::tanh(d[i] * drive) * norm;
        float echo = line.popSample(ch);
        line.pushSample(ch, x + echo * get(21));
        d[i] = x + echo * mix;
      }
    }
    juce::dsp::Reverb::Parameters r;
    r.roomSize = 0.6f; r.dryLevel = 0.5f; r.wetLevel = get(7) * 0.5f;
    verb.setParameters(r); verb.process(ctx);
    b.applyGain(g(get(8)));
  }

  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }
  const juce::String getName() const override { return "UG Vox"; }
  bool acceptsMidi() const override { return false; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 3; }
  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int, const juce::String&) override {}
  void releaseResources() override {}
  void getStateInformation(juce::MemoryBlock& m) override {
    if (auto xml = state.copyState().createXml()) copyXmlToBinary(*xml, m);
  }
  void setStateInformation(const void* data, int size) override {
    if (auto xml = getXmlFromBinary(data, size)) state.replaceState(juce::ValueTree::fromXml(*xml));
  }
};

class Editor : public juce::AudioProcessorEditor, private juce::Timer {
  GameLook look; Vox& vox; juce::Label gr;
  juce::Rectangle<int> sprite, side; juce::String heard; int quiet = 0, talking = 0; bool listening = false;
  void say(const juce::String& line) {
    status.setText(line, juce::dontSendNotification);
    speak(line.toWideCharPointer()); talking = juce::jmin(120, line.length() * 2);
  }
  void timerCallback() override { gr.setText("Compressing: -" + juce::String(vox.meter.load(), 1) + " dB", juce::dontSendNotification); repaint(curve);
    if (talking > 0) { --talking; repaint(sprite); }
    if (listening) {  // send the spoken words after a short pause
      auto now = input.getText();
      if (now != heard) { heard = now; quiet = 0; }
      else if (now.isNotEmpty() && ++quiet > 30) { listening = false; go.triggerClick(); }
    }
  }
  juce::Rectangle<int> curve;
  juce::ComboBox box, keyBox, scaleBox;
  std::unique_ptr<APVTS::ComboBoxAttachment> keyLink, scaleLink; juce::TextEditor input; juce::TextButton go{"Make preset"}, keep{"Save to artist"}; juce::Label status;
  juce::Slider sliders[N]; juce::Label names[N];
  std::unique_ptr<APVTS::SliderAttachment> links[N];
public:
  Editor(Vox& v) : AudioProcessorEditor(v), vox(v) {
    setLookAndFeel(&look); addAndMakeVisible(gr); startTimerHz(20);
    for (int n = 0; n < (int) std::size(presets); ++n) box.addItem(presets[n].name, n + 1);
    box.setTextWhenNothingSelected("Pick an artist preset");
    box.onChange = [this, &v] { if (box.getSelectedId() > 0) v.load(box.getSelectedId() - 1); };
    input.setTextToShowWhenEmpty("Type here, or click and press Win+H to talk", juce::Colours::grey);
    go.onClick = [this, &v] { listening = false; say(v.describe(input.getText())); };
    keep.onClick = [this, &v] {
      say(v.save() ? juce::String("Saved for ") + presets[v.last].name : juce::String("Pick an artist first.")); };
    status.setText("KADE: click me, then talk.", juce::dontSendNotification);
    status.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(keep);
    input.onReturnKey = [this] { go.triggerClick(); };
    for (auto* c : std::initializer_list<juce::Component*>{&box, &input, &go, &status}) addAndMakeVisible(c);
    for (int i = 0; i < N; ++i) {
      names[i].setText(info[i].name, juce::dontSendNotification);
      addAndMakeVisible(names[i]); addAndMakeVisible(sliders[i]);
      links[i] = std::make_unique<APVTS::SliderAttachment>(v.state, info[i].id, sliders[i]);
    }
    keyBox.addItemList(v.state.getParameter("key")->getAllValueStrings(), 1);
    scaleBox.addItemList(v.state.getParameter("scale")->getAllValueStrings(), 1);
    keyLink = std::make_unique<APVTS::ComboBoxAttachment>(v.state, "key", keyBox);
    scaleLink = std::make_unique<APVTS::ComboBoxAttachment>(v.state, "scale", scaleBox);
    addAndMakeVisible(keyBox); addAndMakeVisible(scaleBox);
    setSize(994, 648);
  }
  ~Editor() override { stopTimer(); stopVoice(); setLookAndFeel(nullptr); }
  void mouseDown(const juce::MouseEvent& e) override {
    if (!sprite.contains(e.getPosition())) return;
    input.clear(); heard = {}; quiet = 0; listening = true; input.grabKeyboardFocus();
    status.setText("Listening...", juce::dontSendNotification);
    juce::Timer::callAfterDelay(150, [] { startDictation(); });
  }
  void paint(juce::Graphics& g) override {
    g.fillAll(look.ink);
    g.setColour(look.panel); g.fillRect(side);
    g.setColour(look.violet); g.drawRect(side, 3); g.drawRect(status.getBounds().expanded(2), 2);
    drawKade(g, sprite, talking % 6 > 2);
    g.setColour(look.neon); g.setFont(pixelFont(20));
    g.drawText("KADE", sprite.getX(), sprite.getBottom() + 4, sprite.getWidth(), 24, juce::Justification::centred);
    g.setColour(juce::Colour(0xff221d2e)); g.fillRect(curve);
    using C = juce::dsp::IIR::Coefficients<float>;
    auto gain = [](float db) { return juce::Decibels::decibelsToGain(db); };
    const double sr = vox.sr;
    C::Ptr bands[] = {
      C::makeHighPass(sr, vox.get(0)), C::makePeakFilter(sr, 350, 1.0f, gain(vox.get(1))),
      C::makePeakFilter(sr, 3500, 0.8f, gain(vox.get(2))), C::makeHighShelf(sr, 10000, 0.7f, gain(vox.get(3))),
      C::makeLowShelf(sr, 180, 0.7f, gain(vox.get(15))),
      C::makePeakFilter(sr, vox.get(16), vox.get(18), gain(vox.get(17))),
      C::makeLowPass(sr, juce::jmin(vox.get(19), (float) sr * 0.45f))};
    juce::Path path;
    for (int x = 0; x < curve.getWidth(); ++x) {
      double f = 20 * std::pow(1000.0, (double) x / curve.getWidth()), m = 1;
      for (auto& c : bands) m *= c->getMagnitudeForFrequency(juce::jmin(f, sr * 0.49), sr);
      float db = juce::jlimit(-24.0f, 24.0f, (float) juce::Decibels::gainToDecibels(m));
      float px = (float) (curve.getX() + x), py = curve.getCentreY() - db / 24 * curve.getHeight() / 2;
      if (x == 0) path.startNewSubPath(px, py); else path.lineTo(px, py);
    }
    g.setColour(juce::Colour(0xffb58cff)); g.strokePath(path, juce::PathStrokeType(2));
  }
  void resized() override {
    auto a = getLocalBounds().reduced(16);
    side = a.removeFromLeft(220); a.removeFromLeft(14);
    auto inner = side.reduced(12);
    sprite = inner.removeFromTop(196); inner.removeFromTop(36);
    status.setBounds(inner.removeFromTop(130));
    box.setBounds(a.removeFromTop(30)); a.removeFromTop(8);
    auto row = a.removeFromTop(30);
    go.setBounds(row.removeFromRight(110)); input.setBounds(row);
    auto line2 = a.removeFromTop(30);
    keep.setBounds(line2.removeFromRight(130).reduced(0, 3)); 
    auto keys = a.removeFromTop(30);
    keyBox.setBounds(keys.removeFromLeft(240)); scaleBox.setBounds(keys.removeFromRight(240));
    a.removeFromTop(8);
    curve = a.removeFromTop(130); a.removeFromTop(8);
    auto left = a.removeFromLeft(a.getWidth() / 2), right = a;
    for (int i = 0; i < N; ++i) {
      auto r = (i < 4 || i >= 15 || i == 9 || i == 10 ? left : right).removeFromTop(28);
      names[i].setBounds(r.removeFromLeft(130)); sliders[i].setBounds(r);
    }
    gr.setBounds(right.removeFromTop(26));
  }
};
juce::AudioProcessorEditor* Vox::createEditor() { return new Editor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Vox(); }
