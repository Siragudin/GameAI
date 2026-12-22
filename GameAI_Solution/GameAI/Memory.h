#pragma once
#include "Npc.h"

#define MEMORY_FADE_SECONDS 900.0f
#define MEMORY_LOW_THRESHOLD 0.2f

void Memory_Init(GameAI_NpcData* npc);
void Memory_UpdateFade(GameAI_NpcData* npc, float dt);
void Memory_SetCell(GameAI_NpcData* npc, int col, int row, int type);
int  Memory_GetCell(const GameAI_NpcData* npc, int col, int row, GameAI_CellInfo* outCell);
int  Memory_IsCellInteresting(const GameAI_NpcData* npc, int col, int row);
int  Memory_CountInteresting(const GameAI_NpcData* npc);

// --- Память объектов ---
void Memory_InitObjects(GameAI_NpcData* npc);
void Memory_RememberObject(GameAI_NpcData* npc, const GameAI_Object* obj);
int  Memory_FindKnownObject(const GameAI_NpcData* npc, int type, GameAI_ObjectMemory* outMem);