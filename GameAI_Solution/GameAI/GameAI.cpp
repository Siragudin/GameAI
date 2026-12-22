#define GAMEAI_EXPORTS
#include "GameAI.h"
#include "World.h"
#include "Memory.h"
#include "Senses.h"
#include "State.h"
#include "Curiosity.h"
#include "Movement.h"
#include "Health.h"
#include "Hunger.h"
#include "Thirst.h"
#include "Temperature.h"
#include "Fear.h"
#include <stdlib.h>
#include <cmath>

#define MAX_NPCS 4
#define WOLF_CATCH_RADIUS 22.0f

static GameAI_NpcData* g_npcs[MAX_NPCS];
static int g_npcCount = 0;
static int g_simulationOver = 0;

static GameAI_NpcData* findRole(int role) {
    for (int i = 0; i < g_npcCount; i++) {
        if (g_npcs[i] && g_npcs[i]->role == role) return g_npcs[i];
    }
    return NULL;
}

void GameAI_Init(float roomLeft, float roomTop, float roomRight, float roomBottom,
    const GameAI_Rect* obstacles, int obstacleCount) {
    World_Init(roomLeft, roomTop, roomRight, roomBottom, obstacles, obstacleCount);
    g_npcCount = 0;
    g_simulationOver = 0;
    for (int i = 0; i < MAX_NPCS; i++) g_npcs[i] = NULL;
    srand(12345);
}

void GameAI_SetWorldObjects(const GameAI_Object* objects, int count) {
    World_SetObjects(objects, count);
}

int GameAI_RegisterNpc(int index, GameAI_NpcData* npcData) {
    if (index < 0 || index >= MAX_NPCS || !npcData) return 0;
    g_npcs[index] = npcData;
    if (index + 1 > g_npcCount) g_npcCount = index + 1;
    return 1;
}

int GameAI_IsSimulationOver(void) {
    return g_simulationOver;
}

void GameAI_ResetSimulation(void) {
    g_simulationOver = 0;
}

void GameAI_Update(float dt) {
    if (dt <= 0.0f) return;
    if (g_simulationOver) return;

    GameAI_NpcData* human = findRole(ROLE_HUMAN);
    GameAI_NpcData* wolf = findRole(ROLE_WOLF);

    for (int i = 0; i < g_npcCount; i++) {
        GameAI_NpcData* n = g_npcs[i];
        if (!n) continue;

        Senses_UpdateVision(n);
        Memory_UpdateFade(n, dt);

        Hunger_Update(n, dt);
        Thirst_Update(n, dt);
        Temperature_Update(n, dt);
        Fear_Update(n, wolf, dt);
        Health_Update(n, dt);

        State_Update(n, human, wolf, dt);
        Movement_Update(n, dt);
    }

    // Проверка: волк догнал человека
    if (human && wolf) {
        float dx = wolf->x - human->x;
        float dy = wolf->y - human->y;
        float dist = sqrtf(dx * dx + dy * dy);
        if (dist < WOLF_CATCH_RADIUS &&
            World_IsLineFree(wolf->x, wolf->y, human->x, human->y)) {
            human->health = 0.0f;
            g_simulationOver = 1;
        }
    }
}

void GameAI_GetNpcState(int index, GameAI_NpcState* outState) {
    if (index < 0 || index >= g_npcCount || !outState) return;
    GameAI_NpcData* n = g_npcs[index];
    if (!n) return;
    outState->x = n->x;
    outState->y = n->y;
    outState->angle = n->angle;
}

float GameAI_GetNpcCuriosity(int index) {
    if (index < 0 || index >= g_npcCount) return 0.0f;
    GameAI_NpcData* n = g_npcs[index];
    if (!n) return 0.0f;
    return n->curiosity;
}

int GameAI_GetNpcMode(int index) {
    if (index < 0 || index >= g_npcCount) return 0;
    GameAI_NpcData* n = g_npcs[index];
    if (!n) return 0;
    return n->mode;
}

int GameAI_GetNpcWinningMotive(int index) {
    if (index < 0 || index >= g_npcCount) return 0;
    GameAI_NpcData* n = g_npcs[index];
    if (!n) return 0;
    return n->winningMotive;
}

float GameAI_GetNpcWinningWeight(int index) {
    if (index < 0 || index >= g_npcCount) return 0.0f;
    GameAI_NpcData* n = g_npcs[index];
    if (!n) return 0.0f;
    return n->winningWeight;
}

void GameAI_GetNpcScales(int index, float* health, float* satiety,
    float* thirst, float* temperature,
    float* composure) {
    if (index < 0 || index >= g_npcCount) return;
    GameAI_NpcData* n = g_npcs[index];
    if (!n) return;
    if (health) *health = n->health;
    if (satiety) *satiety = n->satiety;
    if (thirst) *thirst = n->thirst;
    if (temperature) *temperature = n->temperature;
    if (composure) *composure = n->composure;
}

void GameAI_GetNpcFov(int index, float* outAngleRad, float* outRange) {
    if (index < 0 || index >= g_npcCount) return;
    GameAI_NpcData* n = g_npcs[index];
    int role = n ? n->role : ROLE_HUMAN;
    Senses_GetFovParams(role, outAngleRad, outRange);
}

void GameAI_GetMemoryGridSize(int* outCols, int* outRows) {
    if (outCols) *outCols = World_GetMemCols();
    if (outRows) *outRows = World_GetMemRows();
}

float GameAI_GetMemoryCellSize(void) {
    return World_GetMemCellSize();
}

int GameAI_GetNpcMemoryCell(int npcIndex, int col, int row, GameAI_CellInfo* outCell) {
    if (npcIndex < 0 || npcIndex >= g_npcCount || !outCell) return 0;
    GameAI_NpcData* n = g_npcs[npcIndex];
    if (!n) return 0;
    return Memory_GetCell(n, col, row, outCell);
}

int GameAI_GetObstacleCount(void) {
    return World_GetObstacleCount();
}

void GameAI_GetObstacle(int index, GameAI_Rect* outRect) {
    World_GetObstacle(index, outRect);
}

int GameAI_GetWorldObjectCount(void) {
    return World_GetObjectCount();
}

void GameAI_GetWorldObject(int index, GameAI_Object* outObj) {
    World_GetObject(index, outObj);
}

int GameAI_GetNpcMagnetCount(void) {
    return GAMEAI_MAGNET_COUNT;
}

float GameAI_GetNpcMagnetAngle(int npcIndex, int magnetIndex) {
    (void)npcIndex;
    return Curiosity_GetMagnetAngle(magnetIndex);
}

float GameAI_GetNpcMagnetStrength(int npcIndex, int magnetIndex) {
    if (npcIndex < 0 || npcIndex >= g_npcCount) return 0.0f;
    GameAI_NpcData* n = g_npcs[npcIndex];
    if (!n) return 0.0f;
    return Curiosity_GetMagnetStrength(n, magnetIndex);
}

int GameAI_GetNpcMovementMode(int npcIndex) {
    if (npcIndex < 0 || npcIndex >= g_npcCount) return 0;
    GameAI_NpcData* n = g_npcs[npcIndex];
    if (!n) return 0;
    return n->movementMode;
}