#pragma once
namespace zeroflick {
    namespace visuals {
        extern bool box;
        extern bool bone;
        extern bool glow;
        extern bool drawTeammates;
    }
    namespace trigger {
        extern bool enable;
        extern int delay;
        extern int interval;
        extern bool friendlyFire;
    }
    namespace aimbot {
        extern bool enable;
        extern float fov;
        extern float smooth;
        extern bool drawFov;   
        extern int boneSelect;
        extern int targetMode;
        extern bool friendlyFire;
    }
    namespace misc {
        extern bool fovChanger; 
        extern int viewFov;
        extern bool bhop;
    }
}

void draw_Menu();