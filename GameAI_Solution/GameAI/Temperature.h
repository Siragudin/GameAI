#pragma once
#include "Npc.h"

float Temperature_GetWeight(const GameAI_NpcData* npc);
int   Temperature_GetTarget(const GameAI_NpcData* npc, float* outX, float* outY);
void  Temperature_Update(GameAI_NpcData* npc, float dt);
