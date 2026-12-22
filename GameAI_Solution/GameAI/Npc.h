#pragma once
#include <stddef.h>
#include "Rect.h"

// --- Параметры сетки памяти ---
#define GAMEAI_MEMORY_CELL_SIZE 25.0f
#define GAMEAI_MEMORY_MAX_COLS 64
#define GAMEAI_MEMORY_MAX_ROWS 64
#define GAMEAI_MEMORY_MAX_CELLS (GAMEAI_MEMORY_MAX_COLS * GAMEAI_MEMORY_MAX_ROWS)

// --- Параметры любопытства ---
#define GAMEAI_MAGNET_COUNT 24
#define GAMEAI_CURIOSITY_RADIUS 150.0f
#define GAMEAI_MAGNET_MIN_DIST 40.0f
#define GAMEAI_CURIOSITY_IDLE_THRESHOLD 0.1f
#define GAMEAI_MAGNET_INERTIA_BONUS 0.15f
#define GAMEAI_MAGNET_WALL_CLEARANCE 28.0f

// --- Память объектов ---
#define GAMEAI_OBJECT_MEMORY_MAX 8

// --- Количество импульсов ИИ ---
#define GAMEAI_AI_IMPULSE_COUNT 6

typedef enum {
    GAMEAI_CELL_UNKNOWN = 0,
    GAMEAI_CELL_FREE = 1,
    GAMEAI_CELL_WALL = 2
} GameAI_CellType;

typedef struct {
    int   type;
    float freshness;
} GameAI_CellInfo;

typedef enum {
    MOVE_IDLE = 0,
    MOVE_FORWARD,
    MOVE_TURN_LEFT,
    MOVE_TURN_RIGHT,
    MOVE_TURN_BACK,
    MOVE_BYPASS
} MovementMode;

typedef enum {
    STATE_IDLE = 0,
    STATE_EXPLORE,
    STATE_TURN,
    STATE_BYPASS
} NpcStateType;

typedef enum {
    ROLE_HUMAN = 0,
    ROLE_WOLF = 1
} NpcRole;

typedef enum {
    MOTIVE_NONE = 0,
    MOTIVE_CURIOSITY,
    MOTIVE_HUNGER,
    MOTIVE_THIRST,
    MOTIVE_TEMPERATURE,
    MOTIVE_FEAR
} NpcMotive;

// --- Память об объекте (слот) ---
typedef struct {
    int   type;     // GameAI_ObjectType
    float x, y;
    float radius;
    int   known;    // 0/1
} GameAI_ObjectMemory;

// --- Данные NPC ---
typedef struct {
    // Роль
    int   role;                 // NpcRole

    // Позиция и направление
    float x, y;
    float angle;

    // Шкалы
    float health;               // 0..1
    float satiety;              // -1..+1
    float thirst;               // -1..+1
    float temperature;          // -1..+1
    float composure;            // -1..+1 (страх/смелость)
    float curiosity;            // 0..1

    // Импульсы ИИ (задел)
    float aiImpulse[GAMEAI_AI_IMPULSE_COUNT];

    // Победивший мотив и вес
    int   winningMotive;        // NpcMotive
    float winningWeight;

    // Состояние движения
    int   mode;                 // NpcStateType
    int   movementMode;         // MovementMode
    int   lockedTurnDir;

    // Цель
    int   hasTarget;
    float targetX, targetY;
    int   targetCol, targetRow;

    float bypassTimer;

    // Скорость движения (задел для Pathfinding)
    float moveSpeed;             // Текущая скорость NPC

    // Любопытство: магниты ореола
    float magnetStrength[GAMEAI_MAGNET_COUNT];

    // Память объектов
    GameAI_ObjectMemory objMem[GAMEAI_OBJECT_MEMORY_MAX];

    // Память мира
    unsigned char cellType[GAMEAI_MEMORY_MAX_CELLS];
    float         cellFresh[GAMEAI_MEMORY_MAX_CELLS];

    // Хранение маршрута
    float pathX[128], pathY[128];
    int   pathCount;
    int   pathIndex;
    float pathGoalX, pathGoalY;
} GameAI_NpcData;