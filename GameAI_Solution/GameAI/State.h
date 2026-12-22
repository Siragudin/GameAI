#pragma once
#include "Npc.h"

void State_Update(GameAI_NpcData* npc, const GameAI_NpcData* human, const GameAI_NpcData* wolf, float dt);
void State_PickTarget(GameAI_NpcData* npc, const GameAI_NpcData* wolf);