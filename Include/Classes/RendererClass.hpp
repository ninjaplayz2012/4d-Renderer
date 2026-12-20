// Main Files
#include <vector>
#include <functional>
#include <optional>
#include <map>

// CPU Files
#include "AVX2Functions.hpp"

// Math Files
#include <cmath>
#include "C:/glm/glm.hpp"

// Class files
#include "Classes/MeshClass.hpp"
#include "Classes/Window.hpp"

// Defines
using UINT = unsigned int;
using std::vector, glm::vec4, glm::vec3, glm::vec2, glm::mat2, glm::mat3, glm::mat4, std::function, std::optional, std::map;

#ifndef RENDERER_4D_CLASS_HPP
#define RENDERER_4D_CLASS_HPP

template <typename VectorType, typename MatrixType>
class BaseRenderer {
    public:
        using Mesh = Mesh<VectorType, MatrixType>;
        virtual uint32_t AddMesh(Mesh MeshObject) { uint32_t Id; if (FreeIds.empty()) { Id = Meshes.size(); Meshes.push_back(MeshObject); } else { Id = FreeIds.back(); FreeIds.pop_back(); Meshes[Id] = MeshObject; } return Id; }
        virtual vector<uint32_t> AddMeshes(vector<Mesh> MeshObjects) { vector<uint32_t> Ids; Ids.reserve(MeshObjects.size()); for (auto& MeshObject : MeshObjects) { Ids.push_back(AddMesh(MeshObject)); } return Ids; };
        virtual void RemoveMesh(uint32_t Id) { if (Id >= Meshes.size()) return; Meshes.erase(Meshes.begin() + Id); FreeIds.push_back(Id); };
        virtual void RemoveMeshes(vector<uint32_t> Ids) { for (auto& Id : Ids) { RemoveMesh(Id); } };
        virtual void RenderLoop(optional<function<void()>> Update) { 
            bool UpdateExists = Update.has_value();
            vector<vector<Mesh>> MeshBatches{};
            vector<vector<vec2>> TransformedVertices{Meshes.size()};
            
            while (1) { 
                if (UpdateExists) { Update.value()(); ApplicationStage(MeshBatches, TransformedVertices); }
                for (auto &MeshBatch : MeshBatches) Render(MeshBatch, TransformedVertices); 
            }
        };
        
        BaseRenderer(Window RenderingWindow) : RenderingWindow(RenderingWindow) {};
        virtual ~BaseRenderer() = default;
    protected:
        vector<Mesh> Meshes{};
        vector<uint32_t> FreeIds{};
        Window RenderingWindow;
        
        virtual void ApplicationStage(vector<vector<Mesh>> &MeshBatches, vector<vector<vec2>>& TransformedVertices) = 0;
        virtual void Render(vector<Mesh> &MeshBatch, vector<vector<vec2>>& TransformedVertices) = 0;
        virtual void GeometryStage(Mesh &MeshObject, vector<vec2>& TransformedVertices) = 0;
        virtual void Rasterize(Mesh &MeshObject, vector<vec2>& TransformedVertices) = 0;
        virtual void Present(vector<Mesh> &MeshBatch, vector<vector<vec2>>& TransformedVertices) = 0;
        
        virtual bool VerticesInScene(const vector<VectorType>& Vertices) const { for (const auto& Vertex : Vertices) if (VertexInScene(Vertex)) return true; return false; }
        virtual bool VertexIsInScene(const VectorType& Vertex) = 0;
};

class Renderer2D : public BaseRenderer<vec2, mat2> {
    public:
        Renderer2D(Window RenderingWindow) : BaseRenderer(RenderingWindow) {}
    private:
        void ApplicationStage(vector<vector<Mesh>> &MeshBatches, vector<vector<vec2>>& TransformedVertices) override {
            // Sort Mesh Indices by ZIndex
            map<int, vector<Mesh>> ZIndexBatches{};
            
            // Update, Transform, and Cull
            for (size_t MeshIndex = 0; MeshIndex < Meshes.size(); MeshIndex++) {
                Mesh& MeshObject = Meshes[MeshIndex];
                vector<vec2>& Vertices = TransformedVertices[MeshIndex];
                
                // Transform Changed Meshes
                if (MeshObject.Changed || Vertices.size() != MeshObject.Vertices.size()) {
                    Vertices.resize(MeshObject.Vertices.size());
                    BatchTransformAVX512(MeshObject.TransformMatrix, MeshObject.Position, MeshObject.Vertices, Vertices);
                    MeshObject.Changed = false;
                }
                
                // Cull Mesh
                if (!VerticesInScene(Vertices)) continue;
                
                // Add Mesh to ZIndex Batch
                ZIndexBatches[MeshObject.ZIndex].push_back(MeshObject);
            }
            
            MeshBatches.clear();
            MeshBatches.reserve(ZIndexBatches.size());
            
            for (auto& [ZIndex, Batch] : ZIndexBatches) {
                MeshBatches.push_back(std::move(Batch));
            }
        }
        void Render(vector<Mesh> &MeshBatch, vector<vector<vec2>>& TransformedVertices) override {  }
        void GeometryStage(Mesh &MeshObject, vector<vec2>& TransformedVertices) override {  }
        void Rasterize(Mesh &MeshObject, vector<vec2>& TransformedVertices) override {  }
        void Present(vector<Mesh> &MeshBatch, vector<vector<vec2>>& TransformedVertices) override {  }
        
        bool VertexIsInScene(const vec2& Vertex) override { return 0 <= Vertex.x && Vertex.x <= RenderingWindow.Width && 0 <= Vertex.y && Vertex.y <= RenderingWindow.Width; }
};

class Renderer3D : public BaseRenderer<vec3, mat3> {
    public:
        
        
        Renderer3D(Window RenderingWindow) : BaseRenderer(RenderingWindow) {}
    private:
        
};

class Renderer4D : public BaseRenderer<vec4, mat4> {
    public:
        
        
        Renderer4D(Window RenderingWindow) : BaseRenderer(RenderingWindow) {}
    private:
        
};

#endif