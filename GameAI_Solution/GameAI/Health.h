#pragma once
#include "Npc.h"

// Обновить здоровье NPC и вернуть SituationMult для умирающей потребности
void Health_Update(GameAI_NpcData* npc, float dt);
float Health_GetSituationMult(const GameAI_NpcData* npc);
