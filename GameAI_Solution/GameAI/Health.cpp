#include "Health.h"
#include <math.h>

static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

void Health_Update(GameAI_NpcData* npc, float dt) {
    int dying = 0;
    if (npc->satiety <= -0.95f) dying = 1;
    if (npc->thirst <= -0.95f) dying = 1;
    if (fabsf(npc->temperature) >= 0.95f) dying = 1;

    if (dying) {
        npc->health -= 0.02f * dt;
        if (npc->health < 0.0f) npc->health = 0.0f;
    }
    else {
        npc->health += 0.005f * dt;
        if (npc->health > 1.0f) npc->health = 1.0f;
    }
}

float Health_GetSituationMult(const GameAI_NpcData* npc) {
    if (npc->satiety <= -0.95f) return 2.5f;
    if (npc->thirst <= -0.95f) return 2.5f;
    if (fabsf(npc->temperature) >= 0.95f) return 2.5f;
    return 1.0f;
}