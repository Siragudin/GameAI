#pragma once
#include "Npc.h"

float Thirst_GetWeight(const GameAI_NpcData* npc);
int   Thirst_GetTarget(const GameAI_NpcData* npc, float* outX, float* outY);
void  Thirst_Update(GameAI_NpcData* npc, float dt);
void  Thirst_OnContactWater(GameAI_NpcData* npc);