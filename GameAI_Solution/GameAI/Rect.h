#pragma once

typedef struct {
    float x, y, w, h;
} GameAI_Rect;

typedef enum {
    OBJ_NONE = 0,
    OBJ_FOOD = 1,
    OBJ_WATER = 2,
    OBJ_HOME = 3
} GameAI_ObjectType;

typedef struct {
    int   type;     // GameAI_ObjectType
    float x, y;
    float radius;   // для OBJ_HOME — радиус круга; для FOOD/WATER — 0 (маркер)
} GameAI_Object;