#include "Fear.h"
#include "Memory.h"
#include "World.h"
#include <math.h>

#define FEAR_BASE_COEFF 1.200f
#define FEAR_WOLF_RADIUS 180.0f
#define FEAR_CALM_RATE 0.05f
#define FEAR_NEAR_RATE 0.5f

static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static int isInsideHome(const GameAI_NpcData* npc) {
    GameAI_ObjectMemory home;
    if (!Memory_FindKnownObject(npc, OBJ_HOME, &home)) return 0;
    float dx = npc->x - home.x;
    float dy = npc->y - home.y;
    float dist = sqrtf(dx * dx + dy * dy);
    return (dist <= home.radius) ? 1 : 0;
}

void Fear_Update(GameAI_NpcData* npc, const GameAI_NpcData* wolf, float dt) {
    if (isInsideHome(npc)) {
        npc->composure = 1.0f;
        return;
    }

    if (wolf) {
        float dx = wolf->x - npc->x;
        float dy = wolf->y - npc->y;
        float dist = sqrtf(dx * dx + dy * dy);
        if (dist < FEAR_WOLF_RADIUS) {
            float proximity = 1.0f - dist / FEAR_WOLF_RADIUS;
            npc->composure -= FEAR_NEAR_RATE * proximity * dt;
            npc->composure = clampf(npc->composure, -1.0f, 0.0f);
            return;
        }
    }

    npc->composure += (0.0f - npc->composure) * clampf(FEAR_CALM_RATE * dt, 0.0f, 1.0f);
}

float Fear_GetWeight(const GameAI_NpcData* npc, const GameAI_NpcData* wolf) {
    if (npc->role == ROLE_WOLF) return 0.0f;

    float fear = -npc->composure;
    if (isInsideHome(npc)) fear = 0.0f;

    fear = clampf(fear, 0.0f, 1.0f);
    float mult = 1.0f;
    if (wolf) {
        float dx = wolf->x - npc->x;
        float dy = wolf->y - npc->y;
        float dist = sqrtf(dx * dx + dy * dy);
        if (dist < 40.0f && !isInsideHome(npc)) mult = 2.5f;
    }
    return fear * FEAR_BASE_COEFF * mult + npc->aiImpulse[4];
}

int Fear_GetTarget(const GameAI_NpcData* npc, const GameAI_NpcData* wolf,
    float* outX, float* outY) {
    // Если дом уже найден в памяти — бежим к нему: внутри дома волк не достанет.
    GameAI_ObjectMemory home;
    if (Memory_FindKnownObject(npc, OBJ_HOME, &home)) {
        if (outX) *outX = home.x;
        if (outY) *outY = home.y;
        return 1;
    }

    if (!wolf) return 0;

    // Дом ещё не известен — ищем физически проходимую клетку карты,
    // максимально удалённую от волка (с тем же радиусом корпуса 20 px,
    // что и при движении, чтобы не выбирать точку у стены/угла).
    int cols = World_GetMemCols();
    int rows = World_GetMemRows();
    if (cols <= 0 || rows <= 0) return 0;

    int bestCol = -1;
    int bestRow = -1;
    float bestDistSq = -1.0f;

    for (int row = 0; row < rows; row++) {
        for (int col = 0; col < cols; col++) {
            float wx = 0.0f, wy = 0.0f;
            World_CellToWorldCenter(col, row, &wx, &wy);
            if (!World_IsNpcPositionFree(wx, wy, 20.0f, ROLE_HUMAN))
                continue;

            float dx = wx - wolf->x;
            float dy = wy - wolf->y;
            float distSq = dx * dx + dy * dy;
            if (distSq > bestDistSq) {
                bestDistSq = distSq;
                bestCol = col;
                bestRow = row;
            }
        }
    }

    if (bestCol < 0) return 0;

    float tx = 0.0f, ty = 0.0f;
    World_CellToWorldCenter(bestCol, bestRow, &tx, &ty);
    if (outX) *outX = tx;
    if (outY) *outY = ty;
    return 1;
}