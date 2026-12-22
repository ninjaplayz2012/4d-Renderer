#pragma once
#include <immintrin.h>
#include <glm/glm.hpp>
#include <vector>
#include <cmath>
#include <algorithm>
#include <windows.h>

#ifndef PF_AVX512F_INSTRUCTIONS_AVAILABLE
#define PF_AVX512F_INSTRUCTIONS_AVAILABLE 41
#endif

#ifndef PF_AVX2F_INSTRUCTIONS_AVAILABLE
#define PF_AVX2F_INSTRUCTIONS_AVAILABLE 40
#endif

using glm::vec3, glm::mat3, std::vector, std::min, std::max;

// AVX 2 Functions
static inline float HorizontalMin256(__m256 v) {
    __m128 low = _mm256_castps256_ps128(v);
    __m128 high = _mm256_extractf128_ps(v, 1);
    __m128 min4 = _mm_min_ps(low, high);
    __m128 min2 = _mm_min_ps(min4, _mm_movehl_ps(min4, min4));
    __m128 min1 = _mm_min_ss(min2, _mm_shuffle_ps(min2, min2, 1));
    return _mm_cvtss_f32(min1);
}
static inline float HorizontalMax256(__m256 v) {
    __m128 low = _mm256_castps256_ps128(v);
    __m128 high = _mm256_extractf128_ps(v, 1);
    __m128 max4 = _mm_max_ps(low, high);
    __m128 max2 = _mm_max_ps(max4, _mm_movehl_ps(max4, max4));
    __m128 max1 = _mm_max_ss(max2, _mm_shuffle_ps(max2, max2, 1));
    return _mm_cvtss_f32(max1);
}

void BatchTransform2dAVX2(const mat3& Matrix, const vec3& Offset, const vector<vec3>& InVectors, vector<vec3>& OutVectors) {
    OutVectors.resize(InVectors.size());
    
    constexpr int Stride = sizeof(vec3) / sizeof(float);
    constexpr size_t BatchSize = 8;
    
    const float* Input = reinterpret_cast<const float*>(InVectors.data());
    float* Output = reinterpret_cast<float*>(OutVectors.data());
    
    // Broadcast Matrix elements to 256-bit registers
    const __m256 M00 = _mm256_set1_ps(Matrix[0][0]), M01 = _mm256_set1_ps(Matrix[0][1]), M02 = _mm256_set1_ps(Matrix[0][2]);
    const __m256 M10 = _mm256_set1_ps(Matrix[1][0]), M11 = _mm256_set1_ps(Matrix[1][1]), M12 = _mm256_set1_ps(Matrix[1][2]);
    const __m256 M20 = _mm256_set1_ps(Matrix[2][0]), M21 = _mm256_set1_ps(Matrix[2][1]), M22 = _mm256_set1_ps(Matrix[2][2]);
    
    // Broadcast Offset elements to 256-bit registers
    const __m256 XOffset = _mm256_set1_ps(Offset.x);
    const __m256 YOffset = _mm256_set1_ps(Offset.y);
    const __m256 ZOffset = _mm256_set1_ps(Offset.z);
    
    const __m256i Offsets = _mm256_setr_epi32(
        0 * Stride, 1 * Stride, 2 * Stride, 3 * Stride,
        4 * Stride, 5 * Stride, 6 * Stride, 7 * Stride
    );
    const __m256i One = _mm256_set1_epi32(1);
    const __m256 Z = _mm256_set1_ps(1.0f);
    
    alignas(32) float TempX[BatchSize];
    alignas(32) float TempY[BatchSize];
    alignas(32) float TempZ[BatchSize];
    
    size_t i = 0;
    for (; i + BatchSize <= InVectors.size(); i += BatchSize) {
        const int Base = static_cast<int>(i * Stride);
        const __m256i Indices = _mm256_add_epi32(Offsets, _mm256_set1_epi32(Base));
        
        const __m256 X = _mm256_i32gather_ps(Input, Indices, 4);
        const __m256 Y = _mm256_i32gather_ps(Input, _mm256_add_epi32(Indices, One), 4);
        
        // FMA3 is natively supported on Zen 3 / AVX2
        const __m256 ResultX = _mm256_fmadd_ps(M20, Z, _mm256_fmadd_ps(M10, Y, _mm256_fmadd_ps(M00, X, XOffset)));
        const __m256 ResultY = _mm256_fmadd_ps(M21, Z, _mm256_fmadd_ps(M11, Y, _mm256_fmadd_ps(M01, X, YOffset)));
        const __m256 ResultZ = _mm256_fmadd_ps(M22, Z, _mm256_fmadd_ps(M12, Y, _mm256_fmadd_ps(M02, X, ZOffset)));
        
        // Store to aligned stack buffers and write back to AoS Output
        _mm256_store_ps(TempX, ResultX);
        _mm256_store_ps(TempY, ResultY);
        _mm256_store_ps(TempZ, ResultZ);
        
        for (size_t k = 0; k < BatchSize; ++k) {
            const size_t OutIdx = (i + k) * Stride;
            Output[OutIdx + 0] = TempX[k];
            Output[OutIdx + 1] = TempY[k];
            Output[OutIdx + 2] = TempZ[k];
        }
    }
    
    // Handle leftover vectors
    for (; i < InVectors.size(); ++i) {
        OutVectors[i] = Matrix * vec3(InVectors[i].x, InVectors[i].y, 1.0f) + Offset;
    }
}
bool CheckIfMeshIsInSceneAVX2(const vector<vec3>& Vertices, float SceneMinX, float SceneMinY, float SceneMaxX, float SceneMaxY) {
    if (Vertices.empty()) return false;
    
    constexpr int Stride = sizeof(vec3) / sizeof(float); // 3
    constexpr size_t BatchSize = 8;
    
    const __m256i Offsets = _mm256_setr_epi32(
        0 * Stride, 1 * Stride, 2 * Stride, 3 * Stride,
        4 * Stride, 5 * Stride, 6 * Stride, 7 * Stride
    );
    const __m256i StepIndices = _mm256_set1_epi32(BatchSize * Stride);
    const __m256i One = _mm256_set1_epi32(1);
    
    const float* VerticesData = reinterpret_cast<const float*>(Vertices.data());
    
    __m256 MinX = _mm256_set1_ps(INFINITY);
    __m256 MaxX = _mm256_set1_ps(-INFINITY);
    __m256 MinY = _mm256_set1_ps(INFINITY);
    __m256 MaxY = _mm256_set1_ps(-INFINITY);
    
    __m256i Indices = Offsets;
    size_t i = 0;
    
    // Main loop: 8 vertices per iteration
    for (; i + BatchSize <= Vertices.size(); i += BatchSize) {
        const __m256 X = _mm256_i32gather_ps(VerticesData, Indices, 4);
        const __m256 Y = _mm256_i32gather_ps(VerticesData, _mm256_add_epi32(Indices, One), 4);

        MinX = _mm256_min_ps(MinX, X);
        MaxX = _mm256_max_ps(MaxX, X);
        MinY = _mm256_min_ps(MinY, Y);
        MaxY = _mm256_max_ps(MaxY, Y);

        Indices = _mm256_add_epi32(Indices, StepIndices);
    }
    
    // Reduce 8-wide vectors to scalar bounds
    float MeshMinX = HorizontalMin256(MinX);
    float MeshMaxX = HorizontalMax256(MaxX);
    float MeshMinY = HorizontalMin256(MinY);
    float MeshMaxY = HorizontalMax256(MaxY);
    
    // Scalar tail for remaining 1..7 vertices
    for (; i < Vertices.size(); ++i) {
        const float x = Vertices[i].x;
        const float y = Vertices[i].y;
        MeshMinX = min(MeshMinX, x);
        MeshMaxX = max(MeshMaxX, x);
        MeshMinY = min(MeshMinY, y);
        MeshMaxY = max(MeshMaxY, y);
    }
    
    // 2D AABB overlap check
    return (MeshMinX <= SceneMaxX) && (MeshMaxX >= SceneMinX) && (MeshMinY <= SceneMaxY) && (MeshMaxY >= SceneMinY);
}
void BatchFixedPointSnappingAVX2(vector<vec3>& Vertices) {
    constexpr int Stride = sizeof(vec3) / sizeof(float);
    constexpr size_t BatchSize = 8;
    
    const __m256i Offsets = _mm256_setr_epi32(
        0 * Stride, 1 * Stride, 2 * Stride, 3 * Stride,
        4 * Stride, 5 * Stride, 6 * Stride, 7 * Stride
    );
    const __m256i One = _mm256_set1_epi32(1);
    const __m256 Offset = _mm256_set1_ps(256.0f);
    
    float* VerticesData = reinterpret_cast<float*>(Vertices.data());
    
    alignas(32) float TempX[BatchSize];
    alignas(32) float TempY[BatchSize];
    
    size_t i = 0;
    for (; i + BatchSize <= Vertices.size(); i += BatchSize) {
        const int Base = static_cast<int>(i * Stride);
        const __m256i Indices = _mm256_add_epi32(Offsets, _mm256_set1_epi32(Base));
        
        const __m256 X = _mm256_i32gather_ps(VerticesData, Indices, 4);
        const __m256 Y = _mm256_i32gather_ps(VerticesData, _mm256_add_epi32(Indices, One), 4);
        
        const __m256 XResult = _mm256_round_ps(_mm256_mul_ps(X, Offset), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
        const __m256 YResult = _mm256_round_ps(_mm256_mul_ps(Y, Offset), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
        
        _mm256_store_ps(TempX, XResult);
        _mm256_store_ps(TempY, YResult);
        
        for (size_t k = 0; k < BatchSize; ++k) {
            const size_t OutIdx = (i + k) * Stride;
            VerticesData[OutIdx + 0] = TempX[k];
            VerticesData[OutIdx + 1] = TempY[k];
        }
    }
    
    // Handle leftover vectors
    for (; i < Vertices.size(); ++i) {
        vec3& Vertex = Vertices[i];
        Vertex.x = round(Vertex.x * 256.0f);
        Vertex.y = round(Vertex.y * 256.0f);
    }
}

// AVX 512 Functions
void BatchTransform2dAVX512(const mat3& Matrix, const vec3& Offset, const vector<vec3>& InVectors, vector<vec3>& OutVectors) {
    if (!IsProcessorFeaturePresent(PF_AVX512F_INSTRUCTIONS_AVAILABLE)) return BatchTransform2dAVX2(Matrix, Offset, InVectors, OutVectors);
    OutVectors.resize(InVectors.size());
    
    // Calculate constexprs
    constexpr int Stride = sizeof(vec3) / sizeof(float);
    constexpr size_t BatchSize = 16;
    
    // Convert vector<vec3> to C arrays of floats
    const float* Input = reinterpret_cast<const float*>(InVectors.data());
    float* Output = reinterpret_cast<float*>(OutVectors.data());
    
    // Convert Matrix to 512 bit numbers
    const __m512 M00 = _mm512_set1_ps(Matrix[0][0]), M01 = _mm512_set1_ps(Matrix[0][1]), M02 = _mm512_set1_ps(Matrix[0][2]);
    const __m512 M10 = _mm512_set1_ps(Matrix[1][0]), M11 = _mm512_set1_ps(Matrix[1][1]), M12 = _mm512_set1_ps(Matrix[1][2]);
    const __m512 M20 = _mm512_set1_ps(Matrix[2][0]), M21 = _mm512_set1_ps(Matrix[2][1]), M22 = _mm512_set1_ps(Matrix[2][2]);
    
    // Convert Vector to 512 bit numbers
    const __m512 XOffset = _mm512_set1_ps(Offset.x);
    const __m512 YOffset = _mm512_set1_ps(Offset.y);
    const __m512 ZOffset = _mm512_set1_ps(Offset.z);
    
    // Set offsets
    const __m512i Offsets = _mm512_setr_epi32(0 * Stride, 1 * Stride, 2 * Stride, 3 * Stride, 4 * Stride, 5 * Stride, 6 * Stride, 7 * Stride, 8 * Stride, 9 * Stride, 10 * Stride, 11 * Stride, 12 * Stride, 13 * Stride, 14 * Stride, 15 * Stride);
    
    // Handle 3x3 * 3x1 Matrix Multiplication
    size_t i{};
    for (; i + BatchSize <= InVectors.size(); i += BatchSize) {
        const int Base = static_cast<int>(i * Stride);
        
        const __m512i Indices = _mm512_add_epi32(Offsets, _mm512_set1_epi32(Base));
        
        const __m512 X = _mm512_i32gather_ps(Indices, Input, 4);
        const __m512 Y = _mm512_i32gather_ps(_mm512_add_epi32(Indices, _mm512_set1_epi32(1)), Input, 4);
        const __m512 Z = _mm512_set1_ps(1.0f);
        
        const __m512 ResultX = _mm512_fmadd_ps(M20, Z, _mm512_fmadd_ps(M10, Y, _mm512_fmadd_ps(M00, X, XOffset)));
        const __m512 ResultY = _mm512_fmadd_ps(M21, Z, _mm512_fmadd_ps(M11, Y, _mm512_fmadd_ps(M01, X, YOffset)));
        const __m512 ResultZ = _mm512_fmadd_ps(M22, Z, _mm512_fmadd_ps(M12, Y, _mm512_fmadd_ps(M02, X, ZOffset)));
        
        _mm512_i32scatter_ps(Output, Indices, ResultX, 4);
        _mm512_i32scatter_ps(Output, _mm512_add_epi32(Indices, _mm512_set1_epi32(1)), ResultY, 4);
        _mm512_i32scatter_ps(Output, _mm512_add_epi32(Indices, _mm512_set1_epi32(2)), ResultZ, 4);
    }
    
    // Handle leftover vectors
    for (; i < InVectors.size(); i++) {
        OutVectors[i] = Matrix * InVectors[i] + Offset;
    }
}
bool CheckIfMeshIsInSceneAVX512(const vector<vec3>& Vertices, float SceneMinX, float SceneMinY, float SceneMaxX, float SceneMaxY) {
    if (!IsProcessorFeaturePresent(PF_AVX512F_INSTRUCTIONS_AVAILABLE)) return CheckIfMeshIsInSceneAVX2(Vertices, SceneMinX, SceneMinY, SceneMaxX, SceneMaxY);
    if (Vertices.empty()) return false;
    
    constexpr int Stride = sizeof(vec3) / sizeof(float); // 3
    constexpr size_t BatchSize = 16;
    
    const __m512i Offsets = _mm512_setr_epi32(0 * Stride,  1 * Stride,  2 * Stride,  3 * Stride, 4 * Stride,  5 * Stride,  6 * Stride,  7 * Stride, 8 * Stride,  9 * Stride, 10 * Stride, 11 * Stride, 12 * Stride, 13 * Stride, 14 * Stride, 15 * Stride);
    const __m512i StepIndices = _mm512_set1_epi32(BatchSize * Stride);
    const __m512i One = _mm512_set1_epi32(1);
    
    const float* VerticesData = reinterpret_cast<const float*>(Vertices.data());
    
    __m512 MinX = _mm512_set1_ps(INFINITY);
    __m512 MaxX = _mm512_set1_ps(-INFINITY);
    __m512 MinY = _mm512_set1_ps(INFINITY);
    __m512 MaxY = _mm512_set1_ps(-INFINITY);
    
    __m512i Indices = Offsets;
    size_t i = 0;
    
    // Main loop: 16 vertices per iteration
    for (; i + BatchSize <= Vertices.size(); i += BatchSize) {
        const __m512 X = _mm512_i32gather_ps(Indices, VerticesData, 4);
        const __m512 Y = _mm512_i32gather_ps(_mm512_add_epi32(Indices, One), VerticesData, 4);

        MinX = _mm512_min_ps(MinX, X);
        MaxX = _mm512_max_ps(MaxX, X);
        MinY = _mm512_min_ps(MinY, Y);
        MaxY = _mm512_max_ps(MaxY, Y);

        Indices = _mm512_add_epi32(Indices, StepIndices);
    }
    
    // Masked tail for remaining 1..15 vertices
    if (i < Vertices.size()) {
        const __mmask16 TailMask = static_cast<__mmask16>((1U << (Vertices.size() - i)) - 1);
        
        const __m512 X = _mm512_mask_i32gather_ps(_mm512_undefined_ps(), TailMask, Indices, VerticesData, 4);
        const __m512 Y = _mm512_mask_i32gather_ps(_mm512_undefined_ps(), TailMask, _mm512_add_epi32(Indices, One), VerticesData, 4);
        
        MinX = _mm512_mask_min_ps(MinX, TailMask, MinX, X);
        MaxX = _mm512_mask_max_ps(MaxX, TailMask, MaxX, X);
        MinY = _mm512_mask_min_ps(MinY, TailMask, MinY, Y);
        MaxY = _mm512_mask_max_ps(MaxY, TailMask, MaxY, Y);
    }

    // Reduce 16-wide vectors to scalar bounds
    const float MeshMinX = _mm512_reduce_min_ps(MinX);
    const float MeshMaxX = _mm512_reduce_max_ps(MaxX);
    const float MeshMinY = _mm512_reduce_min_ps(MinY);
    const float MeshMaxY = _mm512_reduce_max_ps(MaxY);

    // 2D AABB overlap check
    return (MeshMinX <= SceneMaxX) && (MeshMaxX >= SceneMinX) && (MeshMinY <= SceneMaxY) && (MeshMaxY >= SceneMinY);
}
void BatchFixedPointSnappingAVX512(vector<vec3>& Vertices) {
    if (!IsProcessorFeaturePresent(PF_AVX512F_INSTRUCTIONS_AVAILABLE)) return BatchFixedPointSnappingAVX2(Vertices);
    
    // Calculate constexprs
    constexpr int Stride = sizeof(vec3) / sizeof(float);
    constexpr size_t BatchSize = 16;
    
    // Calculate offsets
    const __m512i Offsets = _mm512_setr_epi32(0 * Stride, 1 * Stride, 2 * Stride, 3 * Stride, 4 * Stride, 5 * Stride, 6 * Stride, 7 * Stride, 8 * Stride, 9 * Stride, 10 * Stride, 11 * Stride, 12 * Stride, 13 * Stride, 14 * Stride, 15 * Stride);
    const __m512 Offset = _mm512_set1_ps(256.0f);
    
    // Convert vector<vec3> to C arrays of floats
    float* VerticesData = reinterpret_cast<float*>(Vertices.data());
    
    // Handle 
    size_t i{};
    for (; i + BatchSize <= Vertices.size(); i += BatchSize) {
        const int Base = static_cast<int>(i * Stride);
        
        const __m512i Indices = _mm512_add_epi32(Offsets, _mm512_set1_epi32(Base));
        
        const __m512 X = _mm512_i32gather_ps(Indices, VerticesData, 4);
        const __m512 Y = _mm512_i32gather_ps(_mm512_add_epi32(Indices, _mm512_set1_epi32(1)), VerticesData, 4);
        
        const __m512 XResult = _mm512_roundscale_ps(_mm512_mul_ps(X, Offset), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
        const __m512 YResult = _mm512_roundscale_ps(_mm512_mul_ps(Y, Offset), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
        
        _mm512_i32scatter_ps(VerticesData, Indices, XResult, 4);
        _mm512_i32scatter_ps(VerticesData, _mm512_add_epi32(Indices, _mm512_set1_epi32(1)), YResult, 4);
    }
    
    // Handle leftover vectors
    for (; i < Vertices.size(); i++) {
        vec3& Vertex = Vertices[i];
        Vertex.x = round(Vertex.x * 256.0f);
        Vertex.y = round(Vertex.y * 256.0f);
    }
}
