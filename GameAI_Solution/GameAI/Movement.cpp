#include "Movement.h"
#include "World.h"
#include <math.h>

static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

void Movement_SetMode(GameAI_NpcData* npc, int mode) {
    npc->movementMode = mode;
}

void Movement_Update(GameAI_NpcData* npc, float dt) {
    int mode = npc->movementMode;
    float radius = NPC_RADIUS + NPC_CLEARANCE;

    if (mode == MOVE_IDLE) return;

    if (mode == MOVE_TURN_LEFT) {
        npc->angle -= TURN_SPEED * dt;
        return;
    }

    if (mode == MOVE_TURN_RIGHT) {
        npc->angle += TURN_SPEED * dt;
        return;
    }

    if (mode == MOVE_TURN_BACK) {
        float target = npc->angle + 3.14159265f;
        float diff = target - npc->angle;
        while (diff > 3.14159265f) diff -= 6.2831853f;
        while (diff < -3.14159265f) diff += 6.2831853f;
        npc->angle += clampf(diff, -TURN_SPEED * dt, TURN_SPEED * dt);
        return;
    }

    if (mode == MOVE_FORWARD || mode == MOVE_BYPASS) {
        float stepX = cosf(npc->angle) * MOVE_SPEED * dt;
        float stepY = sinf(npc->angle) * MOVE_SPEED * dt;

        float nx = npc->x + stepX;
        float ny = npc->y + stepY;

        if (World_IsNpcPositionFree(nx, ny, radius, npc->role)) {
            npc->x = nx;
            npc->y = ny;
        }
        else {
            float tx = npc->x + stepX;
            if (World_IsNpcPositionFree(tx, npc->y, radius, npc->role)) {
                npc->x = tx;
            }
            float ty = npc->y + stepY;
            if (World_IsNpcPositionFree(npc->x, ty, radius, npc->role)) {
                npc->y = ty;
            }
        }
    }
}