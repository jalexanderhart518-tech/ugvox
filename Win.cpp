// Windows-only helpers, kept apart from JUCE
#include <windows.h>
#include <sapi.h>
#include <string>
static ISpVoice* voice = nullptr;

void startDictation() {  // presses Win+H
  INPUT in[4] = {};
  const WORD keys[4] = {VK_LWIN, 'H', 'H', VK_LWIN};
  for (int i = 0; i < 4; ++i) { in[i].type = INPUT_KEYBOARD; in[i].ki.wVk = keys[i]; if (i > 1) in[i].ki.dwFlags = KEYEVENTF_KEYUP; }
  SendInput(4, in, sizeof(INPUT));
}
void speak(const wchar_t* text) {
  if (!voice) {
    CoInitialize(nullptr);
    if (FAILED(CoCreateInstance(CLSID_SpVoice, nullptr, CLSCTX_ALL, IID_ISpVoice, (void**) &voice))) return;
  }
  std::wstring xml = L"<pitch middle=\"-6\"><rate speed=\"-1\">" + std::wstring(text) + L"</rate></pitch>";
  voice->Speak(xml.c_str(), SPF_ASYNC | SPF_IS_XML | SPF_PURGEBEFORESPEAK, nullptr);
}
void stopVoice() { if (voice) { voice->Release(); voice = nullptr; } }
