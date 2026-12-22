#include "Curiosity.h"
#include "World.h"
#include "Memory.h"
#include "Movement.h"
#include <math.h>

#define CURIOSITY_BASE_COEFF 0.200f

static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static float normalizeAngle(float a) {
    while (a > 3.14159265f) a -= 6.2831853f;
    while (a < -3.14159265f) a += 6.2831853f;
    return a;
}

float Curiosity_GetMagnetAngle(int index) {
    float step = 6.2831853f / (float)GAMEAI_MAGNET_COUNT;
    return -3.14159265f + (float)index * step;
}

float Curiosity_GetMagnetStrength(const GameAI_NpcData* npc, int index) {
    if (index < 0 || index >= GAMEAI_MAGNET_COUNT) return 0.0f;
    return npc->magnetStrength[index];
}

float Curiosity_GetLevel(const GameAI_NpcData* npc) {
    float best = 0.0f;
    for (int i = 0; i < GAMEAI_MAGNET_COUNT; i++) {
        if (npc->magnetStrength[i] > best) best = npc->magnetStrength[i];
    }
    return best;
}

float Curiosity_GetBestDirection(const GameAI_NpcData* npc) {
    float best = 0.0f;
    int bestIdx = -1;
    for (int i = 0; i < GAMEAI_MAGNET_COUNT; i++) {
        if (npc->magnetStrength[i] > best) {
            best = npc->magnetStrength[i];
            bestIdx = i;
        }
    }
    if (bestIdx < 0) return npc->angle;
    return Curiosity_GetMagnetAngle(bestIdx);
}

// Клетка памяти интересна для исследования, если она не стена и
// либо ещё не исследована (UNKNOWN), либо уже забыта (fresh < порога).
// Дополнительно возвращает привлекательность клетки в диапазоне 0..1.
static int Cell_IsInterestingMemory(const GameAI_NpcData* npc, int col, int row,
                                    float* outAttractiveness) {
    int idx = World_CellIndex(col, row);
    int type = npc->cellType[idx];
    if (type == GAMEAI_CELL_WALL) return 0;

    float fresh = npc->cellFresh[idx];
    int unknown = (type == GAMEAI_CELL_UNKNOWN);
    if (!unknown && fresh >= MEMORY_LOW_THRESHOLD) return 0;

    if (outAttractiveness)
        *outAttractiveness = clampf(1.0f - fresh, 0.0f, 1.0f);
    return 1;
}

void Curiosity_Update(GameAI_NpcData* npc, float dt) {
    (void)dt;

    int cols = World_GetMemCols();
    int rows = World_GetMemRows();

    // Направление-магнит, ближайшее к текущему углу NPC (для бонуса инерции).
    int inertiaIdx = -1;
    float inertiaBest = 1e9f;
    for (int i = 0; i < GAMEAI_MAGNET_COUNT; i++) {
        float a = Curiosity_GetMagnetAngle(i);
        float diff = fabsf(normalizeAngle(a - npc->angle));
        if (diff < inertiaBest) {
            inertiaBest = diff;
            inertiaIdx = i;
        }
    }

    for (int i = 0; i < GAMEAI_MAGNET_COUNT; i++) {
        float ang = Curiosity_GetMagnetAngle(i);
        float px = npc->x + cosf(ang) * GAMEAI_CURIOSITY_RADIUS;
        float py = npc->y + sinf(ang) * GAMEAI_CURIOSITY_RADIUS;

        float strength = 0.0f;
        if (cols > 0 && rows > 0) {
            int col = 0, row = 0;
            World_WorldToCell(px, py, &col, &row);

            // Точка на радиусе может выходить за сетку памяти — берём крайнюю клетку.
            if (col < 0) col = 0;
            else if (col >= cols) col = cols - 1;
            if (row < 0) row = 0;
            else if (row >= rows) row = rows - 1;

            float attractiveness = 0.0f;
            if (Cell_IsInterestingMemory(npc, col, row, &attractiveness))
                strength = attractiveness;
        }

        float rel = normalizeAngle(ang - npc->angle);
        float relDeg = rel * 180.0f / 3.14159265f;
        if (relDeg < -45.0f || relDeg > 45.0f) {
            strength *= 0.7f;
        }

        if (i == inertiaIdx) {
            strength += GAMEAI_MAGNET_INERTIA_BONUS;
        }

        npc->magnetStrength[i] = clampf(strength, 0.0f, 1.0f);
    }
}

float Curiosity_GetWeight(const GameAI_NpcData* npc) {
    float level = Curiosity_GetLevel(npc);
    return level * CURIOSITY_BASE_COEFF + npc->aiImpulse[0];
}

int Curiosity_GetTarget(const GameAI_NpcData* npc, float* outX, float* outY) {
    int cols = World_GetMemCols();
    int rows = World_GetMemRows();
    if (cols <= 0 || rows <= 0) return 0;

    int curCol = 0, curRow = 0;
    World_WorldToCell(npc->x, npc->y, &curCol, &curRow);

    int bestCol = -1;
    int bestRow = -1;
    float bestScore = -1.0f;

    for (int row = 0; row < rows; row++) {
        for (int col = 0; col < cols; col++) {
            // Клетку, в которой уже стоит NPC, не выбираем.
            if (col == curCol && row == curRow) continue;

            float attractiveness = 0.0f;
            if (!Cell_IsInterestingMemory(npc, col, row, &attractiveness)) continue;
            if (attractiveness <= 0.0f) attractiveness = 0.01f;

            float wx, wy;
            World_CellToWorldCenter(col, row, &wx, &wy);

            // Клетка должна быть физически проходима для корпуса NPC
            // (центр не ближе NPC_RADIUS + NPC_CLEARANCE к стене/препятствию).
            if (!World_IsNpcPositionFree(wx, wy, NPC_RADIUS + NPC_CLEARANCE, npc->role))
                continue;

            float dx = wx - npc->x;
            float dy = wy - npc->y;
            float dist = sqrtf(dx * dx + dy * dy);

            // Чем привлекательнее и ближе клетка — тем выше оценка.
            float score = attractiveness / (1.0f + dist / GAMEAI_MEMORY_CELL_SIZE);
            if (score > bestScore) {
                bestScore = score;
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
