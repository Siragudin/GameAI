#include "Senses.h"
#include "World.h"
#include "Memory.h"
#include <math.h>

int Senses_InFov(const GameAI_NpcData* npc, float px, float py) {
    float fovAngle = (npc->role == ROLE_WOLF) ? FOV_ANGLE_DEG_WOLF : FOV_ANGLE_DEG_HUMAN;
    float fovRange = (npc->role == ROLE_WOLF) ? FOV_RANGE_WOLF : FOV_RANGE_HUMAN;

    float dx = px - npc->x;
    float dy = py - npc->y;
    float dist = sqrtf(dx * dx + dy * dy);
    if (dist > fovRange || dist < 1e-3f) return 0;

    float ang = atan2f(dy, dx);
    float diff = ang - npc->angle;
    while (diff > 3.14159265f) diff -= 6.2831853f;
    while (diff < -3.14159265f) diff += 6.2831853f;

    float half = (fovAngle * 3.14159265f / 180.0f) * 0.5f;
    return (fabsf(diff) <= half);
}

void Senses_UpdateVision(GameAI_NpcData* npc) {
    int cols = World_GetMemCols();
    int rows = World_GetMemRows();

    for (int row = 0; row < rows; row++) {
        for (int col = 0; col < cols; col++) {
            float wx, wy;
            World_CellToWorldCenter(col, row, &wx, &wy);
            if (!Senses_InFov(npc, wx, wy)) continue;
            if (!World_IsLineFree(npc->x, npc->y, wx, wy)) continue;

            int free = World_IsPointFree(wx, wy);
            Memory_SetCell(npc, col, row, free ? GAMEAI_CELL_FREE : GAMEAI_CELL_WALL);
        }
    }

    int objCount = World_GetObjectCount();
    for (int i = 0; i < objCount; i++) {
        GameAI_Object obj;
        World_GetObject(i, &obj);
        if (!Senses_InFov(npc, obj.x, obj.y)) continue;
        if (!World_IsLineFree(npc->x, npc->y, obj.x, obj.y)) continue;
        Memory_RememberObject(npc, &obj);
    }
}

void Senses_GetFovParams(int role, float* outAngleRad, float* outRange) {
    float ang = (role == ROLE_WOLF) ? FOV_ANGLE_DEG_WOLF : FOV_ANGLE_DEG_HUMAN;
    float rng = (role == ROLE_WOLF) ? FOV_RANGE_WOLF : FOV_RANGE_HUMAN;
    if (outAngleRad) *outAngleRad = ang * 3.14159265f / 180.0f;
    if (outRange) *outRange = rng;
}