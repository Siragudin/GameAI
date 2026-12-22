#pragma once
#include "Rect.h"
#include "Npc.h"

// --- Мир ---
void World_Init(float roomLeft, float roomTop, float roomRight, float roomBottom,
    const GameAI_Rect* obstacles, int obstacleCount);

int   World_GetMemCols(void);
int   World_GetMemRows(void);
float World_GetMemCellSize(void);

void  World_GetRoom(GameAI_Rect* outRoom);
int   World_GetObstacleCount(void);
void  World_GetObstacle(int index, GameAI_Rect* outRect);

// --- Объекты мира ---
void  World_SetObjects(const GameAI_Object* objects, int count);
int   World_GetObjectCount(void);
void  World_GetObject(int index, GameAI_Object* outObj);
int   World_FindObjectByType(int type, GameAI_Object* outObj);

// --- Проверки ---
int World_IsPointFree(float x, float y);
int World_IsLineFree(float x1, float y1, float x2, float y2);
int World_IsNpcPositionFree(float x, float y, float npcRadius, int npcRole);

// Запрет волка у OBJ_HOME (радиус 120 px от центра Дома)
int World_IsWolfForbidden(float x, float y);

// --- Преобразования ---
void World_WorldToCell(float wx, float wy, int* col, int* row);
void World_CellToWorldCenter(int col, int row, float* wx, float* wy);
int  World_CellIndex(int col, int row);