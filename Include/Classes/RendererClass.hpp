// Main Files
#include <vector>
#include <functional>

// CPU Files
#include <immintrin.h>

// Math Files
#include <math.h>
#include "C:/glm/glm.hpp"

// Class files
#include "Classes/MeshClass.hpp"

// Defines
using UINT = unsigned int;
using std::vector, glm::vec4, glm::vec3, glm::vec2, glm::mat2, glm::mat3, glm::mat4;

#ifndef RENDERER_4D_CLASS_HPP
#define RENDERER_4D_CLASS_HPP

template <typename VectorType, typename MatrixType>
class BaseRenderer {
    public:
        virtual uint32_t AddMesh(Mesh<VectorType, MatrixType> MeshObject) = 0;
        virtual vector<uint32_t> AddMeshes(vector<Mesh<VectorType, MatrixType>> MeshObjects) = 0;
        virtual void RemoveMesh(uint32_t Id) = 0;
        virtual void RemoveMeshes(vector<uint32_t> Ids) = 0;
        
        virtual ~BaseRenderer() = default;
    protected:
        vector<Mesh<VectorType, MatrixType>> Meshes{};
        vector<uint32_t> FreeIds{};
};

class Renderer2D : public BaseRenderer<vec2, mat2> {
    public:
        uint32_t AddMesh(Mesh<vec2, mat2> MeshObject) override { uint32_t Id; if (FreeIds.empty()) { Id = Meshes.size(); Meshes.push_back(MeshObject); } else { Id = FreeIds.back(); FreeIds.pop_back(); Meshes[Id] = MeshObject; } return Id; }
        vector<uint32_t> AddMeshes(vector<Mesh<vec2, mat2>> MeshObjects) override { vector<uint32_t> Ids; Ids.reserve(MeshObjects.size()); for (auto& MeshObject : MeshObjects) { Ids.push_back(AddMesh(MeshObject)); } return Ids; };
        void RemoveMesh(uint32_t Id) override { if (Id >= Meshes.size()) return; Meshes[Id] = Mesh<vec2, mat2>(); FreeIds.push_back(Id); };
        void RemoveMeshes(vector<uint32_t> Ids) override { for (auto& Id : Ids) { RemoveMesh(Id); } };
        void RenderLoop(std::function<void()> Update) { while (1) { Update(); for (auto &MeshObject : Meshes) { Render(MeshObject); } } };
        
    private:
        void Render(Mesh<vec2, mat2> &MeshObject) {  }
        vector<vec2> Transform(Mesh<vec2, mat2> &MeshObject) { vector<vec2> Transformed{}; for (auto& Vertex : MeshObject.Vertices) { Transformed.push_back(MeshObject.TransformMatrix * Vertex + MeshObject.Position); } return Transformed; }
        // vector<vec2> Rasertize(vector<vec2> &TransformedVertices) {  }
        void Present(Mesh<vec2, mat2> &MeshObject) {  }
};

class Renderer3D : public BaseRenderer<vec3, mat3> {
    public:
        uint32_t AddMesh(Mesh<vec3, mat3> MeshObject) override { uint32_t Id; if (FreeIds.empty()) { Id = Meshes.size(); Meshes.push_back(MeshObject); } else { Id = FreeIds.back(); FreeIds.pop_back(); Meshes[Id] = MeshObject; } return Id; }
        vector<uint32_t> AddMeshes(vector<Mesh<vec3, mat3>> MeshObjects) override { vector<uint32_t> Ids; Ids.reserve(MeshObjects.size()); for (auto& MeshObject : MeshObjects) { Ids.push_back(AddMesh(MeshObject)); } return Ids; };
        void RemoveMesh(uint32_t Id) override { if (Id >= Meshes.size()) return; Meshes[Id] = Mesh<vec3, mat3>(); FreeIds.push_back(Id); };
        void RemoveMeshes(vector<uint32_t> Ids) override { for (auto& Id : Ids) { RemoveMesh(Id); } };
    private:
        
};

class Renderer4D : public BaseRenderer<vec4, mat4> {
    public:
        uint32_t AddMesh(Mesh<vec4, mat4> MeshObject) override { uint32_t Id; if (FreeIds.empty()) { Id = Meshes.size(); Meshes.push_back(MeshObject); } else { Id = FreeIds.back(); FreeIds.pop_back(); Meshes[Id] = MeshObject; return Id; }};
        vector<uint32_t> AddMeshes(vector<Mesh<vec4, mat4>> MeshObjects) override { vector<uint32_t> Ids; Ids.reserve(MeshObjects.size()); for (auto& MeshObject : MeshObjects) { Ids.push_back(AddMesh(MeshObject)); } return Ids; };
        void RemoveMesh(uint32_t Id) override { if (Id >= Meshes.size()) return; Meshes[Id] = Mesh<vec4, mat4>(); FreeIds.push_back(Id); };
        void RemoveMeshes(vector<uint32_t> Ids) override { for (auto& Id : Ids) { RemoveMesh(Id); } };
    private:
        
};

#endif