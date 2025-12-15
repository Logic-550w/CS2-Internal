#include "Windows.h"
#include <cstdint>
#include "../cs2 dumper/offsets.hpp"
#include "../cs2 dumper/client_dll.hpp"
#include "../utils/Vector.h"
#include "../imgui_d11/imgui.h"
#include <optional>
#include <cmath>
#include "../gui/gui.h"
#include "esp.h" // 包含头文件，就能看到 BoneIndex 了
#include <vector>

#define M_PI 3.14159265358979323846f

// [这里] 定义全局变量实体
std::vector<Vector3> BoneDrawList;

// --- 基础函数 ---
uintptr_t GetBaseEntity(int index, uintptr_t client) {
    auto entListBase = *reinterpret_cast<std::uintptr_t*>(client + cs2_dumper::offsets::client_dll::dwEntityList);
    if (entListBase == 0) return 0;
    auto entitylistbase = *reinterpret_cast<std::uintptr_t*>(entListBase + 0x8 * (index >> 9) + 16);
    if (entitylistbase == 0) return 0;
    return *reinterpret_cast<std::uintptr_t*>(entitylistbase + (0x70 * (index & 0x1FF)));
}

uintptr_t GetBaseEntityFromHandle(uint32_t uHandle, uintptr_t client) {
    auto entListBase = *reinterpret_cast<std::uintptr_t*>(client + cs2_dumper::offsets::client_dll::dwEntityList);
    if (entListBase == 0) return 0;
    const int nIndex = uHandle & 0x7FFF;
    auto entitylistbase = *reinterpret_cast<std::uintptr_t*>(entListBase + 8 * (nIndex >> 9) + 16);
    if (entitylistbase == 0) return 0;
    return *reinterpret_cast<std::uintptr_t*>(entitylistbase + 0x70 * (nIndex & 0x1FF));
}

bool WorldToScreen(Vector3 pWorldPos, Vector3& pScreenPos, float* pMatrixPtr, const FLOAT pWinWidth, const FLOAT pWinHeight) {
    float matrix2[4][4];
    memcpy(matrix2, pMatrixPtr, 16 * sizeof(float));
    const float mX{ pWinWidth / 2 };
    const float mY{ pWinHeight / 2 };
    const float w{ matrix2[3][0] * pWorldPos.x + matrix2[3][1] * pWorldPos.y + matrix2[3][2] * pWorldPos.z + matrix2[3][3] };
    if (w < 0.01f) return false;
    const float x{ matrix2[0][0] * pWorldPos.x + matrix2[0][1] * pWorldPos.y + matrix2[0][2] * pWorldPos.z + matrix2[0][3] };
    const float y{ matrix2[1][0] * pWorldPos.x + matrix2[1][1] * pWorldPos.y + matrix2[1][2] * pWorldPos.z + matrix2[1][3] };
    pScreenPos.x = (mX + mX * x / w);
    pScreenPos.y = (mY - mY * y / w);
    pScreenPos.z = 0;
    return true;
}

Vector3 BonePos(uintptr_t addr, int32_t index) {
    uintptr_t gameSceneNode = *reinterpret_cast<uintptr_t*>(addr + cs2_dumper::schemas::client_dll::C_BaseEntity::m_pGameSceneNode);
    if (!gameSceneNode) return Vector3();
    auto BoneArray = cs2_dumper::schemas::client_dll::CSkeletonInstance::m_modelState + 0x80;
    uintptr_t boneArrayPtr = *reinterpret_cast<uintptr_t*>(gameSceneNode + BoneArray);
    if (!boneArrayPtr) return Vector3();
    return *reinterpret_cast<Vector3*>(boneArrayPtr + index * 32);
}

void DrawLine(std::vector<Vector3> list, ImColor Color, float* Matrix) {
    Vector3 drawpos;
    std::vector<Vector3>Drawlist{};
    for (int i = 0; i < list.size(); ++i) {
        if (!WorldToScreen(list[i], drawpos, Matrix, ImGui::GetIO().DisplaySize.x, ImGui::GetIO().DisplaySize.y))
            continue;
        Drawlist.push_back(drawpos);
    }
    for (int i = 1; i < Drawlist.size(); ++i) {
        ImGui::GetBackgroundDrawList()->AddLine(ImVec2(Drawlist[i].x, Drawlist[i].y), ImVec2(Drawlist[i - 1].x, Drawlist[i - 1].y), Color);
    }
}


void Bone_Start(uintptr_t pawn, ImColor BoneColor, float* Matrix) {
    BoneDrawList.clear();
    BoneDrawList.push_back(BonePos(pawn, Bone_Base::BoneIndex::head));
    BoneDrawList.push_back(BonePos(pawn, Bone_Base::BoneIndex::neck_0));
    BoneDrawList.push_back(BonePos(pawn, Bone_Base::BoneIndex::spine_2));
    BoneDrawList.push_back(BonePos(pawn, Bone_Base::BoneIndex::pelvis));
    DrawLine(BoneDrawList, BoneColor, Matrix);

    BoneDrawList.clear();
    BoneDrawList.push_back(BonePos(pawn, Bone_Base::BoneIndex::neck_0));
    BoneDrawList.push_back(BonePos(pawn, Bone_Base::BoneIndex::arm_upper_L));
    BoneDrawList.push_back(BonePos(pawn, Bone_Base::BoneIndex::arm_lower_L));
    BoneDrawList.push_back(BonePos(pawn, Bone_Base::BoneIndex::hand_L));
    DrawLine(BoneDrawList, BoneColor, Matrix);

    BoneDrawList.clear();
    BoneDrawList.push_back(BonePos(pawn, Bone_Base::BoneIndex::neck_0));
    BoneDrawList.push_back(BonePos(pawn, Bone_Base::BoneIndex::arm_upper_R));
    BoneDrawList.push_back(BonePos(pawn, Bone_Base::BoneIndex::arm_lower_R));
    BoneDrawList.push_back(BonePos(pawn, Bone_Base::BoneIndex::hand_R));
    DrawLine(BoneDrawList, BoneColor, Matrix);

    BoneDrawList.clear();
    BoneDrawList.push_back(BonePos(pawn, Bone_Base::BoneIndex::pelvis));
    BoneDrawList.push_back(BonePos(pawn, Bone_Base::BoneIndex::leg_upper_L));
    BoneDrawList.push_back(BonePos(pawn, Bone_Base::BoneIndex::leg_lower_L));
    BoneDrawList.push_back(BonePos(pawn, Bone_Base::BoneIndex::ankle_L));
    DrawLine(BoneDrawList, BoneColor, Matrix);

    BoneDrawList.clear();
    BoneDrawList.push_back(BonePos(pawn, Bone_Base::BoneIndex::pelvis));
    BoneDrawList.push_back(BonePos(pawn, Bone_Base::BoneIndex::leg_upper_R));
    BoneDrawList.push_back(BonePos(pawn, Bone_Base::BoneIndex::leg_lower_R));
    BoneDrawList.push_back(BonePos(pawn, Bone_Base::BoneIndex::ankle_R));
    DrawLine(BoneDrawList, BoneColor, Matrix);
}

std::optional<Vector3> GetEyePos(uintptr_t addr)  noexcept {
    auto* Origin = reinterpret_cast<Vector3*>(addr + cs2_dumper::schemas::client_dll::C_BasePlayerPawn::m_vOldOrigin);
    auto* ViewOffset = reinterpret_cast<Vector3*>(addr + cs2_dumper::schemas::client_dll::C_BaseModelEntity::m_vecViewOffset);
    Vector3 LocalEye = *Origin + *ViewOffset;
    if (!std::isfinite(LocalEye.x) || !std::isfinite(LocalEye.y) || !std::isfinite(LocalEye.z)) return std::nullopt;
    return LocalEye;
}

void ApplyGlow(uintptr_t pawn) {
    // 1. 获取 m_Glow 属性地址
    uintptr_t glowOffset = pawn + cs2_dumper::schemas::client_dll::C_BaseModelEntity::m_Glow;

    // 2. 获取阵营 ID (用来判断颜色)
    // 2 = T (匪), 3 = CT (警)
    int teamID = *reinterpret_cast<int*>(pawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iTeamNum);

    // 3. 定义颜色变量
    struct VectorColor { float r, g, b; };      // 浮点数颜色 (0.0 - 1.0)
    struct ByteColor { uint8_t r, g, b, a; };   // 整数颜色 (0 - 255)

    VectorColor vecColor;
    ByteColor byteColor;

    if (teamID == 3) {
        // --- CT (警): 青色 (Cyan) ---
        // RGB: 0, 255, 255
        vecColor = { 0.0f, 1.0f, 1.0f };
        byteColor = { 0, 255, 255, 255 };
    }
    else {
        // --- T (匪): 金黄色 (Gold) ---
        // RGB: 255, 170, 0
        vecColor = { 1.0f, 0.66f, 0.0f };
        byteColor = { 255, 170, 0, 255 };
    }

    // 4. 写入属性
    // 开启发光
    *reinterpret_cast<bool*>(glowOffset + 0x51) = true;
    *reinterpret_cast<bool*>(glowOffset + 0x52) = true; // 透视
    *reinterpret_cast<int32_t*>(glowOffset + 0x30) = 1;

    // 写入颜色
    *reinterpret_cast<VectorColor*>(glowOffset + 0x8) = vecColor;
    *reinterpret_cast<ByteColor*>(glowOffset + 0x40) = byteColor;
}

void draw_esp() {
    const auto client = reinterpret_cast<uintptr_t>(GetModuleHandle(L"client.dll"));
    auto local_ctrl = *reinterpret_cast<uintptr_t*>(client + cs2_dumper::offsets::client_dll::dwLocalPlayerController);
    if (!local_ctrl) return;
    auto local_hpawn = *reinterpret_cast<uint32_t*>(local_ctrl + cs2_dumper::schemas::client_dll::CBasePlayerController::m_hPawn);
    if (local_hpawn == 0xFFFFFFFF) return;
    auto localpawn = GetBaseEntityFromHandle(local_hpawn, client);
    if (!localpawn) return;
    auto localteam = *reinterpret_cast<std::uint32_t*>(localpawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iTeamNum);
    auto Matrix = reinterpret_cast<float*>(client + cs2_dumper::offsets::client_dll::dwViewMatrix);
    static const float w = ImGui::GetIO().DisplaySize.x;
    static const float h = ImGui::GetIO().DisplaySize.y;

    // 自瞄 FOV 圆圈
    if (zeroflick::aimbot::enable && zeroflick::aimbot::drawFov && zeroflick::aimbot::targetMode == 0) {
        float fov = zeroflick::aimbot::fov;
        if (fov < 150.0f) {
            float radius = std::tan(fov * 0.5f * M_PI / 180.0f) / std::tan(90.0f * 0.5f * M_PI / 180.0f) * (w / 2.0f);
            ImGui::GetBackgroundDrawList()->AddCircle(ImVec2(w / 2, h / 2), radius, ImColor(255, 0, 0, 255), 64, 1.0f);
        }
    }

    for (int i = 0; i < 64; ++i) {
        auto player_co = GetBaseEntity(i, client);
        if (!player_co) continue;
        auto player_hpawn = *reinterpret_cast<std::uint32_t*>(player_co + cs2_dumper::schemas::client_dll::CBasePlayerController::m_hPawn);
        if (player_hpawn == 0xFFFFFFFF) continue;
        auto player_pawn = GetBaseEntityFromHandle(player_hpawn, client);
        if (!player_pawn) continue;

        // 排除自己
        if (player_pawn == localpawn) continue;

        auto player_team = *reinterpret_cast<std::uint32_t*>(player_pawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iTeamNum);

        // 队友检查
        if (!zeroflick::visuals::drawTeammates && localteam == player_team) continue;

        auto player_health = *reinterpret_cast<std::uint32_t*>(player_pawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iHealth);
        if (player_health <= 0) continue;

        // 发光
        if (zeroflick::visuals::glow) {
            ApplyGlow(player_pawn);
        }

        auto player_origin = *reinterpret_cast<Vector3*>(player_pawn + cs2_dumper::schemas::client_dll::C_BasePlayerPawn::m_vOldOrigin);
        auto player_eyepos_op_vec = GetEyePos(player_pawn);
        if (!player_eyepos_op_vec.has_value()) continue;
        auto player_head = player_eyepos_op_vec.value();
        player_head.z += 8.0f;

        Vector3 screen_head{};
        Vector3 screen_feet{};
        if (!WorldToScreen(player_origin, screen_feet, Matrix, w, h)) continue;
        if (!WorldToScreen(player_head, screen_head, Matrix, w, h)) continue;

        const float box_height = std::abs(screen_feet.y - screen_head.y);
        const float box_width = box_height / 2.0f;
        const float x = screen_feet.x - (box_width / 2.0f);
        const float y = screen_head.y;

        if (zeroflick::visuals::box) {
            ImGui::GetBackgroundDrawList()->AddRect(ImVec2(x, y), ImVec2(x + box_width, y + box_height), ImColor(255, 0, 0, 255), 0.0f, 0, 1.5f);
        }
        if (zeroflick::visuals::bone) {
            Bone_Start(player_pawn, ImColor(155, 155, 155, 255), Matrix);
        }
    }
}