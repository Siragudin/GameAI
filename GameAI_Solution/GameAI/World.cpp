#include "World.h"
#include <math.h>

#define MAX_OBSTACLES 16
#define MAX_OBJECTS 16
#define WOLF_HOME_FORBID_RADIUS 120.0f

static GameAI_Rect g_room;
static GameAI_Rect g_obstacles[MAX_OBSTACLES];
static int g_obstacleCount = 0;

static GameAI_Object g_objects[MAX_OBJECTS];
static int g_objectCount = 0;

static int g_memCols = 0;
static int g_memRows = 0;
static float g_memCellSize = GAMEAI_MEMORY_CELL_SIZE;

static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

void World_Init(float roomLeft, float roomTop, float roomRight, float roomBottom,
    const GameAI_Rect* obstacles, int obstacleCount) {
    g_room.x = roomLeft;
    g_room.y = roomTop;
    g_room.w = roomRight - roomLeft;
    g_room.h = roomBottom - roomTop;

    g_obstacleCount = obstacleCount < MAX_OBSTACLES ? obstacleCount : MAX_OBSTACLES;
    for (int i = 0; i < g_obstacleCount; i++) {
        g_obstacles[i] = obstacles[i];
    }

    g_objectCount = 0;

    g_memCols = (int)(g_room.w / g_memCellSize);
    g_memRows = (int)(g_room.h / g_memCellSize);
    if (g_memCols > GAMEAI_MEMORY_MAX_COLS) g_memCols = GAMEAI_MEMORY_MAX_COLS;
    if (g_memRows > GAMEAI_MEMORY_MAX_ROWS) g_memRows = GAMEAI_MEMORY_MAX_ROWS;
}

int World_GetMemCols(void) { return g_memCols; }
int World_GetMemRows(void) { return g_memRows; }
float World_GetMemCellSize(void) { return g_memCellSize; }

void World_GetRoom(GameAI_Rect* outRoom) {
    if (outRoom) *outRoom = g_room;
}

int World_GetObstacleCount(void) { return g_obstacleCount; }

void World_GetObstacle(int index, GameAI_Rect* outRect) {
    if (index < 0 || index >= g_obstacleCount || !outRect) return;
    *outRect = g_obstacles[index];
}

void World_SetObjects(const GameAI_Object* objects, int count) {
    g_objectCount = count < MAX_OBJECTS ? count : MAX_OBJECTS;
    for (int i = 0; i < g_objectCount; i++) {
        g_objects[i] = objects[i];
    }
}

int World_GetObjectCount(void) { return g_objectCount; }

void World_GetObject(int index, GameAI_Object* outObj) {
    if (index < 0 || index >= g_objectCount || !outObj) return;
    *outObj = g_objects[index];
}

int World_FindObjectByType(int type, GameAI_Object* outObj) {
    for (int i = 0; i < g_objectCount; i++) {
        if (g_objects[i].type == type) {
            if (outObj) *outObj = g_objects[i];
            return 1;
        }
    }
    return 0;
}

int World_IsWolfForbidden(float x, float y) {
    for (int i = 0; i < g_objectCount; i++) {
        if (g_objects[i].type == OBJ_HOME) {
            float dx = x - g_objects[i].x;
            float dy = y - g_objects[i].y;
            float dist = sqrtf(dx * dx + dy * dy);
            if (dist < WOLF_HOME_FORBID_RADIUS) return 1;
        }
    }
    return 0;
}

int World_IsPointFree(float x, float y) {
    if (x < g_room.x || x > g_room.x + g_room.w ||
        y < g_room.y || y > g_room.y + g_room.h) {
        return 0;
    }
    for (int i = 0; i < g_obstacleCount; i++) {
        const GameAI_Rect* r = &g_obstacles[i];
        if (x >= r->x && x <= r->x + r->w &&
            y >= r->y && y <= r->y + r->h) {
            return 0;
        }
    }
    return 1;
}

int World_IsLineFree(float x1, float y1, float x2, float y2) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    float dist = sqrtf(dx * dx + dy * dy);
    if (dist < 1e-3f) return 1;
    float step = g_memCellSize * 0.5f;
    int steps = (int)(dist / step) + 1;
    for (int i = 1; i < steps; i++) {
        float t = (float)i / (float)steps;
        float px = x1 + dx * t;
        float py = y1 + dy * t;
        if (!World_IsPointFree(px, py)) return 0;
    }
    return 1;
}

int World_IsNpcPositionFree(float x, float y, float npcRadius, int npcRole) {
    if (x < g_room.x + npcRadius || x > g_room.x + g_room.w - npcRadius ||
        y < g_room.y + npcRadius || y > g_room.y + g_room.h - npcRadius) {
        return 0;
    }
    for (int j = 0; j < g_obstacleCount; j++) {
        float cx = clampf(x, g_obstacles[j].x, g_obstacles[j].x + g_obstacles[j].w);
        float cy = clampf(y, g_obstacles[j].y, g_obstacles[j].y + g_obstacles[j].h);
        float ex = x - cx;
        float ey = y - cy;
        if (ex * ex + ey * ey < npcRadius * npcRadius) {
            return 0;
        }
    }
    // Волк не может приближаться к OBJ_HOME ближе 120 px
    if (npcRole == ROLE_WOLF && World_IsWolfForbidden(x, y)) {
        return 0;
    }
    return 1;
}

void World_WorldToCell(float wx, float wy, int* col, int* row) {
    *col = (int)((wx - g_room.x) / g_memCellSize);
    *row = (int)((wy - g_room.y) / g_memCellSize);
}

void World_CellToWorldCenter(int col, int row, float* wx, float* wy) {
    *wx = g_room.x + (col + 0.5f) * g_memCellSize;
    *wy = g_room.y + (row + 0.5f) * g_memCellSize;
}

int World_CellIndex(int col, int row) {
    return row * g_memCols + col;
}