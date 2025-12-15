#include "Windows.h"
#include <cstdint>
#include "../cs2 dumper/offsets.hpp"
#include "../cs2 dumper/client_dll.hpp"
#include "esp.h" 
#include "../gui/gui.h"
#include "misc.h"

extern bool g_Unload;

DWORD misc_thread(void*) {
    const auto client = reinterpret_cast<uintptr_t>(GetModuleHandle(L"client.dll"));

    while (!g_Unload) {
        // 杂项功能不需要极速循环，10ms 足够
        Sleep(10);

        // 1. 获取本地控制器 (Controller)
        // 注意：FOV 是在 Controller 里设置的，不是在 Pawn 里
        auto local_ctrl = *reinterpret_cast<uintptr_t*>(client + cs2_dumper::offsets::client_dll::dwLocalPlayerController);
        if (!local_ctrl) continue;

        // 2. 检查是否活着 (可选，其实死了也能改 FOV)
        auto local_hpawn = *reinterpret_cast<uint32_t*>(local_ctrl + cs2_dumper::schemas::client_dll::CBasePlayerController::m_hPawn);
        if (local_hpawn == 0xFFFFFFFF) continue;

        // --- FOV 修改逻辑 ---

        // 获取 m_iDesiredFOV 的地址
        // 这个属性在 CBasePlayerController 中
        // 它的类型是 uint32 (整数)
        auto fovPtr = reinterpret_cast<uint32_t*>(local_ctrl + cs2_dumper::schemas::client_dll::CBasePlayerController::m_iDesiredFOV);

        if (zeroflick::misc::fovChanger) {
            // 如果当前值不是我们设定的值，就强制修改
            // 这样可以防止游戏把它改回去
            if (*fovPtr != zeroflick::misc::viewFov) {
                *fovPtr = zeroflick::misc::viewFov;
            }
        }
        else {
            // 如果关闭了功能，且当前 FOV 不是默认值 (90)，就恢复默认
            // 注意：不同武器可能有不同的默认 FOV，这里简单粗暴恢复到 90
            if (*fovPtr != 90) {
                *fovPtr = 90;
            }
        }
    }
    return 0;
}