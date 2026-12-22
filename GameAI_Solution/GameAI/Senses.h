#pragma once
#include "Npc.h"

#define FOV_ANGLE_DEG_HUMAN 120.0f
#define FOV_RANGE_HUMAN 120.0f
#define FOV_ANGLE_DEG_WOLF 60.0f
#define FOV_RANGE_WOLF 90.0f

void Senses_UpdateVision(GameAI_NpcData* npc);
int  Senses_InFov(const GameAI_NpcData* npc, float px, float py);
void Senses_GetFovParams(int role, float* outAngleRad, float* outRange);