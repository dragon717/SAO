#pragma once
#include <cstdint>
#include <array>
#include <vector>
#include "InkPlan.h"
#if SAO_SPATIAL_UI
#include "GlassStatus.h"
#include <cstdio>
#endif
namespace ain::plants {struct Placements;}
namespace ain::play {
struct Packet { int type; uint64_t id; int phase; std::array<float,48> values; };
#if AINCRAD_VISIONOS
void paintHint(int message,std::vector<uint8_t>& dest);
std::FILE* regionBundle();
bool avatarReady();
void playerHandsVisible(bool visible);
bool readPlantSites(ain::plants::Placements& sites);
bool readCharacter(const char* name,std::vector<uint8_t>& bytes);
bool voiceOptIn();
SpatialSettings loadSpatialSettings(bool development);
void saveSpatialSettings(const SpatialSettings& settings);
void speakSpells(bool enabled);
#endif
#if SAO_SPATIAL_UI
void paintStatus(const ain::display::GlassStatus& status,bool handPane,std::vector<uint8_t>& dest);
#endif
bool systemReducesMotion();
void beginNative();
void endNative();
void listenNative(bool listening);
void pollNative(std::vector<Packet>& messages);
void paintPanel(const Interface& ui,const Session& s,int width,int height,std::vector<uint8_t>& dest,std::vector<uint8_t>* letters=nullptr,InkArea area={});
}
