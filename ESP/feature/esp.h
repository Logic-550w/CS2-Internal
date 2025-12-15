#pragma once
#include <Windows.h>
#include <cstdint>
#include <vector>
#include <optional>
#include "../utils/Vector.h"
#include "../imgui_d11/imgui.h"

// --- 声明函数 ---
uintptr_t GetBaseEntity(int index, uintptr_t client);
uintptr_t GetBaseEntityFromHandle(uint32_t uHandle, uintptr_t client);
bool WorldToScreen(Vector3 pWorldPos, Vector3& pScreenPos, float* pMatrixPtr, const FLOAT pWinWidth, const FLOAT pWinHeight);
Vector3 BonePos(uintptr_t addr, int32_t index);
std::optional<Vector3> GetEyePos(uintptr_t addr) noexcept;
void ApplyGlow(uintptr_t pawn);
void draw_esp();

void Bone_Start(uintptr_t pawn, ImColor BoneColor, float* Matrix);
void DrawLine(std::vector<Vector3> list, ImColor Color, float* Matrix);

// --- 定义骨骼枚举 (只在这里定义一次) ---
namespace Bone_Base {
    enum BoneIndex {
        head = 6,
        neck_0 = 5,
        spine_1 = 4,
        spine_2 = 2,
        pelvis = 0,
        arm_upper_L = 8,
        arm_lower_L = 9,
        hand_L = 10,
        arm_upper_R = 13,
        arm_lower_R = 14,
        hand_R = 15,
        leg_upper_L = 22,
        leg_lower_L = 23,
        ankle_L = 24,
        leg_upper_R = 25,
        leg_lower_R = 26,
        ankle_R = 27,
    };
}

// --- 声明全局变量 (加上 extern) ---
extern std::vector<Vector3> BoneDrawList;