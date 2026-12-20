#include "BlerpingtonsonionConfigs.hpp"

int WINAPI wWinMain(HINSTANCE InstanceHandle, HINSTANCE PreviousInstanceHandle, PWSTR pCmdLine, int nCmdShow) {
    Window RenderingWindow{};
    RenderingWindow.InstanceHandle = InstanceHandle;
    RenderingWindow.ClassName = L"Rendering Window";
    RenderingWindow.InitializeWindow();
    RenderingWindow.DisplayWindow(nCmdShow);
    RenderingWindow.MessageLoop();
    
    Renderer2D Renderer(RenderingWindow);
    
    Mesh<vec2, mat2> Square;
    Square.Vertices = {
        vec2(000, 000),
        vec2(100, 000),
        vec2(100, 100),
        vec2(000, 100)
    };
    Square.Color = vec4(1, 1, 1, 1);
    Square.Position = vec2(200, 200);
    
    return 0;
}