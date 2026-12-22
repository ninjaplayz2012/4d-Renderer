// Libraries
#include "glm/glm.hpp"
#include <cmath>
using glm::vec3, std::min, std::max;

// Constants
static constexpr float Epsilon = 1e-6f;
static constexpr double Pi  = 3.141592653589793;
static constexpr double Tau = 2 * Pi;

// Utils
namespace VectorUtilities {
    float Cross2D(const vec3& A, const vec3& B, const vec3& C) {
        vec3 AB = B - A;
        vec3 AC = C - A;
        return AB.x * AC.y - AB.y * AC.x;
    }
    
    void CreateRegularPolygon(int Sides, UINT Size, vector<vec3>& Polygon, double StartAngle = -Pi / 2.0) {
        Polygon.clear();
        Polygon.resize(Sides);
        for (int i = 0; i < Sides; i++) {
            double Angle = StartAngle + (static_cast<double>(i) / static_cast<double>(Sides)) * Tau;
            Polygon[i] = vec3(static_cast<float>(std::cos(Angle)) * static_cast<float>(Size), static_cast<float>(std::sin(Angle)) * static_cast<float>(Size), 0.0f);
        }
    }
}

namespace MatrixUtilities {
    void GenerateRotationMatrix(glm::mat3& Matrix, float Radians) {
        const float Cos = std::cosf(Radians);
        const float Sin = std::sinf(Radians);
        
        // Column 0
        Matrix[0][0] = Cos;
        Matrix[0][1] = Sin;
        Matrix[0][2] = 0.0f;
        
        // Column 1
        Matrix[1][0] = -Sin;
        Matrix[1][1] = Cos;
        Matrix[1][2] = 0.0f;
        
        // Column 2
        Matrix[2][0] = 0.0f;
        Matrix[2][1] = 0.0f;
        Matrix[2][2] = 1.0f;
    }
}

struct Triangle {
    int32_t X[3], Y[3];
    int64_t Area2;
    int32_t MinX, MinY, MaxX, MaxY;
    uint32_t Color;
};

namespace TriangleUtilities { 
    bool BuildTriangle(const vec3& First, const vec3& Second, const vec3& Third, uint32_t Color, int Width, int Height, Triangle& TriangleObject) {
        const vec3* Points[3] = { &First, &Second, &Third };
        for (int i = 0; i < 3; i++) { TriangleObject.X[i] = (int32_t)Points[i]->x; TriangleObject.Y[i] = (int32_t)Points[i]->y; }
        
        TriangleObject.Area2 = (int64_t)(TriangleObject.X[1] - TriangleObject.X[0]) * (TriangleObject.Y[2] - TriangleObject.Y[0]) - (int64_t)(TriangleObject.Y[1] - TriangleObject.Y[0]) * (TriangleObject.X[2] - TriangleObject.X[0]);
        if (TriangleObject.Area2 == 0) return false;
        if (TriangleObject.Area2 < 0) { std::swap(TriangleObject.X[1], TriangleObject.X[2]); std::swap(TriangleObject.Y[1], TriangleObject.Y[2]); TriangleObject.Area2 = -TriangleObject.Area2; }
        
        TriangleObject.MinX = max(0,          (min(TriangleObject.X[0], min(TriangleObject.X[1], TriangleObject.X[2])) + 127) >> 8);
        TriangleObject.MaxX = min(Width - 1 , (max(TriangleObject.X[0], max(TriangleObject.X[1], TriangleObject.X[2])) - 128) >> 8);
        TriangleObject.MinY = max(0,          (min(TriangleObject.Y[0], min(TriangleObject.Y[1], TriangleObject.Y[2])) + 127) >> 8);
        TriangleObject.MaxY = min(Height - 1, (max(TriangleObject.Y[0], max(TriangleObject.Y[1], TriangleObject.Y[2])) - 128) >> 8);
        
        TriangleObject.Color = Color;
        
        return TriangleObject.MinX <= TriangleObject.MaxX && TriangleObject.MinY <= TriangleObject.MaxY;
    }
}