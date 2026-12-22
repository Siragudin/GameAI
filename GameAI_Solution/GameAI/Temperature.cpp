#include "Temperature.h"
#include "Memory.h"
#include <math.h>

#define TEMP_BASE_COEFF 0.800f

static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

// Температура не меняется сама по себе — только от окружающей среды (извне, позже).
void Temperature_Update(GameAI_NpcData* npc, float dt) {
    (void)npc;
    (void)dt;
    // Ничего не делаем. Изменение temperature будет происходить из другого модуля.
}

float Temperature_GetWeight(const GameAI_NpcData* npc) {
    float deficit = fabsf(npc->temperature);
    deficit = clampf(deficit, 0.0f, 1.0f);
    float mult = 1.0f;
    if (fabsf(npc->temperature) >= 0.95f) mult = 2.5f;
    return deficit * TEMP_BASE_COEFF * mult + npc->aiImpulse[3];
}

int Temperature_GetTarget(const GameAI_NpcData* npc, float* outX, float* outY) {
    GameAI_ObjectMemory mem;
    if (Memory_FindKnownObject(npc, OBJ_HOME, &mem)) {
        if (outX) *outX = mem.x;
        if (outY) *outY = mem.y;
        return 1;
    }
    return 0;
}