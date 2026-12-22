#include "State.h"
#include "Curiosity.h"
#include "Movement.h"
#include "World.h"
#include "Memory.h"
#include "Health.h"
#include "Hunger.h"
#include "Thirst.h"
#include "Temperature.h"
#include "Fear.h"
#include "Pathfinding.h"
#include <math.h>

#define HOLD_BONUS 0.1f
#define WOLF_DETECT_RADIUS 120.0f
#define WOLF_PATROL_ARRIVE_RADIUS 35.0f
#define WOLF_LAST_SEEN_ARRIVE 30.0f
#define FEAR_WOLF_REBUILD_DIST 40.0f

// Навигация по маршруту A*
#define PATH_REBUILD_DIST 25.0f
#define PATH_WAYPOINT_REACHED 12.0f
#define PATH_TURN_THRESHOLD 0.35f

// Детектор застревания
#define STUCK_TRACK_MAX 8
#define STUCK_TIME_LIMIT 0.2f
#define STUCK_ALIGN_EPS 0.05f

static void chooseMotive(GameAI_NpcData* npc, const GameAI_NpcData* wolf) {
    float wFear = Fear_GetWeight(npc, wolf);
    float wHunger = Hunger_GetWeight(npc);
    float wThirst = Thirst_GetWeight(npc);
    float wTemp = Temperature_GetWeight(npc);
    float wCur = Curiosity_GetWeight(npc);

    if (npc->winningMotive == MOTIVE_FEAR) wFear += HOLD_BONUS;
    else if (npc->winningMotive == MOTIVE_HUNGER) wHunger += HOLD_BONUS;
    else if (npc->winningMotive == MOTIVE_THIRST) wThirst += HOLD_BONUS;
    else if (npc->winningMotive == MOTIVE_TEMPERATURE) wTemp += HOLD_BONUS;
    else if (npc->winningMotive == MOTIVE_CURIOSITY) wCur += HOLD_BONUS;

    float best = wCur;
    int bestMotive = MOTIVE_CURIOSITY;

    if (wFear > best) { best = wFear; bestMotive = MOTIVE_FEAR; }
    if (wHunger > best) { best = wHunger; bestMotive = MOTIVE_HUNGER; }
    if (wThirst > best) { best = wThirst; bestMotive = MOTIVE_THIRST; }
    if (wTemp > best) { best = wTemp; bestMotive = MOTIVE_TEMPERATURE; }

    npc->winningMotive = bestMotive;
    npc->winningWeight = best;
}

static int getMotiveTarget(GameAI_NpcData* npc, const GameAI_NpcData* wolf,
                           int motive, float* outX, float* outY) {
    switch (motive) {
    case MOTIVE_FEAR:
        return Fear_GetTarget(npc, wolf, outX, outY);
    case MOTIVE_HUNGER:
        return Hunger_GetTarget(npc, outX, outY);
    case MOTIVE_THIRST:
        return Thirst_GetTarget(npc, outX, outY);
    case MOTIVE_TEMPERATURE:
        return Temperature_GetTarget(npc, outX, outY);
    case MOTIVE_CURIOSITY:
    default:
        return Curiosity_GetTarget(npc, outX, outY);
    }
}

void State_PickTarget(GameAI_NpcData* npc, const GameAI_NpcData* wolf) {
    float tx = 0, ty = 0;

    // Сначала пробуем цель победившего мотива.
    if (getMotiveTarget(npc, wolf, npc->winningMotive, &tx, &ty)) {
        npc->targetX = tx;
        npc->targetY = ty;
        npc->hasTarget = 1;
        return;
    }

    // Если у победившего мотива цели нет (например, голод есть, а еды
    // в памяти ещё нет) — берём лучшую доступную цель другого мотива,
    // чтобы NPC не замирал на месте.
    int motives[4] = { MOTIVE_HUNGER, MOTIVE_THIRST, MOTIVE_TEMPERATURE, MOTIVE_CURIOSITY };
    float weights[4] = {
        Hunger_GetWeight(npc),
        Thirst_GetWeight(npc),
        Temperature_GetWeight(npc),
        Curiosity_GetWeight(npc)
    };

    for (int i = 0; i < 4; i++) {
        int best = i;
        for (int j = i + 1; j < 4; j++) {
            if (weights[j] > weights[best]) best = j;
        }
        if (best != i) {
            int tm = motives[i]; motives[i] = motives[best]; motives[best] = tm;
            float tw = weights[i]; weights[i] = weights[best]; weights[best] = tw;
        }
    }

    for (int i = 0; i < 4; i++) {
        if (getMotiveTarget(npc, wolf, motives[i], &tx, &ty)) {
            npc->targetX = tx;
            npc->targetY = ty;
            npc->hasTarget = 1;
            return;
        }
    }

    npc->hasTarget = 0;
}

// Проверка для человека: появилась ли новая стена в памяти на оставшемся
// участке маршрута (с учётом отступа в одну клетку вокруг стены, как в A*).
// Текущая клетка NPC пропускается — из неё A* всегда разрешает выйти.
static int routeBlockedForHuman(const GameAI_NpcData* npc) {
    if (npc->role != ROLE_HUMAN) return 0;
    if (npc->pathCount <= 0 || npc->pathIndex < 0 || npc->pathIndex >= npc->pathCount) return 0;

    int cols = World_GetMemCols();
    int rows = World_GetMemRows();
    float cellSize = World_GetMemCellSize();
    if (cols <= 0 || rows <= 0 || cellSize <= 0.0f) return 0;

    int curCol = 0, curRow = 0;
    World_WorldToCell(npc->x, npc->y, &curCol, &curRow);

    float fromX = npc->x;
    float fromY = npc->y;

    for (int p = npc->pathIndex; p < npc->pathCount; p++) {
        float toX = npc->pathX[p];
        float toY = npc->pathY[p];
        float dx = toX - fromX;
        float dy = toY - fromY;
        float dist = sqrtf(dx * dx + dy * dy);

        int steps = (int)(dist / (cellSize * 0.5f));
        if (steps < 1) steps = 1;

        for (int s = 0; s <= steps; s++) {
            float t = (float)s / (float)steps;
            int col = 0, row = 0;
            World_WorldToCell(fromX + dx * t, fromY + dy * t, &col, &row);

            if (col == curCol && row == curRow) continue;

            for (int ox = -1; ox <= 1; ox++) {
                for (int oy = -1; oy <= 1; oy++) {
                    int nx = col + ox;
                    int ny = row + oy;
                    if (nx < 0 || ny < 0 || nx >= cols || ny >= rows) continue;
                    if (npc->cellType[World_CellIndex(nx, ny)] == GAMEAI_CELL_WALL)
                        return 1;
                }
            }
        }

        fromX = toX;
        fromY = toY;
    }

    return 0;
}

// Учёт NPC, которые пытались ехать вперёд, но координаты не менялись.
typedef struct {
    const GameAI_NpcData* npc;
    float lastX, lastY;
    float stuckTime;
} StuckTrack;

static StuckTrack g_stuckTracks[STUCK_TRACK_MAX];
static int g_stuckTrackCount = 0;

static int UpdateStuckTracker(GameAI_NpcData* npc, float dt) {
    StuckTrack* tr = NULL;
    for (int i = 0; i < g_stuckTrackCount; i++) {
        if (g_stuckTracks[i].npc == npc) { tr = &g_stuckTracks[i]; break; }
    }
    if (!tr) {
        if (g_stuckTrackCount < STUCK_TRACK_MAX)
            tr = &g_stuckTracks[g_stuckTrackCount++];
        else
            tr = &g_stuckTracks[0];
        tr->npc = npc;
        tr->lastX = npc->x;
        tr->lastY = npc->y;
        tr->stuckTime = 0.0f;
        return 0;
    }

    float dx = npc->x - tr->lastX;
    float dy = npc->y - tr->lastY;
    float movedSq = dx * dx + dy * dy;

    float expected = MOVE_SPEED * dt;
    float eps = expected * 0.1f;
    if (eps < 0.02f) eps = 0.02f;
    if (eps > 0.5f) eps = 0.5f;

    int stuck = 0;
    if (npc->movementMode == MOVE_FORWARD && movedSq < eps * eps) {
        tr->stuckTime += dt;
        if (tr->stuckTime >= STUCK_TIME_LIMIT) {
            stuck = 1;
            tr->stuckTime = 0.0f;
        }
    } else {
        tr->stuckTime = 0.0f;
    }

    tr->lastX = npc->x;
    tr->lastY = npc->y;
    return stuck;
}

// Есть ли препятствие прямо перед NPC (с учётом того, что Movement_Update
// умеет скользить по одной оси, если по другой проход закрыт).
static int CanStepForward(const GameAI_NpcData* npc, float dt) {
    float stepX = cosf(npc->angle) * MOVE_SPEED * dt;
    float stepY = sinf(npc->angle) * MOVE_SPEED * dt;
    float radius = NPC_RADIUS + NPC_CLEARANCE;

    if (World_IsNpcPositionFree(npc->x + stepX, npc->y + stepY, radius, npc->role))
        return 1;
    if (World_IsNpcPositionFree(npc->x + stepX, npc->y, radius, npc->role))
        return 1;
    if (World_IsNpcPositionFree(npc->x, npc->y + stepY, radius, npc->role))
        return 1;
    return 0;
}

// Помечаем клетку перед носом как стену в памяти человека, чтобы A*
// больше не строил маршрут в упор к этому препятствию.
static void MarkBlockedCellAhead(GameAI_NpcData* npc) {
    if (npc->role != ROLE_HUMAN) return;

    float probe = NPC_RADIUS + NPC_CLEARANCE + 2.0f;
    float px = npc->x + cosf(npc->angle) * probe;
    float py = npc->y + sinf(npc->angle) * probe;

    GameAI_Rect room;
    World_GetRoom(&room);
    if (px < room.x || px > room.x + room.w || py < room.y || py > room.y + room.h)
        return;

    int cols = World_GetMemCols();
    int rows = World_GetMemRows();
    int col = 0, row = 0;
    World_WorldToCell(px, py, &col, &row);
    if (col < 0 || row < 0 || col >= cols || row >= rows) return;

    int curCol = 0, curRow = 0;
    World_WorldToCell(npc->x, npc->y, &curCol, &curRow);
    if (col == curCol && row == curRow) return;

    Memory_SetCell(npc, col, row, GAMEAI_CELL_WALL);
}

// Единая функция движения по маршруту A* до цели (goalX, goalY).
static void followPathToTarget(GameAI_NpcData* npc, float goalX, float goalY, float dt) {
    // Радиус достижения точки не должен быть меньше шага за кадр,
    // иначе при большом dt NPC перескакивает точку и разворачивается назад.
    float reach = PATH_WAYPOINT_REACHED;
    float step = MOVE_SPEED * dt;
    if (step > 0.0f && step + 1.0f > reach) reach = step + 1.0f;

    // Если NPC пытался двигаться вперёд, но координаты не изменились —
    // помечаем препятствие впереди и сбрасываем маршрут для пересчёта.
    if (UpdateStuckTracker(npc, dt)) {
        MarkBlockedCellAhead(npc);
        Pathfinding_ClearRoute(npc);
    }

    int needRebuild = 0;

    if (npc->pathCount <= 0 || npc->pathIndex < 0 || npc->pathIndex >= npc->pathCount) {
        // Маршрута нет или он уже пройден до конца.
        needRebuild = 1;
    } else {
        // Цель сместилась от цели, для которой строился маршрут.
        float gdx = goalX - npc->pathGoalX;
        float gdy = goalY - npc->pathGoalY;
        if (gdx * gdx + gdy * gdy > PATH_REBUILD_DIST * PATH_REBUILD_DIST)
            needRebuild = 1;

        // Новая стена на маршруте в памяти человека.
        if (!needRebuild && routeBlockedForHuman(npc))
            needRebuild = 1;
    }

    if (needRebuild) {
        if (!Pathfinding_BuildPath(npc, goalX, goalY)) {
            // Путь не найден: стоим и сбрасываем цель,
            // чтобы на следующем кадре выбрать другую.
            Movement_SetMode(npc, MOVE_IDLE);
            npc->hasTarget = 0;
            return;
        }
    }

    if (npc->pathCount <= 0 || npc->pathIndex < 0 || npc->pathIndex >= npc->pathCount) {
        Movement_SetMode(npc, MOVE_IDLE);
        return;
    }

    // Дошли до текущей точки — переключаемся на следующую.
    // Цикл на случай, если за один кадр пройдено несколько близких точек.
    while (npc->pathIndex < npc->pathCount) {
        float wx = npc->pathX[npc->pathIndex];
        float wy = npc->pathY[npc->pathIndex];
        float dx = wx - npc->x;
        float dy = wy - npc->y;
        float dist = sqrtf(dx * dx + dy * dy);
        if (dist >= reach) break;
        npc->pathIndex++;
    }

    if (npc->pathIndex >= npc->pathCount) {
        Movement_SetMode(npc, MOVE_IDLE);
        return;
    }

    float wx = npc->pathX[npc->pathIndex];
    float wy = npc->pathY[npc->pathIndex];
    float dx = wx - npc->x;
    float dy = wy - npc->y;

    float desired = atan2f(dy, dx);
    float diff = desired - npc->angle;
    while (diff > 3.14159265f) diff -= 6.2831853f;
    while (diff < -3.14159265f) diff += 6.2831853f;

    if (fabsf(diff) > PATH_TURN_THRESHOLD) {
        Movement_SetMode(npc, diff < 0.0f ? MOVE_TURN_LEFT : MOVE_TURN_RIGHT);
        return;
    }

    // Проверяем, что шаг вперёд физически возможен (с тем же радиусом корпуса,
    // что и в Movement_Update). Если нет — выравниваемся на точку или помечаем
    // препятствие и пересчитываем маршрут, вместо бесконечного упора в стену.
    if (!CanStepForward(npc, dt)) {
        if (fabsf(diff) > STUCK_ALIGN_EPS) {
            Movement_SetMode(npc, diff < 0.0f ? MOVE_TURN_LEFT : MOVE_TURN_RIGHT);
            return;
        }
        MarkBlockedCellAhead(npc);
        Pathfinding_ClearRoute(npc);
        Movement_SetMode(npc, MOVE_IDLE);
        return;
    }

    Movement_SetMode(npc, MOVE_FORWARD);
}

// Находится ли NPC внутри безопасной зоны дома (радиус OBJ_HOME).
static int isInsideHomeZone(const GameAI_NpcData* npc) {
    if (!npc) return 0;
    GameAI_Object home;
    if (!World_FindObjectByType(OBJ_HOME, &home)) return 0;
    float dx = npc->x - home.x;
    float dy = npc->y - home.y;
    return (dx * dx + dy * dy <= home.radius * home.radius) ? 1 : 0;
}

// Состояние погони волка: последняя точка, где он видел человека.
typedef struct {
    const GameAI_NpcData* wolf;
    int hasLastSeen;
    float lastSeenX, lastSeenY;
    int chasingLastSeen;
} WolfChaseTrack;

static WolfChaseTrack g_wolfChase[STUCK_TRACK_MAX];
static int g_wolfChaseCount = 0;

static WolfChaseTrack* getWolfChaseTrack(const GameAI_NpcData* wolf) {
    for (int i = 0; i < g_wolfChaseCount; i++) {
        if (g_wolfChase[i].wolf == wolf) return &g_wolfChase[i];
    }
    if (g_wolfChaseCount < STUCK_TRACK_MAX) {
        WolfChaseTrack* tr = &g_wolfChase[g_wolfChaseCount++];
        tr->wolf = wolf;
        tr->hasLastSeen = 0;
        tr->lastSeenX = 0.0f;
        tr->lastSeenY = 0.0f;
        tr->chasingLastSeen = 0;
        return tr;
    }
    WolfChaseTrack* tr = &g_wolfChase[0];
    tr->wolf = wolf;
    tr->hasLastSeen = 0;
    tr->lastSeenX = 0.0f;
    tr->lastSeenY = 0.0f;
    tr->chasingLastSeen = 0;
    return tr;
}

static void updateWolf(GameAI_NpcData* wolf, const GameAI_NpcData* human, float dt) {
    WolfChaseTrack* tr = getWolfChaseTrack(wolf);
    int seesHuman = 0;
    int humanSafe = isInsideHomeZone(human);

    if (human && !humanSafe) {
        float dx = human->x - wolf->x;
        float dy = human->y - wolf->y;
        float distSq = dx * dx + dy * dy;
        if (distSq < WOLF_DETECT_RADIUS * WOLF_DETECT_RADIUS &&
            World_IsLineFree(wolf->x, wolf->y, human->x, human->y)) {
            seesHuman = 1;
        }
    }

    int chasing = 0;

    if (seesHuman) {
        // Волк видит человека: целимся в его актуальные координаты.
        tr->hasLastSeen = 1;
        tr->lastSeenX = human->x;
        tr->lastSeenY = human->y;
        tr->chasingLastSeen = 1;

        wolf->targetX = human->x;
        wolf->targetY = human->y;
        wolf->hasTarget = 1;
        chasing = 1;
    }
    else if (tr->chasingLastSeen && tr->hasLastSeen) {
        if (human && humanSafe) {
            // Человек укрылся в доме — прекращаем погоню и возвращаемся к патрулю.
            tr->chasingLastSeen = 0;
            tr->hasLastSeen = 0;
        }
        else {
            float dx = tr->lastSeenX - wolf->x;
            float dy = tr->lastSeenY - wolf->y;
            float distSq = dx * dx + dy * dy;
            if (distSq <= WOLF_LAST_SEEN_ARRIVE * WOLF_LAST_SEEN_ARRIVE) {
                // Добежали до последней точки, где видели человека.
                tr->chasingLastSeen = 0;
                tr->hasLastSeen = 0;
            }
            else {
                // Человек скрылся из вида: добегаем по A* до последней точки.
                wolf->targetX = tr->lastSeenX;
                wolf->targetY = tr->lastSeenY;
                wolf->hasTarget = 1;
                chasing = 1;
            }
        }
    }

    if (!chasing) {
        // Патрулирование между водой и едой.
        GameAI_Object water, food;
        int hasWater = World_FindObjectByType(OBJ_WATER, &water);
        int hasFood = World_FindObjectByType(OBJ_FOOD, &food);

        if (hasWater && hasFood) {
            float dw = (wolf->x - water.x) * (wolf->x - water.x) +
                (wolf->y - water.y) * (wolf->y - water.y);
            float df = (wolf->x - food.x) * (wolf->x - food.x) +
                (wolf->y - food.y) * (wolf->y - food.y);
            const float arriveSq = WOLF_PATROL_ARRIVE_RADIUS * WOLF_PATROL_ARRIVE_RADIUS;

            // Текущая цель патруля: вода или еда (сравниваем с координатами объектов).
            int curIsWater = (fabsf(wolf->targetX - water.x) < 1.0f &&
                              fabsf(wolf->targetY - water.y) < 1.0f);
            int curIsFood = (fabsf(wolf->targetX - food.x) < 1.0f &&
                             fabsf(wolf->targetY - food.y) < 1.0f);

            if (curIsWater) {
                // Дошли до воды — идём к еде, иначе держим текущую цель.
                if (dw < arriveSq) { wolf->targetX = food.x; wolf->targetY = food.y; }
            }
            else if (curIsFood) {
                // Дошли до еды — идём к воде, иначе держим текущую цель.
                if (df < arriveSq) { wolf->targetX = water.x; wolf->targetY = water.y; }
            }
            else {
                // Первый выбор (как в исходной логике: от ближнего к дальнему).
                if (dw < arriveSq) { wolf->targetX = food.x; wolf->targetY = food.y; }
                else if (df < arriveSq) { wolf->targetX = water.x; wolf->targetY = water.y; }
                else if (dw < df) { wolf->targetX = food.x; wolf->targetY = food.y; }
                else { wolf->targetX = water.x; wolf->targetY = water.y; }
            }
            wolf->hasTarget = 1;
        }
        else if (hasWater) {
            wolf->targetX = water.x;
            wolf->targetY = water.y;
            wolf->hasTarget = 1;
        }
        else if (hasFood) {
            wolf->targetX = food.x;
            wolf->targetY = food.y;
            wolf->hasTarget = 1;
        }
        else {
            wolf->hasTarget = 0;
        }
    }

    wolf->mode = STATE_EXPLORE;

    if (wolf->hasTarget) {
        followPathToTarget(wolf, wolf->targetX, wolf->targetY, dt);

        // Добежали до последней точки (маршрут пройден) или путь не найден —
        // завершаем погоню, на следующем кадре волк вернётся к патрулю.
        if (!seesHuman && tr->chasingLastSeen &&
            (!wolf->hasTarget || wolf->pathIndex >= wolf->pathCount)) {
            tr->chasingLastSeen = 0;
            tr->hasLastSeen = 0;
            wolf->hasTarget = 0;
            Movement_SetMode(wolf, MOVE_IDLE);
        }
    }
    else {
        Movement_SetMode(wolf, MOVE_IDLE);
    }
}

// Отслеживание позиции волка для более частого пересчёта маршрута убегания.
static const GameAI_NpcData* g_fearNpc = NULL;
static float g_fearWolfX = 0.0f;
static float g_fearWolfY = 0.0f;
static int g_fearHasWolfPos = 0;

void State_Update(GameAI_NpcData* npc, const GameAI_NpcData* human, const GameAI_NpcData* wolf, float dt) {
    if (npc->role == ROLE_WOLF) {
        updateWolf(npc, human, dt);
        return;
    }

    Curiosity_Update(npc, dt);
    chooseMotive(npc, wolf);
    State_PickTarget(npc, wolf);

    if (npc->mode == STATE_IDLE) {
        if (npc->winningWeight > 0.1f) npc->mode = STATE_EXPLORE;
    }
    else if (npc->mode == STATE_EXPLORE) {
        if (npc->winningWeight < 0.1f) npc->mode = STATE_IDLE;
    }
    else {
        // Устаревшие состояния (STATE_TURN / STATE_BYPASS) больше не используются.
        npc->mode = (npc->winningWeight > 0.1f) ? STATE_EXPLORE : STATE_IDLE;
    }

    if (npc->mode == STATE_IDLE) {
        Movement_SetMode(npc, MOVE_IDLE);
        return;
    }

    // При активном страхе пересчитываем A* чаще: если волк заметно сместился
    // или пройденный маршрут закончился.
    if (npc->winningMotive == MOTIVE_FEAR && wolf) {
        int forceRebuild = 0;
        if (g_fearNpc != npc || !g_fearHasWolfPos) {
            g_fearNpc = npc;
            g_fearWolfX = wolf->x;
            g_fearWolfY = wolf->y;
            g_fearHasWolfPos = 1;
            forceRebuild = 1;
        }
        else {
            float wdx = wolf->x - g_fearWolfX;
            float wdy = wolf->y - g_fearWolfY;
            if (wdx * wdx + wdy * wdy >
                FEAR_WOLF_REBUILD_DIST * FEAR_WOLF_REBUILD_DIST) {
                g_fearWolfX = wolf->x;
                g_fearWolfY = wolf->y;
                forceRebuild = 1;
            }
        }
        if (npc->pathCount <= 0 || npc->pathIndex >= npc->pathCount)
            forceRebuild = 1;

        if (forceRebuild)
            Pathfinding_ClearRoute(npc);
    }
    else if (g_fearNpc == npc) {
        g_fearHasWolfPos = 0;
    }

    if (npc->hasTarget) {
        followPathToTarget(npc, npc->targetX, npc->targetY, dt);
    }
    else {
        Movement_SetMode(npc, MOVE_IDLE);
    }
}
