#pragma once
#include "Npc.h"

// --- A* Pathfinding ---
// Строит оптимальный маршрут до цели (goalX, goalY).
// При успехе заполняет pathX/pathY/pathCount (точки от NPC к цели),
// ставит pathIndex = 0 и сохраняет исходную цель в pathGoalX/pathGoalY.
// Возвращает 1 при успехе, 0 если путь не найден.
int  Pathfinding_BuildPath(GameAI_NpcData* npc, float goalX, float goalY);

// Очищает сохранённый маршрут.
void Pathfinding_ClearRoute(GameAI_NpcData* npc);

// Вспомогательная функция: ищет ближайшую проходимую клетку к точке (worldX, worldY).
// Возвращает 1, если клетка найдена, и записывает её индексы в outCol/outRow.
int  FindNearestFreeCell(const GameAI_NpcData* npc, float worldX, float worldY,
                         int role, int* outCol, int* outRow);
