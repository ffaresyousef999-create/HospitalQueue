#include "Gui.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"

#include <d3d11.h>
#include <windows.h>

#include <string>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

ID3D11Device* device = nullptr;
ID3D11DeviceContext* context = nullptr;
IDXGISwapChain* swapChain = nullptr;
ID3D11RenderTargetView* target = nullptr;

// fares ahmed 2504371 
void createTarget() {
    ID3D11Texture2D* backPicture = nullptr;
    HRESULT result = swapChain->GetBuffer(0, IID_PPV_ARGS(&backPicture));
    if (FAILED(result)) {
        return;
    }
    device->CreateRenderTargetView(backPicture, nullptr, &target);
    backPicture->Release();
}

bool createDevice(HWND window) {
    DXGI_SWAP_CHAIN_DESC desc = {};
    desc.BufferCount = 2;
    desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.OutputWindow = window;
    desc.SampleDesc.Count = 1;
    desc.Windowed = TRUE;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

    HRESULT result = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0,
                                                   D3D11_SDK_VERSION, &desc, &swapChain, &device, nullptr, &context);
    if (FAILED(result)) {
        return false;
    }
    createTarget();
    return true;
}

LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM w, LPARAM l) {
    if (ImGui_ImplWin32_WndProcHandler(window, message, w, l)) {
        return 1;
    }

    if (message == WM_SIZE && target != nullptr && w != SIZE_MINIMIZED) {
        target->Release();
        target = nullptr;
        int newWidth = LOWORD(l);
        int newHeight = HIWORD(l);
        swapChain->ResizeBuffers(0, newWidth, newHeight, DXGI_FORMAT_UNKNOWN, 0);
        createTarget();
    } else if (message == WM_GETMINMAXINFO) {
        MINMAXINFO* info = (MINMAXINFO*)l;
        info->ptMinTrackSize.x = 950;
        info->ptMinTrackSize.y = 650;
    } else if (message == WM_ERASEBKGND) {
        return 1;
    } else if (message == WM_DESTROY) {
        PostQuitMessage(0);
    }
    return DefWindowProcW(window, message, w, l);
}

HWND createMainWindow(HINSTANCE instance, float scale) {
    WNDCLASSW windowClass = {};
    windowClass.lpfnWndProc = windowProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
    windowClass.lpszClassName = L"HospitalQueue";
    RegisterClassW(&windowClass);

    int width = (int)(1100 * scale);
    int height = (int)(700 * scale);
    return CreateWindowW(L"HospitalQueue", L"Hospital waiting lists", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT,
                         CW_USEDEFAULT, width, height, nullptr, nullptr, instance, nullptr);
}

std::string dataFilePath() {
    char exePath[MAX_PATH];
    GetModuleFileNameA(nullptr, exePath, MAX_PATH);
    std::string path = exePath;
    int lastSlash = (int)path.find_last_of('\\');
    return path.substr(0, lastSlash + 1) + "patients.txt";
}

bool drawOneFrame(Gui& gui) {
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
    gui.draw();
    ImGui::Render();

    context->OMSetRenderTargets(1, &target, nullptr);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    HRESULT result = swapChain->Present(1, 0);
    if (FAILED(result)) {
        return false;
    }
    return true;
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    SetProcessDPIAware();
    float scale = GetDpiForSystem() / 96.0f;

    HWND window = createMainWindow(instance, scale);
    if (window == nullptr || createDevice(window) == false) {
        MessageBoxW(nullptr, L"Couldn't start Direct3D 11.", L"Hospital waiting lists", MB_ICONERROR);
        return 1;
    }

    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    ImGui_ImplWin32_Init(window);
    ImGui_ImplDX11_Init(device, context);

    Gui gui(dataFilePath(), scale);
    ShowWindow(window, SW_SHOWDEFAULT);

    MSG msg = {};
    while (msg.message != WM_QUIT) {
        if (IsIconic(window)) {
            WaitMessage();
        }
        if (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        } else {
            bool shown = drawOneFrame(gui);
            if (shown == false) {
                break;
            }
        }
    }
    return 0;
}
