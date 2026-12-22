#pragma once

// Includes
#include <vector>

// Math Includes
#include "glm/glm.hpp"
#include "stb/stb_image.h"

// Classes
#include "Classes/Events.hpp"

// Defines
using std::vector, glm::vec4, glm::vec2;
constexpr uint32_t Color(uint8_t R, uint8_t G, uint8_t B, uint8_t A = 255) { return (static_cast<uint32_t>(A) << 24) | (static_cast<uint32_t>(R) << 16) | (static_cast<uint32_t>(G) << 8) | static_cast<uint32_t>(B); }

class BaseMesh {
    public:
        // Data
        vector<size_t> Indices = {};
        
        // Properties
        uint32_t MeshColor = Color(255, 255, 255);   // Color value (ARGB from 0 -> 255)
        size_t ZIndex = 0;                                         // Z Buffer Index
        bool Changed = true;                                       // Changed Value
};

template <typename VectorType, typename TransformationType>
class Mesh : public BaseMesh {
    public:
        // Data
        vector<VectorType> Vertices = {};
        vector<uint32_t> VertexColors = {};
        
        // Properties
        VectorType Position = VectorType();                        // Position value
        TransformationType TransformMatrix = TransformationType(); // Transformation Value
        
        
    protected:
        
};

Event<> MeshTransformed("MeshTransformed");
Event<BaseMesh*> MeshGeometryChanged("MeshGeometryChanged");