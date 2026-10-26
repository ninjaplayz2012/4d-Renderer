// Includes
#include <vector>

// Math Includes
#include "C:/glm/glm.hpp"
#include "C:/stb/stb_image.h"

// Defines
using UINT = unsigned int;
using std::vector, glm::vec4, glm::vec2;

#ifndef MESH_CLASS_HPP
#define MESH_CLASS_HPP

template <typename VectorType, typename TransformationType>
class Mesh {
    public:
        // Data
        vector<VectorType> Vertices;
        vector<UINT> Indices;
        
        // Properties
        VectorType Position;                // Position value
        TransformationType TransformMatrix; // Transformation Value
        vec4 Color;                         // Color value (RGBA from 0 -> 255)
        int ZIndex;                         // Z Buffer Index
        
    protected:
        
};

template <typename VectorType>
class TexturedMesh : public Mesh {
    public:
        // Properties
        vector<unsigned char*> Textures;
        
        
    private:
        
};


#endif