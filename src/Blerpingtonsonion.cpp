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
    RenderingWindow.Width  = 50;
    RenderingWindow.Height = 50;
    RenderingWindow.InitializeWindow();
    RenderingWindow.DisplayWindow(nCmdShow);
    
    Renderer2D Renderer(RenderingWindow);
    
    int Size = 10;
    Mesh<vec3, mat3> Polygon;
    VectorUtilities::CreateRegularPolygon(4, Size, Polygon.Vertices);
    Polygon.MeshColor = Color(255, 255, 255, 128);
    Polygon.TransformMatrix = mat3(1.0f);
    Polygon.Position = vec3(200, 200, 0);
    
    // Mesh<vec3, mat3> Polygon2;
    // VectorUtilities::CreateRegularPolygon(4, 50, Polygon2.Vertices, 0);
    // Polygon2.MeshColor = Color(255, 255, 255, 128);
    // Polygon2.TransformMatrix = mat3(1.0f);
    // Polygon2.Position = vec3(200, 200, 0);
    
    double Time = 0.0;
    
    vector<Mesh<vec3, mat3>*> Polygons = {&Polygon/*, &Polygon2*/};
    Renderer.AddMeshes(Polygons);
    
    Renderer.RenderLoop([&](double DeltaTime){
        Time += DeltaTime;
        // Polygon.Position = vec3(static_cast<float>(cos(Time)) * 100.0f + 250.0f, static_cast<float>(sin(Time)) * 100.0f + 250.0f, 0.0f);
        // Polygon2.Position = vec3(static_cast<float>(-cos(Time)) * 100.0f + 250.0f, static_cast<float>(-sin(Time)) * 100.0f + 250.0f, 0.0f);
        
        Polygon.Position = vec3(RenderingWindow.Width / 2, RenderingWindow.Height / 2, 0);
        MatrixUtilities::GenerateRotationMatrix(Polygon.TransformMatrix, Time);
        Polygon.Changed = true;
        // Polygon2.Changed = true;
        
        MeshTransformed.Fire();
    });
    
    return 0;
}

// Check size git ls-files "*.cpp" "*.hpp" "*.cu" "*.asm" | Where-Object { Test-Path -LiteralPath $_ } | ForEach-Object { Get-Content -LiteralPath $_ } | Measure-Object -Line