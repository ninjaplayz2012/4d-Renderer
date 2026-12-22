#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <vector>

class Window {
    public:
        HBITMAP Bitmap = nullptr;
        uint32_t* Pixels = nullptr;
        BLENDFUNCTION Blend = {};
        BITMAPINFO BitMapInfo = {};
        uint32_t BackgroundColor{};
        bool TestGradient = false;
        
        MSG Message = {};
        UINT Width = 800, Height = 600;
        HWND WindowHandle = nullptr;
        WNDCLASS WindowClass{};
        HINSTANCE InstanceHandle = nullptr;
        const wchar_t* ClassName = L"RendererWindowClass";
        bool Running = false;
        
        Window(int Width, int Height) : Width(Width), Height(Height) {}
        Window() = default;
        
        void InitializeWindow() {
            WindowClass.lpfnWndProc = StaticWindowProc;
            WindowClass.lpszClassName = ClassName;
            WindowClass.hInstance = InstanceHandle;
            WindowClass.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
            
            Blend.BlendOp = AC_SRC_OVER;
            Blend.AlphaFormat = AC_SRC_ALPHA;
            Blend.SourceConstantAlpha = 255;
            
            RegisterClass(&WindowClass);
            WindowHandle = CreateWindowEx(0, ClassName, L"Renderer", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, Width, Height, NULL, NULL, InstanceHandle, this);
            if (WindowHandle == NULL) throw std::runtime_error("Failed to create window handle.");
        }
        
        void DisplayWindow(int NCmdShow) { ShowWindow(WindowHandle, NCmdShow); }
        void MessageLoop() { while (PeekMessage(&Message, NULL, 0, 0, PM_REMOVE) > 0) { TranslateMessage(&Message); DispatchMessage(&Message); } }
        void MessageLoopStall() { while (GetMessage(&Message, NULL, 0, 0) > 0) { TranslateMessage(&Message); DispatchMessage(&Message); } }
        void DrawBackground() {
            if (!TestGradient) { std::fill_n(Pixels, (size_t)(Width * Height), BackgroundColor); return; }
            for (UINT y = 0; y < Height; ++y) {
                for (UINT x = 0; x < Width; ++x) {
                    uint8_t A = 255;
                    uint8_t R = static_cast<uint8_t>((x * 255) / Width);
                    uint8_t G = static_cast<uint8_t>((y * 255) / Height);
                    uint8_t B = 127;
                    
                    R = (R * A) / 255;
                    G = (G * A) / 255;
                    B = (B * A) / 255;
                    
                    Pixels[y * Width + x] = (A << 24) | (R << 16) | (G << 8) | B;
                }
            }
        }
    private:
        UINT BitmapWidth = 0;
        UINT BitmapHeight = 0;
        
        static LRESULT CALLBACK StaticWindowProc(HWND WindowHandle, UINT Msg, WPARAM wParam, LPARAM lParam) {
            Window* This = nullptr;
            
            if (Msg == WM_NCCREATE) {
                CREATESTRUCT* pCreate = reinterpret_cast<CREATESTRUCT*>(lParam);
                This = reinterpret_cast<Window*>(pCreate->lpCreateParams);
                SetWindowLongPtr(WindowHandle, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(This));
                if (This) This->WindowHandle = WindowHandle;
            } else {
                This = reinterpret_cast<Window*>(GetWindowLongPtr(WindowHandle, GWLP_USERDATA));
            }
            
            if (This) {
                return This->WindowProc(WindowHandle, Msg, wParam, lParam);
            }
            
            return DefWindowProc(WindowHandle, Msg, wParam, lParam);
        }
        LRESULT CALLBACK WindowProc(HWND ProcWindowHandle, UINT Msg, WPARAM wParam, LPARAM lParam) {
            switch (Msg) {
                case WM_CREATE: {
                    RECT ClientRect;
                    GetClientRect(ProcWindowHandle, &ClientRect);
                    Width = ClientRect.right - ClientRect.left;
                    Height = ClientRect.bottom - ClientRect.top;
                    ResizeBitmap(Width, Height);
                    DrawBackground();
                    
                    return 0;
                }
                case WM_SIZE: {
                    Width  = LOWORD(lParam);
                    Height = HIWORD(lParam);
                    
                    if (wParam == SIZE_MINIMIZED || Width == 0 || Height == 0) return 0;
                    
                    ResizeBitmap(Width, Height);
                    InvalidateRect(ProcWindowHandle, nullptr, FALSE);
                    return 0;
                }
                case WM_PAINT: {
                    PAINTSTRUCT ps;
                    HDC HandleToDeviceContext = BeginPaint(ProcWindowHandle, &ps);
                    
                    if (!(Bitmap && Pixels)) { EndPaint(ProcWindowHandle, &ps); return 0; }
                    HDC MemoryDeviceContext = CreateCompatibleDC(HandleToDeviceContext);
                    if (!MemoryDeviceContext) { EndPaint(ProcWindowHandle, &ps); return 0; }
                    
                    HGDIOBJ OldObject = SelectObject(MemoryDeviceContext, Bitmap);
                    AlphaBlend(HandleToDeviceContext, 0, 0, Width, Height, MemoryDeviceContext, 0, 0, BitmapWidth, BitmapHeight, Blend);
                    SelectObject(MemoryDeviceContext, OldObject);
                    DeleteDC(MemoryDeviceContext);
                    
                    EndPaint(ProcWindowHandle, &ps);
                    return 0;
                }
                case WM_DESTROY: {
                    Running = false;
                    if (Bitmap) {
                        DeleteObject(Bitmap);
                        Bitmap = nullptr;
                        Pixels = nullptr;
                    }
                    PostQuitMessage(0);
                    return 0;
                }
            }
            
            return DefWindowProc(ProcWindowHandle, Msg, wParam, lParam);
        }
        
        void ResizeBitmap(UINT NewWidth, UINT NewHeight) {
            if (NewWidth == 0 || NewHeight == 0) return;
            
            std::vector<uint32_t> OldPixels;
            UINT OldWidth = BitmapWidth;
            UINT OldHeight = BitmapHeight;
            
            if (Bitmap && Pixels) { OldPixels.assign(Pixels, Pixels + (OldWidth * OldHeight)); DeleteObject(Bitmap); Bitmap = nullptr; Pixels = nullptr; }
            
            BitMapInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            BitMapInfo.bmiHeader.biWidth = static_cast<LONG>(NewWidth);
            BitMapInfo.bmiHeader.biHeight = -static_cast<LONG>(NewHeight);
            BitMapInfo.bmiHeader.biPlanes = 1;
            BitMapInfo.bmiHeader.biBitCount = 32;
            BitMapInfo.bmiHeader.biCompression = BI_RGB;
        
            HDC HandleToDeviceContext = GetDC(WindowHandle);
            Bitmap = CreateDIBSection(HandleToDeviceContext, &BitMapInfo, DIB_RGB_COLORS, reinterpret_cast<void**>(&Pixels), nullptr, 0);
            if (!Bitmap || !Pixels) throw std::runtime_error("Failed to create bitmap.");
            
            ReleaseDC(WindowHandle, HandleToDeviceContext);
            
            BitmapWidth = NewWidth;
            BitmapHeight = NewHeight;
            
            if (!OldPixels.empty() && Pixels) {
                UINT CopyWidth = min(OldWidth, NewWidth);
                UINT CopyHeight = min(OldHeight, NewHeight);
                for (UINT y = 0; y < CopyHeight; ++y) std::memcpy(&Pixels[y * NewWidth], &OldPixels[y * OldWidth], CopyWidth * sizeof(uint32_t));
            }
        }
};
