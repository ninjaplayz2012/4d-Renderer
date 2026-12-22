#include "BlerpingtonsonionConfigs.hpp"

#ifndef PF_AVX512F_INSTRUCTIONS_AVAILABLE
#define PF_AVX512F_INSTRUCTIONS_AVAILABLE 41
#endif

int WINAPI wWinMain(HINSTANCE InstanceHandle, HINSTANCE PreviousInstanceHandle, PWSTR pCmdLine, int nCmdShow) {
    if (!IsProcessorFeaturePresent(PF_AVX512F_INSTRUCTIONS_AVAILABLE) && !IsProcessorFeaturePresent(PF_AVX2F_INSTRUCTIONS_AVAILABLE)) {
        MessageBoxA(nullptr, "This renderer requires AVX-512 or AVX2.", "Unsupported CPU", MB_ICONERROR);
        return 1;
    }
    
    Window RenderingWindow{};
    RenderingWindow.InstanceHandle = InstanceHandle;
    RenderingWindow.ClassName = L"Rendering Window";
    RenderingWindow.TestGradient = true;
    RenderingWindow.Width  = 500;
    RenderingWindow.Height = 500;
    RenderingWindow.InitializeWindow();
    RenderingWindow.DisplayWindow(nCmdShow);
    
    Renderer2D Renderer(RenderingWindow);
    
    Mesh<vec3, mat3> Square;
    Square.Vertices = { vec3(000, 000, 0), vec3(100, 000, 0), vec3(100, 100, 0), vec3(000, 100, 0) };
    Square.MeshColor = Color(255, 255, 0);
    Square.TransformMatrix = mat3(1.0f);
    Square.Position = vec3(200, 200, 0);
    
    double Time = 0.0;
    
    Renderer.AddMesh(Square);
    Renderer.RenderLoop([&](double DeltaTime){
        Time += DeltaTime;
        Square.Position = vec3(static_cast<float>(cos(Time)) * 100.0f + 200.0f, static_cast<float>(sin(Time)) * 100.0f + 200.0f, 0.0f);
        MeshTransformed.Fire(&Square);
    });
    
    return 0;
}

// Check size git ls-files "*.cpp" "*.hpp" "*.cu" "*.asm" | Where-Object { Test-Path -LiteralPath $_ } | ForEach-Object { Get-Content -LiteralPath $_ } | Measure-Object -Line