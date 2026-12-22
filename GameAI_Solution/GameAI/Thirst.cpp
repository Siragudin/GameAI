#include "Thirst.h"
#include "Memory.h"
#include <math.h>

#define THIRST_BASE_COEFF 1.000f
#define THIRST_DECAY_RATE 0.002f      // полное падение за ~500 сек (~8.3 мин)
#define THIRST_CONTACT_RADIUS 20.0f

static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

void Thirst_Update(GameAI_NpcData* npc, float dt) {
    npc->thirst -= THIRST_DECAY_RATE * dt;
    npc->thirst = clampf(npc->thirst, -1.0f, 1.0f);
}

float Thirst_GetWeight(const GameAI_NpcData* npc) {
    float deficit = (1.0f - npc->thirst) * 0.5f;
    deficit = clampf(deficit, 0.0f, 1.0f);
    float mult = 1.0f;
    if (npc->thirst <= -0.95f) mult = 2.5f;
    return deficit * THIRST_BASE_COEFF * mult + npc->aiImpulse[2];
}

int Thirst_GetTarget(const GameAI_NpcData* npc, float* outX, float* outY) {
    GameAI_ObjectMemory mem;
    if (Memory_FindKnownObject(npc, OBJ_WATER, &mem)) {
        if (outX) *outX = mem.x;
        if (outY) *outY = mem.y;
        return 1;
    }
    return 0;
}

void Thirst_OnContactWater(GameAI_NpcData* npc) {
    npc->thirst = 0.4f;
}