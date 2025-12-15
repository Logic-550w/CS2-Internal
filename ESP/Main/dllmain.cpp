#include <Windows.h>
#include <d3d11.h>
#include "../minhook_debug_x64/include/MinHook.h"
#include "../imgui_d11/imgui.h"
#include "../imgui_d11/imgui_impl_win32.h"
#include "../imgui_d11/imgui_impl_dx11.h"	
#include <thread>
#include "../gui/gui.h"
#include "../feature/esp.h"
#include "../feature/tiggerbot.h" 
#include "../feature/aimbot.h"
#include "../cs2 dumper/offsets.hpp"
#include "../feature/misc.h" 
#include "../feature/bhop.h"

bool g_Unload = false;

//线程句柄
static HANDLE g_hAimbotThread = nullptr;
static ID3D11Device* g_pd3dDevice = nullptr;
static ID3D11DeviceContext* g_pd3dContext = nullptr;
static ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;
static HWND g_hwnd = nullptr;
static HANDLE g_hTriggerbotThread = nullptr; 
static HANDLE g_hMiscThread = nullptr;

void* origin_present = nullptr;
void* origin_resizeBuffers = nullptr;
WNDPROC origin_wndProc = nullptr;

bool g_ShowMenu = false;

//函数类型定义
using Present = HRESULT(__stdcall*)(IDXGISwapChain*, UINT, UINT);
using ResizeBuffers = HRESULT(__stdcall*)(IDXGISwapChain*, UINT, UINT, UINT, DXGI_FORMAT, UINT);

extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

//窗口过程 Hook

LRESULT __stdcall WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (g_Unload)
        return CallWindowProc(origin_wndProc, hwnd, uMsg, wParam, lParam);

    if (uMsg == WM_KEYDOWN) {
        if (wParam == VK_INSERT) {
            g_ShowMenu = !g_ShowMenu;
            return 0;
        }
        if (wParam == VK_END) {
            g_Unload = true; // 设置标志位，所有线程都会检测到这个并准备退出
            return 0;
        }
    }
   

    if (g_ShowMenu) {
        ImGui_ImplWin32_WndProcHandler(hwnd, uMsg, wParam, lParam);
        return 1;
    }

    return CallWindowProc(origin_wndProc, hwnd, uMsg, wParam, lParam);
}

//ResizeBuffers Hook (解决卡死) 
HRESULT __stdcall my_resizeBuffers(IDXGISwapChain* pSwapChain, UINT BufferCount, UINT Width, UINT Height, DXGI_FORMAT NewFormat, UINT SwapChainFlags) {
    if (g_Unload)
        return ((ResizeBuffers)origin_resizeBuffers)(pSwapChain, BufferCount, Width, Height, NewFormat, SwapChainFlags);

    // 临时获取上下文，不依赖全局变量，防止空指针
    ID3D11Device* pDev = nullptr;
    ID3D11DeviceContext* pCtx = nullptr;
    pSwapChain->GetDevice(__uuidof(ID3D11Device), (void**)&pDev);
    if (pDev) {
        pDev->GetImmediateContext(&pCtx);
    }

    // 强制解绑所有渲染目标 (这是解决卡死的关键)
    if (pCtx) {
        pCtx->OMSetRenderTargets(0, nullptr, nullptr);
        pCtx->Release();
    }
    if (pDev) {
        pDev->Release();
    }

    // 释放View
    if (g_mainRenderTargetView) {
        g_mainRenderTargetView->Release();
        g_mainRenderTargetView = nullptr;
    }

    //调用原函数
    return ((ResizeBuffers)origin_resizeBuffers)(pSwapChain, BufferCount, Width, Height, NewFormat, SwapChainFlags);
}

bool inited = false;

//Present Hook
// Dllmain.cpp - my_present 函数

long __stdcall my_present(IDXGISwapChain* _this, UINT a, UINT b) {
    // 卸载时立刻停止渲染
    if (g_Unload)
        return ((Present)origin_present)(_this, a, b);

    if (!inited) {
        if (FAILED(_this->GetDevice(__uuidof(ID3D11Device), (void**)&g_pd3dDevice)))
            return ((Present)origin_present)(_this, a, b);

        g_pd3dDevice->GetImmediateContext(&g_pd3dContext);

        DXGI_SWAP_CHAIN_DESC sd;
        _this->GetDesc(&sd);
        g_hwnd = sd.OutputWindow;

        if (!origin_wndProc)
            origin_wndProc = (WNDPROC)SetWindowLongPtr(g_hwnd, GWLP_WNDPROC, (LONG_PTR)WndProc);

        ImGui::CreateContext();
        ImGui_ImplWin32_Init(g_hwnd);
        ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dContext);

        ImGuiIO& io = ImGui::GetIO();

        ImFont* font = io.Fonts->AddFontFromFileTTF("c:\\windows\\fonts\\msyh.ttc", 18.0f, NULL, io.Fonts->GetGlyphRangesChineseFull());

        if (font == NULL) {
            io.Fonts->AddFontDefault();
        }

        ImGui::StyleColorsDark();

        inited = true;
    }

    // 自动重建 View
    if (g_mainRenderTargetView == nullptr) {
        ID3D11Texture2D* buf = nullptr;
        if (SUCCEEDED(_this->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&buf))) {
            g_pd3dDevice->CreateRenderTargetView(buf, nullptr, &g_mainRenderTargetView);
            buf->Release();
        }
    }

    if (g_pd3dContext && g_mainRenderTargetView) {
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        ImGui::GetIO().MouseDrawCursor = g_ShowMenu;

        if (g_ShowMenu) 
        
        draw_Menu();

        draw_esp();

        ImGui::EndFrame();
        ImGui::Render();

        g_pd3dContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    }

    return ((Present)origin_present)(_this, a, b);
}

static bool(_fastcall* fnOriginalCreateMove)(void*, int, CUserCMD*) = nullptr;
static bool __fastcall hkCreateMove(void* pCSGOInput, int nSlot, CUserCMD* pcmd) {
    bool bResult = fnOriginalCreateMove(pCSGOInput, nSlot, pcmd);
    
    bhop(pcmd);

    return bResult;
 }
 


// 主线程 
DWORD create(void* hModule) {
    // 创建哑设备获取 Hook 地址
    IDXGISwapChain* dummySwapChain = nullptr;
    ID3D11Device* dummyDevice = nullptr;
    ID3D11DeviceContext* dummyContext = nullptr;
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 1;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = GetForegroundWindow();
    sd.SampleDesc.Count = 1;
    sd.Windowed = true;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };

    if (D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, levels, 2, D3D11_SDK_VERSION, &sd, &dummySwapChain, &dummyDevice, nullptr, &dummyContext) == S_OK) {
        void** vtable = *reinterpret_cast<void***>(dummySwapChain);
        MH_Initialize();
        MH_CreateHook(vtable[8], &my_present, &origin_present);
        MH_CreateHook(vtable[13], &my_resizeBuffers, &origin_resizeBuffers);
        MH_EnableHook(MH_ALL_HOOKS);

        dummySwapChain->Release();
        dummyDevice->Release();
        dummyContext->Release();
    }

	//控制台输出（调试用）
    /*
    AllocConsole();
    FILE* file;
    freopen_s(&file, "CONOUT$", "w", stdout);
    */
	// 设置 CreateMove Hook
    const auto client = reinterpret_cast<uintptr_t>(GetModuleHandle(L"client.dll"));

    void* pCCSGOInput = reinterpret_cast<void*>(client + cs2_dumper::offsets::client_dll::dwCSGOInput);

    void* pfnCreateMove = (*reinterpret_cast<void***>(pCCSGOInput))[21];
    
    MH_CreateHook(pfnCreateMove, hkCreateMove, reinterpret_cast<void**>(&fnOriginalCreateMove));
    
    MH_EnableHook(pfnCreateMove);
    


    //主循环：等待卸载信号
    while (!g_Unload) {
        Sleep(100);
    }

    // 等待 Triggerbot 线程结束
    // 因为 g_Unload 变成了 true，tiggerbot.cpp 里的 while 循环会结束并 return
    if (g_hTriggerbotThread) {
        WaitForSingleObject(g_hTriggerbotThread, INFINITE); // 等待它完全停止
        CloseHandle(g_hTriggerbotThread);
    }

    if (g_hAimbotThread) {
        WaitForSingleObject(g_hAimbotThread, INFINITE);
        CloseHandle(g_hAimbotThread);
    }
    // [新增] 等待 Misc 线程结束
    if (g_hMiscThread) {
        WaitForSingleObject(g_hMiscThread, INFINITE);
        CloseHandle(g_hMiscThread);
    }

    // 稍微等待 Present 跑完最后一帧
    Sleep(100);

    // 恢复窗口过程
    if (g_hwnd && origin_wndProc) {
        SetWindowLongPtr(g_hwnd, GWLP_WNDPROC, (LONG_PTR)origin_wndProc);
    }

    // 关闭 ImGui (必须在释放 Hook 之前)
    if (inited) {
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
    }

    // 释放 RenderTarget
    if (g_mainRenderTargetView) {
        g_mainRenderTargetView->Release();
        g_mainRenderTargetView = nullptr;
    }

    // 移除 Hook
    MH_DisableHook(MH_ALL_HOOKS);
    MH_RemoveHook(MH_ALL_HOOKS);
    MH_Uninitialize();

    // 退出 DLL
    FreeLibraryAndExitThread(static_cast<HMODULE>(hModule), 0);
    return 0;
}

BOOL WINAPI DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);

        // 启动主线程
        CreateThread(NULL, 0, create, hModule, 0, NULL);

        // 启动 Triggerbot 线程并保存句柄 (用于后续安全关闭)
        g_hTriggerbotThread = CreateThread(NULL, 0, tiggerbot, NULL, 0, NULL);

        g_hAimbotThread = CreateThread(NULL, 0, aimbot, NULL, 0, NULL);

        g_hMiscThread = CreateThread(NULL, 0, misc_thread, NULL, 0, NULL);

    }
    return TRUE;
}