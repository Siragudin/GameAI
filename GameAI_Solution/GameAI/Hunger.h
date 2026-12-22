#pragma once
#pragma once
#include "Npc.h"

float Hunger_GetWeight(const GameAI_NpcData* npc);
int   Hunger_GetTarget(const GameAI_NpcData* npc, float* outX, float* outY);
void  Hunger_Update(GameAI_NpcData* npc, float dt);
void  Hunger_OnContactFood(GameAI_NpcData* npc);