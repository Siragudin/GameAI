#pragma once
#include "Npc.h"

void  Curiosity_Update(GameAI_NpcData* npc, float dt);
float Curiosity_GetMagnetAngle(int index);
float Curiosity_GetMagnetStrength(const GameAI_NpcData* npc, int index);
float Curiosity_GetBestDirection(const GameAI_NpcData* npc);
float Curiosity_GetLevel(const GameAI_NpcData* npc);

// Вес мотива любопытства для дирижёра
float Curiosity_GetWeight(const GameAI_NpcData* npc);
int   Curiosity_GetTarget(const GameAI_NpcData* npc, float* outX, float* outY);
