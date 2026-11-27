#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d2d1.h>
#include <dwrite.h>
#include <stdio.h>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")

ID2D1Factory* g_pD2DFactory = NULL;
ID2D1HwndRenderTarget* g_pRT = NULL;
ID2D1SolidColorBrush* g_pBrush = NULL;
IDWriteFactory* g_pDWriteFactory = NULL;
IDWriteTextFormat* g_pTextFormat = NULL;

LARGE_INTEGER g_freq, g_start;
double g_elapsed = 0.0;
bool g_running = false;

void CreateGraphicsResources(HWND hwnd) {
    if (!g_pRT) {
        RECT rc;
        GetClientRect(hwnd, &rc);
        D2D1_SIZE_U size = D2D1::SizeU(rc.right - rc.left, rc.bottom - rc.top);
        // D2D1_PRESENT_OPTIONS_IMMEDIATELY disables VSync cap for max possible refresh rate
        D2D1_HWND_RENDER_TARGET_PROPERTIES hwndProps =
            D2D1::HwndRenderTargetProperties(hwnd, size, D2D1_PRESENT_OPTIONS_IMMEDIATELY);
        g_pD2DFactory->CreateHwndRenderTarget(D2D1::RenderTargetProperties(), hwndProps, &g_pRT);
        g_pRT->CreateSolidColorBrush(D2D1::ColorF(0x00FF66), &g_pBrush);
    }
}

void DiscardGraphicsResources() {
    if (g_pBrush) { g_pBrush->Release(); g_pBrush = NULL; }
    if (g_pRT) { g_pRT->Release(); g_pRT = NULL; }
}

void Render(HWND hwnd) {
    CreateGraphicsResources(hwnd);
    if (!g_pRT) return;

    double cur = g_elapsed;
    if (g_running) {
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        cur += (double)(now.QuadPart - g_start.QuadPart) / g_freq.QuadPart;
    }

    int mins = (int)(cur / 60.0);
    double secs = cur - (mins * 60.0);

    wchar_t buf[32];
    swprintf_s(buf, L"%02d:%06.3f", mins, secs);

    D2D1_SIZE_F rtSize = g_pRT->GetSize();
    g_pRT->BeginDraw();
    g_pRT->Clear(D2D1::ColorF(0x111111));
    g_pRT->DrawText(
        buf, (UINT32)wcslen(buf), g_pTextFormat,
        D2D1::RectF(0, 0, rtSize.width, rtSize.height),
        g_pBrush
    );
    if (g_pRT->EndDraw() == D2DERR_RECREATE_TARGET) {
        DiscardGraphicsResources();
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_KEYDOWN:
        if (wParam == VK_SPACE) {
            if (!g_running) {
                QueryPerformanceCounter(&g_start);
                g_running = true;
            } else {
                LARGE_INTEGER now;
                QueryPerformanceCounter(&now);
                g_elapsed += (double)(now.QuadPart - g_start.QuadPart) / g_freq.QuadPart;
                g_running = false;
            }
        } else if (wParam == 'R') {
            g_running = false;
            g_elapsed = 0.0;
        } else if (wParam == VK_ESCAPE) {
            PostQuitMessage(0);
        }
        return 0;
    case WM_SIZE:
        if (g_pRT) {
            g_pRT->Resize(D2D1::SizeU(LOWORD(lParam), HIWORD(lParam)));
        }
        return 0;
    case WM_DESTROY:
        DiscardGraphicsResources();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow) {
    QueryPerformanceFrequency(&g_freq);

    D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &g_pD2DFactory);
    DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), (IUnknown**)&g_pDWriteFactory);
    g_pDWriteFactory->CreateTextFormat(
        L"Consolas", NULL, DWRITE_FONT_WEIGHT_BOLD, DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL, 72.0f, L"en-us", &g_pTextFormat
    );
    g_pTextFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    g_pTextFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    WNDCLASSW wc = { 0 };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = L"FastD2DStopwatch";
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        WS_EX_TOPMOST, L"FastD2DStopwatch", L"Fast Stopwatch (SPACE / R)",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 460, 160,
        NULL, NULL, hInst, NULL
    );
    ShowWindow(hwnd, nCmdShow);

    MSG msg = { 0 };
    while (msg.message != WM_QUIT) {
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        Render(hwnd);
    }

    g_pTextFormat->Release();
    g_pDWriteFactory->Release();
    g_pD2DFactory->Release();
    return 0;
}