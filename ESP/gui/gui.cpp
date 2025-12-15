#include "../imgui_d11/imgui.h"
#include "./gui.h"

namespace zeroflick {
    namespace visuals {
        bool box = false;
        bool bone = false;
        bool glow = false;
        bool drawTeammates = false;
    }
    namespace trigger {
        bool enable = false;
        int delay = 30;
        int interval = 150;
        bool friendlyFire = false;
    }
    namespace aimbot {
        bool enable = false;
        float fov = 10.0f;
        float smooth = 5.0f;
        bool drawFov = false;
        int boneSelect = 0;
        int targetMode = 0;
        float prediction = 0.0f;
        bool friendlyFire = false;
    }
    namespace misc {
        bool fovChanger = false;
        int viewFov = 90;
		bool bhop = false;
    }
}

void draw_Menu() {
    ImGui::Begin((const char*)u8"YS-CS2-ESP");
    {
        if (ImGui::CollapsingHeader((const char*)u8"视觉")) {
            ImGui::Checkbox((const char*)u8"方框", &zeroflick::visuals::box);
            ImGui::Checkbox((const char*)u8"骨骼", &zeroflick::visuals::bone);
            ImGui::Checkbox((const char*)u8"人物发光", &zeroflick::visuals::glow);
            ImGui::Checkbox((const char*)u8"绘制队友", &zeroflick::visuals::drawTeammates);
        }

        if (ImGui::CollapsingHeader((const char*)u8"扳机")) {
            ImGui::Checkbox((const char*)u8"开启扳机", &zeroflick::trigger::enable);
            ImGui::Checkbox((const char*)u8"攻击所有人", &zeroflick::trigger::friendlyFire);
            ImGui::SliderInt((const char*)u8"开火延迟", &zeroflick::trigger::delay, 0, 500);
            ImGui::SliderInt((const char*)u8"射击间隔", &zeroflick::trigger::interval, 10, 1000);
        }

        if (ImGui::CollapsingHeader((const char*)u8"自瞄")) {
            ImGui::Checkbox((const char*)u8"开启自瞄", &zeroflick::aimbot::enable);
            ImGui::Checkbox((const char*)u8"锁定所有人", &zeroflick::aimbot::friendlyFire);
            ImGui::Text((const char*)u8"自瞄按键: [侧键2] 或 [左Alt]");

            const char* modeItems[] = {
                (const char*)u8"优先准星",
                (const char*)u8"优先距离"
            };
            ImGui::Combo((const char*)u8"目标选择", &zeroflick::aimbot::targetMode, modeItems, IM_ARRAYSIZE(modeItems));

            const char* boneItems[] = {
                (const char*)u8"头",
                (const char*)u8"胸",
                (const char*)u8"腰"
            };
            ImGui::Combo((const char*)u8"自瞄部位", &zeroflick::aimbot::boneSelect, boneItems, IM_ARRAYSIZE(boneItems));

            if (zeroflick::aimbot::targetMode == 0) {
                ImGui::Checkbox((const char*)u8"FOV范围", &zeroflick::aimbot::drawFov);
                ImGui::SliderFloat((const char*)u8"自瞄范围", &zeroflick::aimbot::fov, 0.1f, 180.0f);
            }

            ImGui::SliderFloat((const char*)u8"平滑度", &zeroflick::aimbot::smooth, 0.0f, 50.0f);
        }

        if (ImGui::CollapsingHeader((const char*)u8"杂项")) {
            ImGui::Checkbox((const char*)u8"连跳", &zeroflick::misc::bhop);
            ImGui::Checkbox((const char*)u8"修改视野", &zeroflick::misc::fovChanger);

            if (zeroflick::misc::fovChanger) {
                // 默认90，最大可以拉到150体验飞一样的感觉
                ImGui::SliderInt((const char*)u8"视野角度", &zeroflick::misc::viewFov, 60, 150);
            }
        }
    }
    ImGui::End();
}