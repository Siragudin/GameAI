#include "Pathfinding.h"
#include "World.h"
#include "Memory.h"
#include "Movement.h"
#include <math.h>

#define PATH_MAX_POINTS 128
#define PATH_MAX_CELLS  GAMEAI_MEMORY_MAX_CELLS
#define PATH_DIAG_COST  1.41421356f
#define PATH_INF        1e30f
#define PATH_NPC_RADIUS (NPC_RADIUS + NPC_CLEARANCE)

static int Cell_InBounds(int col, int row) {
    return col >= 0 && row >= 0 &&
           col < World_GetMemCols() && row < World_GetMemRows();
}

// Есть ли в памяти стена в окрестности 3x3 вокруг клетки.
static int Cell_NearMemoryWall(const GameAI_NpcData* npc, int cx, int cy) {
    GameAI_CellInfo info;
    for (int dx = -1; dx <= 1; dx++) {
        for (int dy = -1; dy <= 1; dy++) {
            int nx = cx + dx;
            int ny = cy + dy;
            if (!Cell_InBounds(nx, ny)) continue;
            if (Memory_GetCell(npc, nx, ny, &info) && info.type == GAMEAI_CELL_WALL)
                return 1;
        }
    }
    return 0;
}

// Проверка, что центр клетки физически проходим для корпуса NPC
// (тот же радиус, что и в Movement_Update: NPC_RADIUS + NPC_CLEARANCE = 20).
static int Cell_IsImpassable(const GameAI_NpcData* npc, int role, int cx, int cy) {
    if (!Cell_InBounds(cx, cy))
        return 1;

    if (role == ROLE_HUMAN) {
        // Человек дополнительно избегает клеток рядом с известными стенами.
        if (Cell_NearMemoryWall(npc, cx, cy))
            return 1;
    }

    float wx, wy;
    World_CellToWorldCenter(cx, cy, &wx, &wy);
    if (!World_IsNpcPositionFree(wx, wy, PATH_NPC_RADIUS, role))
        return 1;

    return 0;
}

// Проверка отрезка между точками с учётом радиуса корпуса NPC.
static int SegmentFreeForNpc(float x1, float y1, float x2, float y2,
                             float radius, int role) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    const int samples = 4;
    for (int s = 1; s <= samples; s++) {
        float t = (float)s / (float)(samples + 1);
        if (!World_IsNpcPositionFree(x1 + dx * t, y1 + dy * t, radius, role))
            return 0;
    }
    return 1;
}

int FindNearestFreeCell(const GameAI_NpcData* npc, float worldX, float worldY,
                        int role, int* outCol, int* outRow) {
    if (outCol) *outCol = -1;
    if (outRow) *outRow = -1;
    if (!npc || !outCol || !outRow) return 0;

    int cols = World_GetMemCols();
    int rows = World_GetMemRows();
    if (cols <= 0 || rows <= 0) return 0;

    int bestCol = -1;
    int bestRow = -1;
    float bestDistSq = PATH_INF;

    for (int cy = 0; cy < rows; cy++) {
        for (int cx = 0; cx < cols; cx++) {
            if (Cell_IsImpassable(npc, role, cx, cy))
                continue;

            float wx, wy;
            World_CellToWorldCenter(cx, cy, &wx, &wy);
            float dx = wx - worldX;
            float dy = wy - worldY;
            float distSq = dx * dx + dy * dy;

            if (distSq < bestDistSq) {
                bestDistSq = distSq;
                bestCol = cx;
                bestRow = cy;
            }
        }
    }

    if (bestCol < 0) return 0;

    *outCol = bestCol;
    *outRow = bestRow;
    return 1;
}

static float Heuristic(int col, int row, int goalCol, int goalRow, float cellSize) {
    float dx = fabsf((float)(goalCol - col));
    float dy = fabsf((float)(goalRow - row));
    float mn = (dx < dy) ? dx : dy;
    float mx = (dx < dy) ? dy : dx;
    // Октильная дистанция для 8 направлений.
    return (mx + (PATH_DIAG_COST - 1.0f) * mn) * cellSize;
}

int Pathfinding_BuildPath(GameAI_NpcData* npc, float goalX, float goalY) {
    if (!npc) return 0;

    Pathfinding_ClearRoute(npc);

    const int cols = World_GetMemCols();
    const int rows = World_GetMemRows();
    if (cols <= 0 || rows <= 0) return 0;

    const int total = cols * rows;
    if (total > PATH_MAX_CELLS) return 0;

    const float cellSize = World_GetMemCellSize();
    if (cellSize <= 0.0f) return 0;

    // Запоминаем исходную цель: по ней State определяет необходимость пересчёта.
    npc->pathGoalX = goalX;
    npc->pathGoalY = goalY;

    int startCol = 0, startRow = 0;
    World_WorldToCell(npc->x, npc->y, &startCol, &startRow);
    if (!Cell_InBounds(startCol, startRow)) {
        npc->pathCount = 0;
        npc->pathIndex = 0;
        return 0;
    }

    // Цель за границами комнаты?
    GameAI_Rect room;
    World_GetRoom(&room);
    int goalInRoom = (goalX >= room.x && goalX <= room.x + room.w &&
                      goalY >= room.y && goalY <= room.y + room.h);

    int goalCol = 0, goalRow = 0;
    if (goalInRoom)
        World_WorldToCell(goalX, goalY, &goalCol, &goalRow);

    // Если цель вне комнаты/сетки или её клетка непроходима —
    // сдвигаем цель в ближайшую свободную клетку.
    if (!goalInRoom || !Cell_InBounds(goalCol, goalRow) ||
        Cell_IsImpassable(npc, npc->role, goalCol, goalRow)) {
        int freeCol = -1, freeRow = -1;
        if (!FindNearestFreeCell(npc, goalX, goalY, npc->role, &freeCol, &freeRow)) {
            npc->pathCount = 0;
            npc->pathIndex = 0;
            return 0;
        }
        goalCol = freeCol;
        goalRow = freeRow;
    }

    // Массивы для A* (сетка не больше GAMEAI_MEMORY_MAX_COLS x GAMEAI_MEMORY_MAX_ROWS).
    static float gScore[PATH_MAX_CELLS];
    static float fScore[PATH_MAX_CELLS];
    static int   cameFrom[PATH_MAX_CELLS];
    static unsigned char closed[PATH_MAX_CELLS];
    static int   openPos[PATH_MAX_CELLS];
    static int   openList[PATH_MAX_CELLS];
    static int   cellPath[PATH_MAX_CELLS];

    for (int i = 0; i < total; i++) {
        gScore[i] = PATH_INF;
        fScore[i] = PATH_INF;
        cameFrom[i] = -1;
        closed[i] = 0;
        openPos[i] = -1;
    }

    const int startId = startRow * cols + startCol;
    const int goalId = goalRow * cols + goalCol;

    int openCount = 0;
    gScore[startId] = 0.0f;
    fScore[startId] = Heuristic(startCol, startRow, goalCol, goalRow, cellSize);
    openList[openCount++] = startId;
    openPos[startId] = 0;

    int found = 0;

    while (openCount > 0) {
        // Извлекаем клетку с минимальным f (открытый список компактный).
        int bestK = 0;
        float bestF = fScore[openList[0]];
        for (int i = 1; i < openCount; i++) {
            float f = fScore[openList[i]];
            if (f < bestF) {
                bestF = f;
                bestK = i;
            }
        }

        int currentId = openList[bestK];
        openCount--;
        openList[bestK] = openList[openCount];
        openPos[openList[bestK]] = bestK;
        openPos[currentId] = -1;

        if (currentId == goalId) {
            found = 1;
            break;
        }

        if (closed[currentId]) continue;
        closed[currentId] = 1;

        int cx = currentId % cols;
        int cy = currentId / cols;

        // Стартовая клетка может быть вплотную к стене (её центр ближе 20 px),
        // поэтому первый отрезок считаем от реальной позиции NPC, а не от центра клетки.
        float fromX, fromY;
        if (currentId == startId) {
            fromX = npc->x;
            fromY = npc->y;
        }
        else {
            World_CellToWorldCenter(cx, cy, &fromX, &fromY);
        }

        // Перебор соседей (8 направлений).
        for (int dx = -1; dx <= 1; dx++) {
            for (int dy = -1; dy <= 1; dy++) {
                if (dx == 0 && dy == 0) continue;

                int nx = cx + dx;
                int ny = cy + dy;
                if (!Cell_InBounds(nx, ny)) continue;
                if (Cell_IsImpassable(npc, npc->role, nx, ny)) continue;

                // Диагональный шаг не срезает угол: для человека обе ортогональные
                // клетки не должны примыкать к известной стене в памяти.
                if (dx != 0 && dy != 0 && npc->role == ROLE_HUMAN) {
                    if (Cell_NearMemoryWall(npc, cx + dx, cy) ||
                        Cell_NearMemoryWall(npc, cx, cy + dy))
                        continue;
                }

                // Проверяем весь отрезок хода с реальным радиусом корпуса:
                // отрезок между центрами не должен задевать препятствие/границу комнаты.
                float toX, toY;
                World_CellToWorldCenter(nx, ny, &toX, &toY);
                if (!SegmentFreeForNpc(fromX, fromY, toX, toY, PATH_NPC_RADIUS, npc->role))
                    continue;

                int nid = ny * cols + nx;
                if (closed[nid]) continue;

                float stepCost = (dx != 0 && dy != 0) ? PATH_DIAG_COST * cellSize : cellSize;
                float tentativeG = gScore[currentId] + stepCost;

                if (tentativeG < gScore[nid]) {
                    cameFrom[nid] = currentId;
                    gScore[nid] = tentativeG;
                    fScore[nid] = tentativeG + Heuristic(nx, ny, goalCol, goalRow, cellSize);

                    if (openPos[nid] < 0) {
                        openPos[nid] = openCount;
                        openList[openCount++] = nid;
                    }
                }
            }
        }
    }

    if (!found) {
        npc->pathCount = 0;
        npc->pathIndex = 0;
        return 0;
    }

    // Восстановление цепочки клеток от цели к старту.
    int chainCount = 0;
    int cur = goalId;
    while (cur != -1 && chainCount < PATH_MAX_CELLS) {
        cellPath[chainCount++] = cur;
        if (cur == startId) break;
        cur = cameFrom[cur];
    }

    if (chainCount <= 0 || cellPath[chainCount - 1] != startId) {
        npc->pathCount = 0;
        npc->pathIndex = 0;
        return 0;
    }

    // Записываем точки от старта к цели (стартовая клетка пропускается).
    int points = 0;
    for (int i = chainCount - 2; i >= 0 && points < PATH_MAX_POINTS; i--) {
        int id = cellPath[i];
        int col = id % cols;
        int row = id / cols;

        float wx, wy;
        World_CellToWorldCenter(col, row, &wx, &wy);
        npc->pathX[points] = wx;
        npc->pathY[points] = wy;
        points++;
    }

    if (points == 0) {
        // Старт и цель в одной клетке — идём к центру этой клетки.
        float wx, wy;
        World_CellToWorldCenter(goalCol, goalRow, &wx, &wy);
        npc->pathX[0] = wx;
        npc->pathY[0] = wy;
        points = 1;
    }

    npc->pathCount = points;
    npc->pathIndex = 0;
    return 1;
}

void Pathfinding_ClearRoute(GameAI_NpcData* npc) {
    if (!npc) return;
    npc->pathCount = 0;
    npc->pathIndex = 0;
    npc->pathGoalX = 0.0f;
    npc->pathGoalY = 0.0f;
}
