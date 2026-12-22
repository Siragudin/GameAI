#pragma once
#include "Npc.h"

float Fear_GetWeight(const GameAI_NpcData* npc, const GameAI_NpcData* wolf);
int   Fear_GetTarget(const GameAI_NpcData* npc, const GameAI_NpcData* wolf,
    float* outX, float* outY);
void  Fear_Update(GameAI_NpcData* npc, const GameAI_NpcData* wolf, float dt);