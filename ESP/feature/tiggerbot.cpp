#include "Windows.h"
#include "./tiggerbot.h"
#include <cstdint>
#include "../cs2 dumper/offsets.hpp"
#include "../cs2 dumper/client_dll.hpp"
#include "esp.h"
#include "../cs2 dumper/buttons.hpp"
#include "../gui/gui.h"

extern bool g_Unload;

DWORD tiggerbot(void*) {
    const auto client = reinterpret_cast<uintptr_t>(GetModuleHandle(L"client.dll"));

    while (!g_Unload) {
        if (!zeroflick::trigger::enable) { Sleep(100); continue; }

        auto local_ctrl = *reinterpret_cast<uintptr_t*>(client + cs2_dumper::offsets::client_dll::dwLocalPlayerController);
        if (!local_ctrl) { Sleep(10); continue; }

        auto local_hpawn = *reinterpret_cast<uint32_t*>(local_ctrl + cs2_dumper::schemas::client_dll::CBasePlayerController::m_hPawn);
        if (local_hpawn == 0xFFFFFFFF) continue;

        auto localpawn = GetBaseEntityFromHandle(local_hpawn, client);
        if (!localpawn) continue;

        auto localteam = *reinterpret_cast<int*>(localpawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iTeamNum);
        auto localhealth = *reinterpret_cast<int*>(localpawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iHealth);
        if (localhealth <= 0) continue;

        auto crosshair_entity_handle = *reinterpret_cast<uint32_t*>(localpawn + cs2_dumper::schemas::client_dll::C_CSPlayerPawn::m_iIDEntIndex);
        if (crosshair_entity_handle == 0 || crosshair_entity_handle == 0xFFFFFFFF) continue;

        auto playerpawn = GetBaseEntityFromHandle(crosshair_entity_handle, client);
        if (!playerpawn) continue;

        auto player_team = *reinterpret_cast<int*>(playerpawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iTeamNum);

        if (!zeroflick::trigger::friendlyFire && player_team == localteam) continue;

        auto player_health = *reinterpret_cast<int*>(playerpawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iHealth);

        if (player_health > 0)
        {
            auto set_force_attack = reinterpret_cast<int*>(client + cs2_dumper::buttons::attack);

            if (zeroflick::trigger::delay > 0)
                Sleep(zeroflick::trigger::delay);

            *set_force_attack = 65537;
            Sleep(15);
            *set_force_attack = 256;

            if (zeroflick::trigger::interval > 0)
                Sleep(zeroflick::trigger::interval);
            else
                Sleep(10);
        }
        else {
            Sleep(1);
        }
    }
    return 0;
}