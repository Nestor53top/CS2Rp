#include "gui.h"
#include "config.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include <map>

void GUI_Init() {
    ImGuiStyle& style = ImGui::GetStyle();
    
    // Черно-красная тема
    style.Colors[ImGuiCol_WindowBg] = ImColor(15, 15, 15, 240);
    style.Colors[ImGuiCol_Border] = ImColor(255, 0, 0, 255);
    style.Colors[ImGuiCol_FrameBg] = ImColor(25, 25, 25, 255);
    style.Colors[ImGuiCol_FrameBgHovered] = ImColor(45, 20, 20, 255);
    style.Colors[ImGuiCol_FrameBgActive] = ImColor(70, 20, 20, 255);
    style.Colors[ImGuiCol_TitleBg] = ImColor(10, 10, 10, 255);
    style.Colors[ImGuiCol_TitleBgActive] = ImColor(255, 0, 0, 255);
    style.Colors[ImGuiCol_CheckMark] = ImColor(255, 0, 0, 255);
    style.Colors[ImGuiCol_SliderGrab] = ImColor(255, 0, 0, 255);
    style.Colors[ImGuiCol_SliderGrabActive] = ImColor(200, 0, 0, 255);
    style.Colors[ImGuiCol_Button] = ImColor(25, 25, 25, 255);
    style.Colors[ImGuiCol_ButtonHovered] = ImColor(255, 0, 0, 150);
    style.Colors[ImGuiCol_ButtonActive] = ImColor(255, 0, 0, 255);
    style.Colors[ImGuiCol_Header] = ImColor(255, 0, 0, 150);
    style.Colors[ImGuiCol_HeaderHovered] = ImColor(255, 0, 0, 200);
    style.Colors[ImGuiCol_HeaderActive] = ImColor(255, 0, 0, 255);

    style.WindowRounding = 6.0f;
    style.FrameRounding = 3.0f;
    style.WindowBorderSize = 1.0f;
}

// Кастомная кнопка-таб с анимацией сплющивания
bool AnimatedTab(const char* label, bool selected, ImVec2 size) {
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems) return false;

    ImGuiID id = window->GetID(label);
    ImVec2 pos = window->DC.CursorPos;
    ImRect bb(pos, ImVec2(pos.x + size.x, pos.y + size.y));
    ImGui::ItemSize(size);
    if (!ImGui::ItemAdd(bb, id)) return false;

    bool hovered, held;
    bool pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held);

    // Статическая мапа для хранения состояния анимации каждой кнопки
    static std::map<ImGuiID, float> animations;
    float& anim = animations[id];
    if (anim == 0.0f) anim = 1.0f; // Инициализация

    // Логика сплющивания: если зажата мышь - 0.85 (сжата), иначе 1.0 (нормальная)
    float target = (held && hovered) ? 0.85f : 1.0f;
    anim = ImLerp(anim, target, ImGui::GetIO().DeltaTime * 15.0f);

    // Вычисляем размер с учетом анимации от центра
    ImVec2 center = bb.GetCenter();
    ImVec2 halfSize = ImVec2((size.x * 0.5f) * anim, (size.y * 0.5f) * anim);
    ImRect renderRect(ImVec2(center.x - halfSize.x, center.y - halfSize.y), ImVec2(center.x + halfSize.x, center.y + halfSize.y));

    // Цвета
    ImU32 col = selected ? IM_COL32(200, 20, 20, 255) : (hovered ? IM_COL32(50, 20, 20, 255) : IM_COL32(25, 25, 25, 255));
    window->DrawList->AddRectFilled(renderRect.Min, renderRect.Max, col, 4.0f);
    
    // Текст по центру
    ImVec2 textSize = ImGui::CalcTextSize(label);
    window->DrawList->AddText(ImVec2(center.x - textSize.x * 0.5f, center.y - textSize.y * 0.5f), IM_COL32(255, 255, 255, 255), label);

    return pressed;
}

void GUI_Render() {
    // Включаем курсор, когда меню открыто
    ImGui::GetIO().MouseDrawCursor = Config::bMenuOpen;

    if (!Config::bMenuOpen) return;

    ImGui::SetNextWindowSize(ImVec2(600, 400), ImGuiCond_FirstUseEver);
    ImGui::Begin("Fox CS2 ESP", &Config::bMenuOpen, ImGuiWindowFlags_NoCollapse);

    static int activeTab = 0;

    // Левая панель с вкладками
    ImGui::BeginChild("Tabs", ImVec2(130, 0), true);
    if (AnimatedTab("Visuals", activeTab == 0, ImVec2(110, 40))) activeTab = 0;
    ImGui::Spacing();
    if (AnimatedTab("Misc", activeTab == 1, ImVec2(110, 40))) activeTab = 1;
    ImGui::Spacing();
    if (AnimatedTab("Settings", activeTab == 2, ImVec2(110, 40))) activeTab = 2;
    ImGui::EndChild();

    ImGui::SameLine();

    // Правая панель с контентом
    ImGui::BeginChild("Content", ImVec2(0, 0), true);
    if (activeTab == 0) {
        ImGui::Text("ESP Settings");
        ImGui::Separator();
        ImGui::Spacing();
        ImGui::Checkbox("Enable ESP Master", &Config::bEspEnabled);
        ImGui::Checkbox("Draw Box", &Config::bEspBox);
        ImGui::Checkbox("Draw Health Bar", &Config::bEspHealth);
    } else if (activeTab == 1) {
        ImGui::Text("Miscellaneous");
        ImGui::Separator();
        ImGui::Spacing();
        ImGui::Text("Future features will go here...");
    } else if (activeTab == 2) {
        ImGui::Text("Menu Settings");
        ImGui::Separator();
        ImGui::Spacing();
        ImGui::Text("Press INSERT to toggle the menu.");
        ImGui::Text("Press DELETE to unload the cheat.");
    }
    ImGui::EndChild();

    ImGui::End();
}
