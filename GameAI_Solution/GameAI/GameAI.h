#pragma once

#include "Npc.h"
#include "Rect.h"

#ifdef GAMEAI_EXPORTS
#define GAMEAI_API __declspec(dllexport)
#else
#define GAMEAI_API __declspec(dllimport)
#endif

#ifdef __cplusplus
extern "C" {
#endif

    typedef struct {
        float x, y;
        float angle;
    } GameAI_NpcState;

    GAMEAI_API void GameAI_Init(
        float roomLeft, float roomTop, float roomRight, float roomBottom,
        const GameAI_Rect* obstacles, int obstacleCount
    );

    GAMEAI_API void GameAI_SetWorldObjects(const GameAI_Object* objects, int count);

    GAMEAI_API int GameAI_RegisterNpc(int index, GameAI_NpcData* npcData);

    GAMEAI_API void GameAI_Update(float dt);

    // Проверка: волк догнал человека (health <= 0). Возвращает 1, если симуляция остановлена.
    GAMEAI_API int GameAI_IsSimulationOver(void);
    GAMEAI_API void GameAI_ResetSimulation(void);

    GAMEAI_API void GameAI_GetNpcState(int index, GameAI_NpcState* outState);
    GAMEAI_API float GameAI_GetNpcCuriosity(int index);
    GAMEAI_API int GameAI_GetNpcMode(int index);
    GAMEAI_API int GameAI_GetNpcWinningMotive(int index);
    GAMEAI_API float GameAI_GetNpcWinningWeight(int index);
    GAMEAI_API void GameAI_GetNpcScales(int index, float* health, float* satiety,
        float* thirst, float* temperature,
        float* composure);

    GAMEAI_API void GameAI_GetNpcFov(int index, float* outAngleRad, float* outRange);

    GAMEAI_API void GameAI_GetMemoryGridSize(int* outCols, int* outRows);
    GAMEAI_API int GameAI_GetNpcMemoryCell(int npcIndex, int col, int row, GameAI_CellInfo* outCell);
    GAMEAI_API float GameAI_GetMemoryCellSize(void);

    GAMEAI_API int GameAI_GetObstacleCount(void);
    GAMEAI_API void GameAI_GetObstacle(int index, GameAI_Rect* outRect);

    GAMEAI_API int GameAI_GetWorldObjectCount(void);
    GAMEAI_API void GameAI_GetWorldObject(int index, GameAI_Object* outObj);

    GAMEAI_API int GameAI_GetNpcMagnetCount(void);
    GAMEAI_API float GameAI_GetNpcMagnetAngle(int npcIndex, int magnetIndex);
    GAMEAI_API float GameAI_GetNpcMagnetStrength(int npcIndex, int magnetIndex);
    GAMEAI_API int GameAI_GetNpcMovementMode(int npcIndex);

#ifdef __cplusplus
}
#endif