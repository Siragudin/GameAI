#pragma once
#include "Npc.h"

#define MOVE_SPEED 100.0f
#define TURN_SPEED 3.5f
#define NPC_RADIUS 12.0f
#define NPC_CLEARANCE 8.0f

void Movement_SetMode(GameAI_NpcData* npc, int mode);
void Movement_Update(GameAI_NpcData* npc, float dt);