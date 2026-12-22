#pragma once
// Main Files
#include <vector>
#include <functional>
#include <optional>
#include <map>
#include <numeric>
#include <chrono>

// CPU Files
#include "AVX2Functions.hpp"

// GPU Files
#include "GPUWrapper.hpp"

// Math Files
#include <cmath>
#include "glm/glm.hpp"
#include "MathUtils.hpp"

// Class files
#include "Classes/MeshClass.hpp"
#include "Classes/Window.hpp"
#include "Classes/Matrices.hpp"

// Defines
using std::vector, glm::vec4, glm::vec3, glm::mat3, glm::mat4, std::function, std::optional, std::map, std::min, std::max;
using mat5 = Matrix<float, 5, 5>;
using vec5 = Vector<float, 5>;
using Clock = std::chrono::steady_clock;

static_assert(std::is_trivially_copyable_v<mat5>, "Matrix must stay trivially copyable for cudaMemcpy");

// Helper Functions
constexpr int64_t EdgeFunction(int64_t* A, int64_t* B, int64_t* P) { return (B[0] - A[0]) * (P[1] - A[1]) - (B[1] - A[1]) * (P[0] - A[0]); }

template <typename VectorType, typename MatrixType>
inline void RasterizeTriangleBatches(uint32_t X, uint32_t Y, UINT Width, vector<uint32_t>& Bitmap, map<Mesh<VectorType, MatrixType>*, vector<Triangle>>& TriangleBatches) {
    for (auto& [MeshObject, Triangles] : TriangleBatches) for (Triangle& TriangleObject : Triangles) {
        if (TriangleObject.MinY > Y || Y > TriangleObject.MaxY || TriangleObject.MinX > X || X > TriangleObject.MaxX) continue;
        int64_t PixelCenter[] = {(static_cast<int64_t>(X) << 8) + 128, (static_cast<int64_t>(Y) << 8) + 128};
        int64_t A[] = {TriangleObject.X[0], TriangleObject.Y[0]};
        int64_t B[] = {TriangleObject.X[1], TriangleObject.Y[1]};
        int64_t C[] = {TriangleObject.X[2], TriangleObject.Y[2]};
        
        int64_t E0 = EdgeFunction(A, B, PixelCenter);
        int64_t E1 = EdgeFunction(B, C, PixelCenter);
        int64_t E2 = EdgeFunction(C, A, PixelCenter);
        
        if ((E0 | E1 | E2) < 0) continue;
        uint32_t Source = TriangleObject.Color, Destination = Bitmap[Y * Width + X];
        uint32_t Alpha = Source >> 24, InverseAlpha = 255 - Alpha;
        uint32_t Red = ((((Source >> 16) & 255) * Alpha) + (((Destination >> 16) & 255) * InverseAlpha) + 127) / 255;
        uint32_t Green = ((((Source >> 8) & 255) * Alpha) + (((Destination >> 8) & 255) * InverseAlpha) + 127) / 255;
        uint32_t Blue = (((Source & 255) * Alpha) + ((Destination & 255) * InverseAlpha) + 127) / 255;
        Bitmap[Y * Width + X] = 0xFF000000 | (Red << 16) | (Green << 8) | Blue;
    }
}

// Classes

template <typename VectorType, typename MatrixType>
class BaseRenderer {
    public:
        using Mesh = Mesh<VectorType, MatrixType>;
        virtual size_t AddMesh(Mesh& MeshObject) { size_t Id; MeshObject.Changed = true; if (FreeIds.empty()) { Id = Meshes.size(); Meshes.push_back(&MeshObject); } else { Id = FreeIds.back(); FreeIds.pop_back(); Meshes[Id] = &MeshObject; } return Id; }
        virtual vector<size_t> AddMeshes(vector<Mesh*>& MeshObjects) { vector<size_t> Ids; Ids.reserve(MeshObjects.size()); for (auto& MeshObject : MeshObjects) { Ids.push_back(AddMesh(*MeshObject)); } return Ids; };
        virtual void RemoveMesh(size_t Id) { if (Id >= Meshes.size()) return; Meshes[Id] = nullptr; FreeIds.push_back(Id); };
        virtual void RemoveMeshes(vector<size_t> Ids) { for (auto& Id : Ids) { RemoveMesh(Id); } };
        virtual void RenderLoop(optional<function<void(double)>> Update = std::nullopt) { 
            bool UpdateExists = Update.has_value();
            vector<vector<Mesh*>> MeshBatches{};
            vector<vector<VectorType>> TransformedVertices(Meshes.size());
            map<Mesh*, vector<Triangle>> TriangleBatches{};
            vector<Triangle> Triangles{};
            vector<uint32_t> Pixels(RenderingWindow->Width * RenderingWindow->Height);
            for (auto* MeshObject : Meshes) if (MeshObject) Triangulate(*MeshObject);
            
            MeshIndexes.clear();
            ApplicationStage(MeshBatches, TransformedVertices);
            
            bool Transformed = false;
            MeshTransformed.Connect([&Transformed](){ Transformed = true; });
            MeshGeometryChanged.Connect([this](BaseMesh* MeshObject){ MeshObject->Changed = true; Triangulate(*static_cast<Mesh*>(MeshObject)); });
            
            UINT Width = 0, Height = 0;
            RenderingWindow->Running = true;
            
            auto CurrentTime = Clock::now(), PreviousTime = CurrentTime;
            std::chrono::duration<double> Elapsed;
            
            while (RenderingWindow->Running) { 
                RenderingWindow->MessageLoop();
                
                CurrentTime = Clock::now();
                Elapsed = CurrentTime - PreviousTime;
                PreviousTime = CurrentTime;
                
                if (UpdateExists) Update.value()(Elapsed.count()); 
                if (Transformed || Width != RenderingWindow->Width || Height != RenderingWindow->Height) { MeshIndexes.clear(); ApplicationStage(MeshBatches, TransformedVertices); Transformed = false, Width = RenderingWindow->Width, Height = RenderingWindow->Height; Pixels.resize(Width * Height); }
                
                RenderingWindow->DrawBackground();
                std::memcpy(Pixels.data(), RenderingWindow->Pixels, Pixels.size() * sizeof(uint32_t));
                for (int i{}; i < MeshBatches.size(); i++) { TriangleBatches.clear(); Render(MeshBatches[i], TransformedVertices, Pixels, TriangleBatches); }
                
                Present(Pixels);
            }
        };
        
        BaseRenderer(Window& RenderingWindow) : RenderingWindow(&RenderingWindow) {};
        virtual ~BaseRenderer() = default;
    protected:
        map<Mesh*, size_t> MeshIndexes{};
        vector<Mesh*> Meshes{};
        vector<size_t> FreeIds{};
        Window* RenderingWindow;
        
        virtual void ApplicationStage(vector<vector<Mesh*>> &MeshBatches, vector<vector<VectorType>>& TransformedVertices) = 0;
        virtual void Render(vector<Mesh*> &MeshBatch, vector<vector<VectorType>>& TransformedVertices, vector<uint32_t>& Bitmap, map<Mesh*, vector<Triangle>>& TriangleBatches) = 0;
        virtual void GeometryStage(Mesh &MeshObject, vector<VectorType>& TransformedVertices, map<Mesh*, vector<Triangle>>& TriangleBatches) = 0;
        virtual void Rasterize(vector<uint32_t>& Bitmap, map<Mesh*, vector<Triangle>>& TriangleBatches) = 0;
        virtual void Present(vector<uint32_t>& Bitmap) { std::memcpy(RenderingWindow->Pixels, Bitmap.data(), Bitmap.size() * sizeof(uint32_t)); InvalidateRect(RenderingWindow->WindowHandle, nullptr, FALSE); }        
        virtual bool VertexIsInScene(const VectorType& Vertex) = 0;
        virtual void Triangulate(Mesh& MeshObject) = 0;
};

class Renderer2D : public BaseRenderer<vec3, mat3> {
    public:
        Renderer2D(Window& RenderingWindow) : BaseRenderer(RenderingWindow) {}
    private:
        void ApplicationStage(vector<vector<Mesh*>> &MeshBatches, vector<vector<vec3>>& TransformedVertices) override {
            TransformedVertices.clear();
            TransformedVertices.resize(Meshes.size());
            
            // Sort Mesh Indices by ZIndex
            map<size_t, vector<Mesh*>> ZIndexBatches{};
            
            // Update, Transform, and Cull
            for (size_t MeshIndex = 0; MeshIndex < Meshes.size(); MeshIndex++) {
                if (!Meshes[MeshIndex]) continue;
                Mesh& MeshObject = *Meshes[MeshIndex];
                vector<vec3>& Vertices = TransformedVertices[MeshIndex];
                bool Changed = MeshObject.Changed || Vertices.size() != MeshObject.Vertices.size();
                
                // Transform Changed Meshes
                if (Changed) {
                    Vertices.resize(MeshObject.Vertices.size());
                    (MeshObject.Vertices.size() < 10000 ? BatchTransform2dAVX512 : BatchTransform2dCUDA)(MeshObject.TransformMatrix, MeshObject.Position, MeshObject.Vertices, Vertices);
                    BatchFixedPointSnappingAVX512(Vertices);
                    MeshObject.Changed = false;
                }
                
                // Cull Mesh
                const float FixedMaxX = static_cast<float>(RenderingWindow->Width) * 256.0f;
                const float FixedMaxY = static_cast<float>(RenderingWindow->Height) * 256.0f;
                if (!CheckIfMeshIsInSceneAVX512(TransformedVertices[MeshIndex], 0.0f, 0.0f, FixedMaxX, FixedMaxY)) continue;
                
                // Add Mesh to ZIndex Batch
                ZIndexBatches[MeshObject.ZIndex].push_back(&MeshObject);
                MeshIndexes.emplace(&MeshObject, MeshIndex);
            }
            
            MeshBatches.clear();
            MeshBatches.reserve(ZIndexBatches.size());
            
            for (auto& [ZIndex, Batch] : ZIndexBatches) {
                MeshBatches.push_back(std::move(Batch));
            }
        }
        void Render(vector<Mesh*> &MeshBatch, vector<vector<vec3>>& TransformedVertices, vector<uint32_t>& Bitmap, map<Mesh*, vector<Triangle>>& TriangleBatches) override { 
            for (auto* MeshObject : MeshBatch) GeometryStage(*MeshObject, TransformedVertices[MeshIndexes[MeshObject]], TriangleBatches);
            Rasterize(Bitmap, TriangleBatches);
        }
        void GeometryStage(Mesh &MeshObject, vector<vec3>& TransformedVertices, map<Mesh*, vector<Triangle>>& TriangleBatches) override { 
            // Triangle Setup
            if (MeshObject.Indices.size() == 0) return;
            TriangleBatches.emplace(&MeshObject, vector<Triangle>{});
            vector<Triangle>& Triangles = TriangleBatches[&MeshObject];
            vector<size_t>& Indices = MeshObject.Indices;
            Triangles.resize(floor(MeshObject.Indices.size() / 3));
            
            for (int i = 0; i < Indices.size(); i += 3) {
                TriangleUtilities::BuildTriangle(
                    TransformedVertices[Indices[i + 0]],
                    TransformedVertices[Indices[i + 1]],
                    TransformedVertices[Indices[i + 2]],
                    MeshObject.MeshColor,
                    RenderingWindow->Width,
                    RenderingWindow->Height,
                    Triangles[floor(i / 3)]
                );
            }
        }
        void Rasterize(vector<uint32_t>& Bitmap, map<Mesh*, vector<Triangle>>& TriangleBatches) override { 
            for (uint32_t Y = 0; Y < RenderingWindow->Height; Y++)
                for (uint32_t X = 0; X < RenderingWindow->Width; X++)
                    RasterizeTriangleBatches(X, Y, RenderingWindow->Width, Bitmap, TriangleBatches);
        }
        
        bool PointInTriangle(const vec3& Vertex, const vec3& TriangleP1, const vec3& TriangleP2, const vec3& TriangleP3, float Orientation) {
            float DotProduct1 = VectorUtilities::Cross2D(TriangleP1, TriangleP2, Vertex);
            float DotProduct2 = VectorUtilities::Cross2D(TriangleP2, TriangleP3, Vertex);
            float DotProduct3 = VectorUtilities::Cross2D(TriangleP3, TriangleP1, Vertex);
            
            return Orientation * DotProduct1 >= -Epsilon && Orientation * DotProduct2 >= -Epsilon && Orientation * DotProduct3 >= -Epsilon;
        }
        bool VertexIsInScene(const vec3& Vertex) override { return 0 <= Vertex.x && Vertex.x <= RenderingWindow->Width && 0 <= Vertex.y && Vertex.y <= RenderingWindow->Height; }
        void Triangulate(Mesh& MeshObject) override {
            const vector<vec3>& Vertices = MeshObject.Vertices;
            MeshObject.Indices.clear();
            if (Vertices.size() < 3) return;
            
            // Calculate the Signed Area of the shape
            float SignedArea{};
            for (size_t i = 0; i < Vertices.size(); i++) {
                const vec3& Current = Vertices[i];
                const vec3& Next = Vertices[(i + 1) % Vertices.size()];
                SignedArea += Current.x * Next.y - Next.x * Current.y;
            }
            
            // Check orientation
            if (abs(SignedArea) <= Epsilon) return;
            float Orientation = SignedArea > 0 ? 1.0f : -1.0f;
            
            // Create a list of every indices to map Index -> Vertex
            vector<size_t> Indices(Vertices.size());
            std::iota(Indices.begin(), Indices.end(), 0);
            
            while (Indices.size() > 3) {
                bool EarFound = false;
                for (size_t i = 0; i < Indices.size(); i++) {
                    size_t Previous = Indices[(i + Indices.size() - 1) % Indices.size()];
                    size_t Current = Indices[i];
                    size_t Next = Indices[(i + 1) % Indices.size()];
                    
                    float Cross = VectorUtilities::Cross2D(Vertices[Previous], Vertices[Current], Vertices[Next]);
                    
                    if (Orientation * Cross <= Epsilon) continue;
                    bool IsEar = true;
                    
                    for (size_t Vertex : Indices) {
                        if (Vertex == Previous || Vertex == Current || Vertex == Next) continue;
                        if (PointInTriangle(Vertices[Vertex], Vertices[Previous], Vertices[Current], Vertices[Next], Orientation)) { IsEar = false; break; }
                    }
                    
                    if (!IsEar) continue;
                    MeshObject.Indices.push_back(Previous);
                    MeshObject.Indices.push_back(Current);
                    MeshObject.Indices.push_back(Next);
                    
                    Indices.erase(Indices.begin() + i);
                    
                    EarFound = true;
                    break;
                }
                
                if (EarFound) continue;
                MeshObject.Indices.clear();
                return;
            }
            
            // Handle last 3 Indices
            float Cross = VectorUtilities::Cross2D(Vertices[Indices[0]], Vertices[Indices[1]], Vertices[Indices[2]]);
            if (Orientation * Cross <= Epsilon) { MeshObject.Indices.clear(); return; }
            MeshObject.Indices.push_back(Indices[0]);
            MeshObject.Indices.push_back(Indices[1]);
            MeshObject.Indices.push_back(Indices[2]);
        }
};

class Renderer3D : public BaseRenderer<vec4, mat4> {
    public:
        
        
        Renderer3D(Window& RenderingWindow) : BaseRenderer(RenderingWindow) {}
    private:
        
};

class Renderer4D : public BaseRenderer<vec4, mat4> {
    public:
        
        
        Renderer4D(Window& RenderingWindow) : BaseRenderer(RenderingWindow) {}
    private:
        
};