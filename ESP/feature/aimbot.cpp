#include "Windows.h"
#include <cstdint>
#include <cmath>
#include <algorithm>
#include "../cs2 dumper/offsets.hpp"
#include "../cs2 dumper/client_dll.hpp"
#include "../utils/Vector.h" 
#include "esp.h" 
#include "../gui/gui.h"
#include "aimbot.h"

extern bool g_Unload;
#define M_PI 3.14159265358979323846f

Vector3 NormalizeAngles(Vector3 angles) {
    while (angles.y > 180.0f) angles.y -= 360.0f;
    while (angles.y < -180.0f) angles.y += 360.0f;
    if (angles.x > 89.0f) angles.x = 89.0f;
    if (angles.x < -89.0f) angles.x = -89.0f;
    angles.z = 0.0f;
    return angles;
}

Vector3 CalculateAngle(Vector3 source, Vector3 destination) {
    Vector3 delta = destination - source;
    float hypotenuse = std::sqrt(delta.x * delta.x + delta.y * delta.y);
    Vector3 angles;
    angles.x = -std::atan2(delta.z, hypotenuse) * (180.0f / M_PI);
    angles.y = std::atan2(delta.y, delta.x) * (180.0f / M_PI);
    angles.z = 0.0f;
    return NormalizeAngles(angles);
}

DWORD aimbot(void*) {
    const auto client = reinterpret_cast<uintptr_t>(GetModuleHandle(L"client.dll"));

    while (!g_Unload) {
        if (!zeroflick::aimbot::enable) { Sleep(100); continue; }

        bool keyHeld = (GetAsyncKeyState(VK_XBUTTON2) & 0x8000) || (GetAsyncKeyState(VK_LMENU) & 0x8000);
        if (!keyHeld) { Sleep(1); continue; }

        auto local_ctrl = *reinterpret_cast<uintptr_t*>(client + cs2_dumper::offsets::client_dll::dwLocalPlayerController);
        if (!local_ctrl) { Sleep(1); continue; }
        auto local_hpawn = *reinterpret_cast<uint32_t*>(local_ctrl + cs2_dumper::schemas::client_dll::CBasePlayerController::m_hPawn);
        if (local_hpawn == 0xFFFFFFFF) continue;
        auto localpawn = GetBaseEntityFromHandle(local_hpawn, client);
        if (!localpawn) continue;
        auto localteam = *reinterpret_cast<int*>(localpawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iTeamNum);
        auto localhealth = *reinterpret_cast<int*>(localpawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iHealth);
        if (localhealth <= 0) continue;

        auto localEyePosOpt = GetEyePos(localpawn);
        if (!localEyePosOpt.has_value()) continue;
        Vector3 localEyePos = localEyePosOpt.value();
        Vector3* currentViewAnglesPtr = reinterpret_cast<Vector3*>(client + cs2_dumper::offsets::client_dll::dwViewAngles);
        Vector3 currentViewAngles = *currentViewAnglesPtr;

        float bestMetric = 9999999.0f;
        Vector3 bestAngle = { 0, 0, 0 };
        bool foundTarget = false;

        for (int i = 0; i < 64; ++i) {
            auto entity = GetBaseEntity(i, client);
            if (!entity) continue;
            auto pawn_handle = *reinterpret_cast<uint32_t*>(entity + cs2_dumper::schemas::client_dll::CBasePlayerController::m_hPawn);
            if (pawn_handle == 0xFFFFFFFF) continue;
            auto pawn = GetBaseEntityFromHandle(pawn_handle, client);
            if (!pawn) continue;

            if (pawn == localpawn) continue;
            int health = *reinterpret_cast<int*>(pawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iHealth);
            if (health <= 0 || health > 100) continue;

            // [修改] 自瞄阵营判断
            // 如果 "锁定所有人" 没开，且是队友，则跳过
            if (!zeroflick::aimbot::friendlyFire && *reinterpret_cast<int*>(pawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iTeamNum) == localteam) continue;

            if (*reinterpret_cast<bool*>(pawn + cs2_dumper::schemas::client_dll::C_CSPlayerPawn::m_bGunGameImmunity)) continue;

            int boneIndex = 6;
            switch (zeroflick::aimbot::boneSelect) {
            case 0: boneIndex = 6; break;
            case 1: boneIndex = 4; break;
            case 2: boneIndex = 2; break;
            }

            Vector3 targetPos = BonePos(pawn, boneIndex);
            if (targetPos.x == 0.f && targetPos.y == 0.f) continue;

            Vector3 angleToEnemy = CalculateAngle(localEyePos, targetPos);

            if (zeroflick::aimbot::targetMode == 0) {
                Vector3 delta = angleToEnemy - currentViewAngles;
                delta = NormalizeAngles(delta);
                float fovDist = std::sqrt(delta.x * delta.x + delta.y * delta.y);
                if (fovDist > zeroflick::aimbot::fov) continue;
                if (fovDist < bestMetric) {
                    bestMetric = fovDist;
                    bestAngle = angleToEnemy;
                    foundTarget = true;
                }
            }
            else {
                Vector3 distVec = targetPos - localEyePos;
                float distance = std::sqrt(distVec.x * distVec.x + distVec.y * distVec.y + distVec.z * distVec.z);
                if (distance < bestMetric) {
                    bestMetric = distance;
                    bestAngle = angleToEnemy;
                    foundTarget = true;
                }
            }
        }

        if (foundTarget) {
            Vector3 delta = bestAngle - currentViewAngles;
            delta = NormalizeAngles(delta);
            float smoothVal = zeroflick::aimbot::smooth;
            if (smoothVal < 0.1f) {
                *currentViewAnglesPtr = bestAngle;
            }
            else {
                Vector3 smoothDelta;
                smoothDelta.x = delta.x / smoothVal;
                smoothDelta.y = delta.y / smoothVal;
                smoothDelta.z = 0.f;
                Vector3 smoothedAngle = currentViewAngles + smoothDelta;
                smoothedAngle = NormalizeAngles(smoothedAngle);
                *currentViewAnglesPtr = smoothedAngle;
            }
            continue;
        }
        Sleep(1);
    }
    return 0;
}