#pragma once

#include <windows.h>
#include <d3d11.h>
#include <stdint.h>
#include "imgui/imgui.h"
#include "imgui/imgui_impl_win32.h"
#include "imgui/imgui_impl_dx11.h"

// --- ХАРДКОД ОФФСЕТЫ (обновлять из cs2-dumper) ---
namespace offset {
    constexpr ptrdiff_t dwEntityList = 0x24E5590;
    constexpr ptrdiff_t dwViewMatrix = 0x2344B30;
    constexpr ptrdiff_t dwLocalPlayerPawn = 0x233F698;

    constexpr ptrdiff_t m_hPlayerPawn = 0x90C;
    constexpr ptrdiff_t m_iHealth = 0x34C;
    constexpr ptrdiff_t m_iTeamNum = 0x3EB;
    constexpr ptrdiff_t m_vOldOrigin = 0x1390;
    constexpr ptrdiff_t m_pGameSceneNode = 0x330;
    constexpr ptrdiff_t m_vecAbsOrigin = 0xC8;
}

struct Vector3 {
    float x, y, z;
};

struct Vector2 {
    float x, y;
};

// Функция перевода 3D координат в 2D (экранные)
bool WorldToScreen(const Vector3& pos, Vector2& screen, float matrix[16], int windowWidth, int windowHeight);

// Основная функция отрисовки ESP
void RenderESP(ImDrawList* drawList, int windowWidth, int windowHeight);
