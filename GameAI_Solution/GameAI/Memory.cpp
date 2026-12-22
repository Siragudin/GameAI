#include "Memory.h"
#include "World.h"

void Memory_Init(GameAI_NpcData* npc) {
    int total = World_GetMemCols() * World_GetMemRows();
    for (int k = 0; k < total; k++) {
        npc->cellType[k] = GAMEAI_CELL_UNKNOWN;
        npc->cellFresh[k] = 0.0f;
    }
    Memory_InitObjects(npc);
}

void Memory_UpdateFade(GameAI_NpcData* npc, float dt) {
    int total = World_GetMemCols() * World_GetMemRows();
    float fade = dt / MEMORY_FADE_SECONDS;
    for (int k = 0; k < total; k++) {
        if (npc->cellType[k] != GAMEAI_CELL_UNKNOWN && npc->cellFresh[k] > 0.0f) {
            npc->cellFresh[k] -= fade;
            if (npc->cellFresh[k] < 0.0f) npc->cellFresh[k] = 0.0f;
        }
    }
}

void Memory_SetCell(GameAI_NpcData* npc, int col, int row, int type) {
    int cols = World_GetMemCols();
    int rows = World_GetMemRows();
    if (col < 0 || col >= cols || row < 0 || row >= rows) return;
    int idx = World_CellIndex(col, row);
    npc->cellType[idx] = (unsigned char)type;
    npc->cellFresh[idx] = 1.0f;
}

int Memory_GetCell(const GameAI_NpcData* npc, int col, int row, GameAI_CellInfo* outCell) {
    int cols = World_GetMemCols();
    int rows = World_GetMemRows();
    if (!outCell) return 0;
    if (col < 0 || col >= cols || row < 0 || row >= rows) return 0;
    int idx = World_CellIndex(col, row);
    outCell->type = npc->cellType[idx];
    outCell->freshness = npc->cellFresh[idx];
    return 1;
}

int Memory_IsCellInteresting(const GameAI_NpcData* npc, int col, int row) {
    int cols = World_GetMemCols();
    int rows = World_GetMemRows();
    if (col < 0 || col >= cols || row < 0 || row >= rows) return 0;
    int idx = World_CellIndex(col, row);
    if (npc->cellType[idx] == GAMEAI_CELL_WALL) return 0;
    if (npc->cellType[idx] == GAMEAI_CELL_UNKNOWN) return 1;
    if (npc->cellFresh[idx] < MEMORY_LOW_THRESHOLD) return 1;
    return 0;
}

int Memory_CountInteresting(const GameAI_NpcData* npc) {
    int cols = World_GetMemCols();
    int rows = World_GetMemRows();
    int count = 0;
    for (int row = 0; row < rows; row++) {
        for (int col = 0; col < cols; col++) {
            if (Memory_IsCellInteresting(npc, col, row)) count++;
        }
    }
    return count;
}

void Memory_InitObjects(GameAI_NpcData* npc) {
    for (int i = 0; i < GAMEAI_OBJECT_MEMORY_MAX; i++) {
        npc->objMem[i].type = OBJ_NONE;
        npc->objMem[i].x = 0.0f;
        npc->objMem[i].y = 0.0f;
        npc->objMem[i].radius = 0.0f;
        npc->objMem[i].known = 0;
    }
}

void Memory_RememberObject(GameAI_NpcData* npc, const GameAI_Object* obj) {
    if (!obj) return;
    // Ищем существующий слот того же типа
    for (int i = 0; i < GAMEAI_OBJECT_MEMORY_MAX; i++) {
        if (npc->objMem[i].type == obj->type) {
            npc->objMem[i].x = obj->x;
            npc->objMem[i].y = obj->y;
            npc->objMem[i].radius = obj->radius;
            npc->objMem[i].known = 1;
            return;
        }
    }
    // Ищем свободный слот
    for (int i = 0; i < GAMEAI_OBJECT_MEMORY_MAX; i++) {
        if (npc->objMem[i].type == OBJ_NONE || !npc->objMem[i].known) {
            npc->objMem[i].type = obj->type;
            npc->objMem[i].x = obj->x;
            npc->objMem[i].y = obj->y;
            npc->objMem[i].radius = obj->radius;
            npc->objMem[i].known = 1;
            return;
        }
    }
}

int Memory_FindKnownObject(const GameAI_NpcData* npc, int type, GameAI_ObjectMemory* outMem) {
    for (int i = 0; i < GAMEAI_OBJECT_MEMORY_MAX; i++) {
        if (npc->objMem[i].known && npc->objMem[i].type == type) {
            if (outMem) *outMem = npc->objMem[i];
            return 1;
        }
    }
    return 0;
}