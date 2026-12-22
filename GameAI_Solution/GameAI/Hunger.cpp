#include "Hunger.h"
#include "Memory.h"
#include <math.h>

#define HUNGER_BASE_COEFF 1.000f
#define HUNGER_DECAY_RATE 0.001667f   // полное падение за ~600 сек (10 мин)
#define HUNGER_CONTACT_RADIUS 20.0f

static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

void Hunger_Update(GameAI_NpcData* npc, float dt) {
    npc->satiety -= HUNGER_DECAY_RATE * dt;
    npc->satiety = clampf(npc->satiety, -1.0f, 1.0f);
}

float Hunger_GetWeight(const GameAI_NpcData* npc) {
    float deficit = (1.0f - npc->satiety) * 0.5f;
    deficit = clampf(deficit, 0.0f, 1.0f);
    float mult = 1.0f;
    if (npc->satiety <= -0.95f) mult = 2.5f;
    return deficit * HUNGER_BASE_COEFF * mult + npc->aiImpulse[1];
}

int Hunger_GetTarget(const GameAI_NpcData* npc, float* outX, float* outY) {
    GameAI_ObjectMemory mem;
    if (Memory_FindKnownObject(npc, OBJ_FOOD, &mem)) {
        if (outX) *outX = mem.x;
        if (outY) *outY = mem.y;
        return 1;
    }
    return 0;
}

void Hunger_OnContactFood(GameAI_NpcData* npc) {
    npc->satiety = 0.4f;
}