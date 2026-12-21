#pragma once
#include <cstdint>
#include <array>
#include <vector>
#include "Interface.h"
#if AINCRAD_VISIONOS
#include "GlassStatus.h"
#include <cstdio>
#endif
namespace ain::play {
struct Packet { int type; uint64_t id; int phase; std::array<float,48> values; };
#if AINCRAD_VISIONOS
void paintHint(int message,std::vector<uint8_t>& dest);
std::FILE* regionBundle();
bool avatarReady();
bool readCharacter(const char* name,std::vector<uint8_t>& bytes);
bool voiceOptIn();
void speakSpells(bool enabled);
void paintStatus(const ain::display::GlassStatus& status,bool handPane,std::vector<uint8_t>& dest);
#endif
void beginNative();
void endNative();
void listenNative(bool listening);
void pollNative(std::vector<Packet>& messages);
void paintPanel(const Interface& ui,const Session& s,int width,int height,std::vector<uint8_t>& dest);
}
