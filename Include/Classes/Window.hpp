#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdint>
#include <stdexcept>
#include <vector>

using std::vector;

class Window {
    public:
        HBITMAP Bitmap = nullptr;
        uint32_t* Pixels = nullptr;
        
        UINT Width = 800, Height = 600;
        HWND WindowHandle;
        WNDCLASS WindowClass{};
        HINSTANCE InstanceHandle;
        const wchar_t* ClassName;
        
        Window(int Width, int Height) : Width(Width), Height(Height) {}
        Window() = default;
        
        void InitializeWindow() {
            WindowClass.lpfnWndProc = StaticWindowProc;
            WindowClass.lpszClassName = ClassName;
            WindowClass.hInstance = InstanceHandle;
            RegisterClass(&WindowClass);
            WindowHandle = CreateWindowEx(0, ClassName, L"Renderer", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, Width, Height, NULL, NULL, InstanceHandle, this);
            if (WindowHandle == NULL) throw std::runtime_error("Failed to create window handle.");
        }
        
        void DisplayWindow(int NCmdShow) {
            ShowWindow(WindowHandle, NCmdShow);
        }
        
        void MessageLoop() {
            MSG msg = {};
            while (GetMessage(&msg, NULL, 0, 0) > 0) {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }
    private:
        static LRESULT CALLBACK StaticWindowProc(HWND WindowHandle, UINT Msg, WPARAM wParam, LPARAM lParam) {
            Window* This = nullptr;
        
            if (Msg == WM_NCCREATE) {
                CREATESTRUCT* pCreate = reinterpret_cast<CREATESTRUCT*>(lParam);
                This = reinterpret_cast<Window*>(pCreate->lpCreateParams);
                SetWindowLongPtr(WindowHandle, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(This));
                if (This) This->WindowHandle = WindowHandle; // <-- Add this line!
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
                    InitBitmap();
                    return 0;
                }
                case WM_SIZE: {
                    Width  = LOWORD(lParam);
                    Height = HIWORD(lParam);
                    
                    if (wParam == SIZE_MINIMIZED) return 0;
                    return DefWindowProc(ProcWindowHandle, Msg, wParam, lParam);
                }
                case WM_PAINT: {
                    PAINTSTRUCT ps;
                    HDC HandleToDeviceContext = BeginPaint(ProcWindowHandle, &ps);
                    
                    HDC MemoryDeviceContext = CreateCompatibleDC(HandleToDeviceContext);
                    HGDIOBJ OldObject = SelectObject(MemoryDeviceContext, Bitmap);
                    
                    BitBlt(HandleToDeviceContext, 0, 0, Width, Height, MemoryDeviceContext, 0, 0, SRCCOPY);
                    
                    SelectObject(MemoryDeviceContext, OldObject);
                    DeleteDC(MemoryDeviceContext);
                    EndPaint(ProcWindowHandle, &ps);
                    return 0;
                }
                case WM_DESTROY: {
                    if (Bitmap) { DeleteObject(Bitmap); }
                    PostQuitMessage(0);
                    return 0;
                }
            }
            
            return DefWindowProc(ProcWindowHandle, Msg, wParam, lParam);
        }
        
        void InitBitmap() {
            BITMAPINFO BitMapInfo = {};
            BitMapInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            BitMapInfo.bmiHeader.biWidth = Width;
            BitMapInfo.bmiHeader.biHeight = -Height;
            BitMapInfo.bmiHeader.biPlanes = 1;
            BitMapInfo.bmiHeader.biBitCount = 32;
            BitMapInfo.bmiHeader.biCompression = BI_RGB;
        
            HDC HandleToDeviceContext = GetDC(WindowHandle);
            Bitmap = CreateDIBSection(
                HandleToDeviceContext,
                &BitMapInfo,
                DIB_RGB_COLORS,
                reinterpret_cast<void**>(&Pixels),
                nullptr,
                0
            );
            ReleaseDC(WindowHandle, HandleToDeviceContext);
            
            for (int y = 0; y < Height; ++y) {
                for (int x = 0; x < Width; ++x) {
                    uint8_t R = 0;
                    uint8_t G = 0;
                    uint8_t B = 0;
                    Pixels[y * Width + x] = (R << 16) | (G << 8) | B;
                }
            }
        }
};