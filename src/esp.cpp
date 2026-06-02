#include "esp.h"
#include "config.h"

bool WorldToScreen(const Vector3& pos, Vector2& screen, float matrix[16], int windowWidth, int windowHeight) {
    float _x = matrix[0] * pos.x + matrix[1] * pos.y + matrix[2] * pos.z + matrix[3];
    float _y = matrix[4] * pos.x + matrix[5] * pos.y + matrix[6] * pos.z + matrix[7];
    float w  = matrix[12] * pos.x + matrix[13] * pos.y + matrix[14] * pos.z + matrix[15];

    if (w < 0.01f) return false;

    float inv_w = 1.0f / w;
    _x *= inv_w;
    _y *= inv_w;

    float x = windowWidth / 2.0f;
    float y = windowHeight / 2.0f;

    x += 0.5f * _x * windowWidth + 0.5f;
    y -= 0.5f * _y * windowHeight + 0.5f;

    screen.x = x;
    screen.y = y;

    return true;
}

inline uintptr_t GetEntityByIndex(uintptr_t entityList, int index) {
    uintptr_t chunk = *(uintptr_t*)(entityList + 8 * (index >> 9) + 16);
    if (!chunk) return 0;
    return *(uintptr_t*)(chunk + 112 * (index & 0x1FF)); // 112 это 0x70
}

void RenderESP(ImDrawList* drawList, int width, int height) {
    uintptr_t clientBase = (uintptr_t)GetModuleHandleA("client.dll");
    if (!clientBase) return;

    float viewMatrix[16];
    __try {
        memcpy(&viewMatrix, (void*)(clientBase + offset::dwViewMatrix), sizeof(viewMatrix));
    } __except(1) {
        return;
    }

    uintptr_t entityList = 0;
    __try {
        entityList = *(uintptr_t*)(clientBase + offset::dwEntityList);
    } __except(1) {}
    
    if (!entityList) return;
    if (!Config::bEspEnabled) return;

    // CS2 Entity Loop (64 players max)
    for (int i = 0; i < 64; i++) {
        __try {
            // 1. Получаем контроллер через правильный размер чанка (0x70 = 112)
            uintptr_t playerController = GetEntityByIndex(entityList, i);
            if (!playerController) continue;

            // 2. Получаем хендл на пешку
            uint32_t playerPawnHandle = *(uint32_t*)(playerController + offset::m_hPlayerPawn);
            if (playerPawnHandle == 0 || playerPawnHandle == 0xFFFFFFFF) continue;

            // 3. Резолвим пешку через ту же функцию
            uintptr_t pCSPlayerPawn = GetEntityByIndex(entityList, playerPawnHandle & 0x7FFF);
            if (!pCSPlayerPawn) continue;

            uintptr_t localPlayerPawn = *(uintptr_t*)(clientBase + offset::dwLocalPlayerPawn);
            // Раскомментировал проверку, чтобы ты не видел бокс на себе
            if (pCSPlayerPawn == localPlayerPawn) continue;

            // 4. Здоровье
            int health = *(int*)(pCSPlayerPawn + offset::m_iHealth);
            if (health <= 0 || health > 100) continue;

            // 5. Координаты напрямую из пешки (как в твоем C# коде m_vecAbsOrigin = 0x1390)
            // Но мы будем читать из pGameSceneNode, так как в CS2 m_vOldOrigin может лагать
            uintptr_t pGameSceneNode = *(uintptr_t*)(pCSPlayerPawn + offset::m_pGameSceneNode);
            if (!pGameSceneNode) continue;

            Vector3 origin = *(Vector3*)(pGameSceneNode + offset::m_vecAbsOrigin); // 0xC8
            
            // Если координаты нулевые, игнорируем (игрок еще не заспавнился)
            if (origin.x == 0.0f && origin.y == 0.0f && origin.z == 0.0f) continue;
            
            Vector3 head = { origin.x, origin.y, origin.z + 72.0f }; 

            
            Vector2 screenOrigin, screenHead;
            
                // Отрисовка
                if (WorldToScreen(origin, screenOrigin, viewMatrix, width, height) &&
                    WorldToScreen(head, screenHead, viewMatrix, width, height)) {
                    
                    float boxHeight = screenOrigin.y - screenHead.y;
                    float boxWidth = boxHeight / 2.0f;
                    
                    if (Config::bEspBox) {
                        // Черная обводка
                        drawList->AddRect(ImVec2(screenHead.x - boxWidth / 2 - 1, screenHead.y - 1), 
                                          ImVec2(screenHead.x + boxWidth / 2 + 1, screenOrigin.y + 1), 
                                          IM_COL32(0, 0, 0, 255));
                                          
                        // Зеленый бокс
                        drawList->AddRect(ImVec2(screenHead.x - boxWidth / 2, screenHead.y), 
                                          ImVec2(screenHead.x + boxWidth / 2, screenOrigin.y), 
                                          IM_COL32(0, 255, 0, 255), 0.0f, 0, 1.5f);
                    }
                                      
                    if (Config::bEspHealth) {
                        // Health bar
                        float barWidth = 4.0f;
                        float barGap = 4.0f;
                        float barLeft = (screenHead.x - boxWidth / 2) - barGap - barWidth;
                        float barRight = (screenHead.x - boxWidth / 2) - barGap;

                        // Черный фон полоски
                        drawList->AddRectFilled(ImVec2(barLeft - 1, screenHead.y - 1), 
                                                ImVec2(barRight + 1, screenOrigin.y + 1), 
                                                IM_COL32(0, 0, 0, 200));

                        // Сама полоска
                        float hpPerc = health / 100.f;
                        float barHeight = boxHeight * hpPerc;
                        float barTop = screenOrigin.y - barHeight;
                        
                        drawList->AddRectFilled(ImVec2(barLeft, barTop), 
                                                ImVec2(barRight, screenOrigin.y), 
                                                IM_COL32((int)((1.0f - hpPerc) * 255), (int)(hpPerc * 255), 0, 255));
                    }
                }
        } __except(1) {
            continue;
        }
    }
}
