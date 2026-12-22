#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <math.h>
#include "GameAI.h"

#pragma comment(lib, "comctl32.lib")

#define BTN_RESTART_ID 101

static HWND g_hwnd = NULL;
static HWND g_hSlider = NULL;
static HWND g_hBtnRestart = NULL;
static HDC g_hdcMem = NULL;
static HBITMAP g_hbmMem = NULL;
static int g_width = 800;
static int g_height = 600;
static float g_timeScale = 1.0f;
static LARGE_INTEGER g_lastTime;
static LARGE_INTEGER g_freq;

static GameAI_NpcData g_npcs[2];
static GameAI_Object g_objects[3];

static void CreateBackBuffer(HDC hdc) {
    if (g_hdcMem) { DeleteDC(g_hdcMem); g_hdcMem = NULL; }
    if (g_hbmMem) { DeleteObject(g_hbmMem); g_hbmMem = NULL; }
    g_hdcMem = CreateCompatibleDC(hdc);
    g_hbmMem = CreateCompatibleBitmap(hdc, g_width, g_height);
    SelectObject(g_hdcMem, g_hbmMem);
}

static void DestroyBackBuffer() {
    if (g_hdcMem) { DeleteDC(g_hdcMem); g_hdcMem = NULL; }
    if (g_hbmMem) { DeleteObject(g_hbmMem); g_hbmMem = NULL; }
}

static const wchar_t* motiveName(int m) {
    switch (m) {
    case MOTIVE_CURIOSITY:   return L"CURIOSITY";
    case MOTIVE_HUNGER:      return L"HUNGER";
    case MOTIVE_THIRST:      return L"THIRST";
    case MOTIVE_TEMPERATURE: return L"TEMP";
    case MOTIVE_FEAR:        return L"FEAR";
    default:                 return L"NONE";
    }
}

static void DrawDashedCircle(HDC hdc, int cx, int cy, int radius, COLORREF color) {
    HPEN pen = CreatePen(PS_DOT, 1, color);
    HPEN old = (HPEN)SelectObject(hdc, pen);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Ellipse(hdc, cx - radius, cy - radius, cx + radius, cy + radius);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, old);
    DeleteObject(pen);
}

static void Render(HDC hdc) {
    RECT bgRect = { 0, 0, g_width, g_height };
    HBRUSH bgBrush = CreateSolidBrush(RGB(25, 25, 35));
    FillRect(hdc, &bgRect, bgBrush);
    DeleteObject(bgBrush);

    // Внешние стены
    HPEN roomPen = CreatePen(PS_SOLID, 4, RGB(120, 120, 140));
    SelectObject(hdc, roomPen);
    MoveToEx(hdc, 0, 0, NULL);
    LineTo(hdc, g_width, 0);
    LineTo(hdc, g_width, g_height);
    LineTo(hdc, 0, g_height);
    LineTo(hdc, 0, 0);
    DeleteObject(roomPen);

    // Внутренние препятствия
    int obsCount = GameAI_GetObstacleCount();
    HBRUSH wallBrush = CreateSolidBrush(RGB(90, 90, 110));
    HPEN wallPen = CreatePen(PS_SOLID, 1, RGB(140, 140, 160));
    SelectObject(hdc, wallBrush);
    SelectObject(hdc, wallPen);
    for (int i = 0; i < obsCount; i++) {
        GameAI_Rect r;
        GameAI_GetObstacle(i, &r);
        Rectangle(hdc, (int)r.x, (int)r.y, (int)(r.x + r.w), (int)(r.y + r.h));
    }
    DeleteObject(wallBrush);
    DeleteObject(wallPen);

    // Объекты мира
    int objCount = GameAI_GetWorldObjectCount();
    for (int i = 0; i < objCount; i++) {
        GameAI_Object obj;
        GameAI_GetWorldObject(i, &obj);
        if (obj.type == OBJ_HOME) {
            HBRUSH hb = CreateSolidBrush(RGB(50, 90, 110));
            HPEN hp = CreatePen(PS_SOLID, 2, RGB(100, 180, 220));
            SelectObject(hdc, hb);
            SelectObject(hdc, hp);
            Ellipse(hdc, (int)(obj.x - obj.radius), (int)(obj.y - obj.radius),
                (int)(obj.x + obj.radius), (int)(obj.y + obj.radius));
            DeleteObject(hb);
            DeleteObject(hp);
            DrawDashedCircle(hdc, (int)obj.x, (int)obj.y, 120, RGB(120, 120, 160));
        }
        else if (obj.type == OBJ_FOOD) {
            HBRUSH hb = CreateSolidBrush(RGB(60, 180, 80));
            HPEN hp = CreatePen(PS_SOLID, 1, RGB(150, 255, 150));
            SelectObject(hdc, hb);
            SelectObject(hdc, hp);
            Ellipse(hdc, (int)(obj.x - 8), (int)(obj.y - 8),
                (int)(obj.x + 8), (int)(obj.y + 8));
            DeleteObject(hb);
            DeleteObject(hp);
        }
        else if (obj.type == OBJ_WATER) {
            HBRUSH hb = CreateSolidBrush(RGB(60, 110, 220));
            HPEN hp = CreatePen(PS_SOLID, 1, RGB(150, 200, 255));
            SelectObject(hdc, hb);
            SelectObject(hdc, hp);
            Ellipse(hdc, (int)(obj.x - 8), (int)(obj.y - 8),
                (int)(obj.x + 8), (int)(obj.y + 8));
            DeleteObject(hb);
            DeleteObject(hp);
        }
    }

    // Память мира человека
    int memCols = 0, memRows = 0;
    GameAI_GetMemoryGridSize(&memCols, &memRows);
    float cellSize = GameAI_GetMemoryCellSize();

    for (int row = 0; row < memRows; row++) {
        for (int col = 0; col < memCols; col++) {
            GameAI_CellInfo cell;
            if (!GameAI_GetNpcMemoryCell(0, col, row, &cell)) continue;
            if (cell.type == GAMEAI_CELL_UNKNOWN && cell.freshness <= 0.0f) continue;

            int x = (int)(col * cellSize);
            int y = (int)(row * cellSize);
            int sz = (int)cellSize;
            int alpha = (int)(cell.freshness * 160.0f);
            if (alpha <= 0) continue;

            if (cell.type == GAMEAI_CELL_FREE) {
                HBRUSH b = CreateSolidBrush(RGB(20, 50 + alpha / 2, 30));
                RECT r = { x + 1, y + 1, x + sz - 1, y + sz - 1 };
                FillRect(hdc, &r, b);
                DeleteObject(b);
            }
            else if (cell.type == GAMEAI_CELL_WALL) {
                HBRUSH b = CreateSolidBrush(RGB(70 + alpha / 2, 20, 20));
                RECT r = { x + 1, y + 1, x + sz - 1, y + sz - 1 };
                FillRect(hdc, &r, b);
                DeleteObject(b);
            }
        }
    }

    // NPC: 0 — человек, 1 — волк
    for (int i = 0; i < 2; i++) {
        GameAI_NpcState st;
        GameAI_GetNpcState(i, &st);

        float fovAngle = 0.0f, fovRange = 0.0f;
        GameAI_GetNpcFov(i, &fovAngle, &fovRange);

        HPEN fovPen = CreatePen(PS_SOLID, 1, RGB(60, 140, 200));
        SelectObject(hdc, fovPen);
        float half = fovAngle * 0.5f;
        MoveToEx(hdc, (int)st.x, (int)st.y, NULL);
        LineTo(hdc, (int)(st.x + cosf(st.angle - half) * fovRange),
            (int)(st.y + sinf(st.angle - half) * fovRange));
        MoveToEx(hdc, (int)st.x, (int)st.y, NULL);
        LineTo(hdc, (int)(st.x + cosf(st.angle + half) * fovRange),
            (int)(st.y + sinf(st.angle + half) * fovRange));
        DeleteObject(fovPen);

        if (i == 0) {
            int mCount = GameAI_GetNpcMagnetCount();
            for (int m = 0; m < mCount; m++) {
                float strength = GameAI_GetNpcMagnetStrength(0, m);
                float ang = GameAI_GetNpcMagnetAngle(0, m);
                int len = (int)(GAMEAI_CURIOSITY_RADIUS * (0.3f + 0.7f * strength));
                int bright = (int)(60 + 180 * strength);
                HPEN mp = CreatePen(PS_SOLID, 1, RGB(bright, bright, 40));
                SelectObject(hdc, mp);
                MoveToEx(hdc, (int)st.x, (int)st.y, NULL);
                LineTo(hdc, (int)(st.x + cosf(ang) * len),
                    (int)(st.y + sinf(ang) * len));
                DeleteObject(mp);
            }
        }

        BOOL isWolf = (i == 1);
        HBRUSH npcBrush = CreateSolidBrush(isWolf ? RGB(200, 60, 60) : RGB(80, 180, 255));
        HPEN npcPen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
        SelectObject(hdc, npcBrush);
        SelectObject(hdc, npcPen);

        if (isWolf) {
            POINT pts[3];
            pts[0].x = (int)(st.x + cosf(st.angle) * 16);
            pts[0].y = (int)(st.y + sinf(st.angle) * 16);
            pts[1].x = (int)(st.x + cosf(st.angle + 2.4f) * 14);
            pts[1].y = (int)(st.y + sinf(st.angle + 2.4f) * 14);
            pts[2].x = (int)(st.x + cosf(st.angle - 2.4f) * 14);
            pts[2].y = (int)(st.y + sinf(st.angle - 2.4f) * 14);
            Polygon(hdc, pts, 3);
        }
        else {
            Ellipse(hdc, (int)(st.x - 12), (int)(st.y - 12),
                (int)(st.x + 12), (int)(st.y + 12));
            MoveToEx(hdc, (int)st.x, (int)st.y, NULL);
            LineTo(hdc, (int)(st.x + cosf(st.angle) * 20),
                (int)(st.y + sinf(st.angle) * 20));
        }
        DeleteObject(npcBrush);
        DeleteObject(npcPen);

        float curiosity = GameAI_GetNpcCuriosity(i);
        int mode = GameAI_GetNpcMode(i);
        const wchar_t* modeText = L"IDLE";
        if (mode == STATE_EXPLORE) modeText = L"EXPLORE";
        else if (mode == STATE_TURN) modeText = L"TURN";
        else if (mode == STATE_BYPASS) modeText = L"BYPASS";

        wchar_t statusBuf[64];
        swprintf_s(statusBuf, L"%s %d%%", modeText, (int)(curiosity * 100.0f));
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(230, 230, 230));
        TextOutW(hdc, (int)st.x - 30, (int)st.y - 30, statusBuf, (int)wcslen(statusBuf));
    }

    // Панель шкал человека
    float hp = 0, sat = 0, th = 0, temp = 0, comp = 0;
    GameAI_GetNpcScales(0, &hp, &sat, &th, &temp, &comp);
    int motive = GameAI_GetNpcWinningMotive(0);
    float weight = GameAI_GetNpcWinningWeight(0);
    float cur = GameAI_GetNpcCuriosity(0);

    int px = 10, py = 10;
    int lineH = 18;
    wchar_t buf[128];

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(220, 220, 220));

    swprintf_s(buf, L"HP: %.2f", hp);           TextOutW(hdc, px, py, buf, (int)wcslen(buf)); py += lineH;
    swprintf_s(buf, L"Food: %.2f", sat);        TextOutW(hdc, px, py, buf, (int)wcslen(buf)); py += lineH;
    swprintf_s(buf, L"Water: %.2f", th);        TextOutW(hdc, px, py, buf, (int)wcslen(buf)); py += lineH;
    swprintf_s(buf, L"Temp: %.2f", temp);       TextOutW(hdc, px, py, buf, (int)wcslen(buf)); py += lineH;
    swprintf_s(buf, L"Fear/Brave: %.2f", comp); TextOutW(hdc, px, py, buf, (int)wcslen(buf)); py += lineH;
    swprintf_s(buf, L"Curiosity: %.2f", cur);   TextOutW(hdc, px, py, buf, (int)wcslen(buf)); py += lineH;

    SetTextColor(hdc, RGB(255, 220, 120));
    swprintf_s(buf, L"WIN: %s (%.2f)", motiveName(motive), weight);
    TextOutW(hdc, px, py, buf, (int)wcslen(buf));

    swprintf_s(buf, L"Time: x%.1f", g_timeScale);
    SetTextColor(hdc, RGB(255, 255, 255));
    TextOutW(hdc, g_width - 120, 10, buf, (int)wcslen(buf));

    if (GameAI_IsSimulationOver()) {
        SetTextColor(hdc, RGB(255, 80, 80));
        const wchar_t* overText = L"SIMULATION OVER — WOLF CAUGHT HUMAN";
        TextOutW(hdc, g_width / 2 - 180, g_height / 2, overText, (int)wcslen(overText));
    }
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        HDC hdc = GetDC(hwnd);
        CreateBackBuffer(hdc);
        ReleaseDC(hwnd, hdc);
        QueryPerformanceFrequency(&g_freq);
        QueryPerformanceCounter(&g_lastTime);

        g_hSlider = CreateWindowExW(
            0, TRACKBAR_CLASSW, L"",
            WS_CHILD | WS_VISIBLE | TBS_HORZ | TBS_AUTOTICKS,
            10, g_height - 40, 300, 30,
            hwnd, (HMENU)100, GetModuleHandleW(NULL), NULL
        );
        SendMessageW(g_hSlider, TBM_SETRANGE, TRUE, MAKELONG(1, 20));
        SendMessageW(g_hSlider, TBM_SETPOS, TRUE, 1);

        g_hBtnRestart = CreateWindowExW(
            0, L"BUTTON", L"Restart",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            400, g_height - 40, 100, 30,
            hwnd, (HMENU)BTN_RESTART_ID, GetModuleHandleW(NULL), NULL
        );
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        if (g_hdcMem) {
            Render(g_hdcMem);
            BitBlt(hdc, 0, 0, g_width, g_height, g_hdcMem, 0, 0, SRCCOPY);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_HSCROLL: {
        if ((HWND)lParam == g_hSlider) {
            int pos = (int)SendMessageW(g_hSlider, TBM_GETPOS, 0, 0);
            g_timeScale = (float)pos;
        }
        return 0;
    }
    case WM_COMMAND: {
        if (LOWORD(wParam) == BTN_RESTART_ID) {
            // Сброс симуляции
            for (int i = 0; i < 2; i++) {
                ZeroMemory(&g_npcs[i], sizeof(GameAI_NpcData));
            }
            g_npcs[0].role = ROLE_HUMAN;
            g_npcs[0].x = 120.0f; g_npcs[0].y = 120.0f; g_npcs[0].angle = 0.0f;
            g_npcs[0].health = 1.0f; g_npcs[0].satiety = 0.5f; g_npcs[0].thirst = 0.5f;
            g_npcs[0].temperature = 0.0f; g_npcs[0].composure = 0.0f; g_npcs[0].curiosity = 0.0f;
            g_npcs[0].mode = STATE_IDLE; g_npcs[0].movementMode = MOVE_IDLE;

            g_npcs[1].role = ROLE_WOLF;
            g_npcs[1].x = 680.0f; g_npcs[1].y = 520.0f; g_npcs[1].angle = 3.14159f;

            GameAI_ResetSimulation();
        }
        return 0;
    }
    case WM_TIMER: {
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        float dt = (float)(now.QuadPart - g_lastTime.QuadPart) / (float)g_freq.QuadPart;
        g_lastTime = now;
        if (dt > 0.1f) dt = 0.1f;

        float scaledDt = dt * g_timeScale;
        if (scaledDt > 0.25f) scaledDt = 0.25f;

        if (!GameAI_IsSimulationOver()) {
            GameAI_Update(scaledDt);
        }
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    }
    case WM_SIZE: {
        g_width = LOWORD(lParam);
        g_height = HIWORD(lParam);
        if (g_width > 0 && g_height > 0) {
            HDC hdc = GetDC(hwnd);
            CreateBackBuffer(hdc);
            ReleaseDC(hwnd, hdc);
            if (g_hSlider) {
                SetWindowPos(g_hSlider, NULL, 10, g_height - 40, 300, 30, SWP_NOZORDER);
            }
            if (g_hBtnRestart) {
                SetWindowPos(g_hBtnRestart, NULL, 400, g_height - 40, 100, 30, SWP_NOZORDER);
            }
        }
        return 0;
    }
    case WM_DESTROY:
        DestroyBackBuffer();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void InitNpcData(GameAI_NpcData* n, int role, float x, float y, float angle) {
    ZeroMemory(n, sizeof(GameAI_NpcData));
    n->role = role;
    n->x = x;
    n->y = y;
    n->angle = angle;

    n->health = 1.0f;
    n->satiety = 0.5f;
    n->thirst = 0.5f;
    n->temperature = 0.0f;
    n->composure = 0.0f;
    n->curiosity = 0.0f;

    n->winningMotive = MOTIVE_NONE;
    n->winningWeight = 0.0f;

    n->mode = STATE_IDLE;
    n->movementMode = MOVE_IDLE;
    n->lockedTurnDir = 0;
    n->hasTarget = 0;
    n->targetCol = -1;
    n->targetRow = -1;
    n->targetX = x;
    n->targetY = y;
    n->bypassTimer = 0.0f;

    for (int k = 0; k < GAMEAI_MEMORY_MAX_CELLS; k++) {
        n->cellType[k] = GAMEAI_CELL_UNKNOWN;
        n->cellFresh[k] = 0.0f;
    }
    for (int m = 0; m < GAMEAI_MAGNET_COUNT; m++) {
        n->magnetStrength[m] = 0.0f;
    }
    for (int o = 0; o < GAMEAI_OBJECT_MEMORY_MAX; o++) {
        n->objMem[o].type = OBJ_NONE;
        n->objMem[o].known = 0;
    }
    for (int a = 0; a < GAMEAI_AI_IMPULSE_COUNT; a++) {
        n->aiImpulse[a] = 0.0f;
    }
}

int WINAPI WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int nCmdShow) {
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_BAR_CLASSES };
    InitCommonControlsEx(&icc);

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = L"CheloparkWindow";
    wc.hbrBackground = NULL;

    RegisterClassW(&wc);

    RECT rc = { 0, 0, 800, 600 };
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);

    g_hwnd = CreateWindowExW(
        0, L"CheloparkWindow", L"Chelopark + GameAI (Stage 3: Human + Wolf)",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rc.right - rc.left, rc.bottom - rc.top,
        NULL, NULL, hInstance, NULL
    );

    ShowWindow(g_hwnd, nCmdShow);
    UpdateWindow(g_hwnd);

    float roomLeft = 0, roomTop = 0, roomRight = 800, roomBottom = 600;

    GameAI_Rect obstacles[2] = {
        { 150, 250, 100, 100 },   // слева от центра
        { 550, 250, 100, 100 }    // справа от центра
    };

    GameAI_Init(roomLeft, roomTop, roomRight, roomBottom, obstacles, 2);

    // Дом — по центру карты; Вода — снизу справа; Еда — снизу слева
    g_objects[0].type = OBJ_HOME;  g_objects[0].x = 400.0f; g_objects[0].y = 300.0f; g_objects[0].radius = 55.0f;
    g_objects[1].type = OBJ_FOOD;  g_objects[1].x = 120.0f; g_objects[1].y = 500.0f; g_objects[1].radius = 0.0f;
    g_objects[2].type = OBJ_WATER; g_objects[2].x = 680.0f; g_objects[2].y = 500.0f; g_objects[2].radius = 0.0f;
    GameAI_SetWorldObjects(g_objects, 3);

    InitNpcData(&g_npcs[0], ROLE_HUMAN, 120.0f, 120.0f, 0.0f);
    InitNpcData(&g_npcs[1], ROLE_WOLF, 680.0f, 520.0f, 3.14159f);

    GameAI_RegisterNpc(0, &g_npcs[0]);
    GameAI_RegisterNpc(1, &g_npcs[1]);

    SetTimer(g_hwnd, 1, 16, NULL);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return 0;
}