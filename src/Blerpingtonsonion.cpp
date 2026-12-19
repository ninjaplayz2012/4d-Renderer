#include "BlerpingtonsonionConfigs.hpp"

int WINAPI wWinMain(HINSTANCE InstanceHandle, HINSTANCE PreviousInstanceHandle, PWSTR pCmdLine, int nCmdShow) {
    Renderer2D Renderer{};
    
    Window RenderingWindow{};
    RenderingWindow.InstanceHandle = InstanceHandle;
    RenderingWindow.ClassName = L"Rendering Window";
    RenderingWindow.InitializeWindow();
    RenderingWindow.DisplayWindow(nCmdShow);
    RenderingWindow.MessageLoop();
    
    return 0;
}