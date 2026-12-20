// Includes
#include <vector>

// Math Includes
#include "C:/glm/glm.hpp"
#include "C:/stb/stb_image.h"

// Defines
using std::vector, glm::vec4, glm::vec2;

#ifndef MESH_CLASS_HPP
#define MESH_CLASS_HPP

template <typename VectorType, typename TransformationType>
class Mesh {
    public:
        // Data
        vector<VectorType> Vertices = {};
        vector<size_t> Indices = {};
        
        // Properties
        VectorType Position = vec2(0, 0);                          // Position value
        TransformationType TransformMatrix = TransformationType(); // Transformation Value
        vec4 Color = vec4(1, 1, 1, 1);                             // Color value (RGBA from 0 -> 255)
        size_t ZIndex = 0;                                         // Z Buffer Index
        bool Changed = true;                                       // Changed Value
        
    protected:
        
};

#endif