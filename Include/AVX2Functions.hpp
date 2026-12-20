#include <immintrin.h>
#include <glm/glm.hpp>
#include <vector>
#include <cstddef>

using glm::vec2, glm::mat2, std::vector;

void BatchTransformAVX512(const mat2& Matrix, const vec2& Offset, const vector<vec2>& InVectors, vector<vec2>& OutVectors) {
    // Convert Matrix into 2 m512 columns to multiply by
    const float Matrix00 = Matrix[0][0], Matrix01 = Matrix[0][1];
    const float Matrix10 = Matrix[1][0], Matrix11 = Matrix[1][1];
    
    const __m512 Column0 = _mm512_set_ps(
        Matrix01, Matrix00, Matrix01, Matrix00,
        Matrix01, Matrix00, Matrix01, Matrix00,
        Matrix01, Matrix00, Matrix01, Matrix00,
        Matrix01, Matrix00, Matrix01, Matrix00 
    );
    const __m512 Column1 = _mm512_set_ps(
        Matrix11, Matrix10, Matrix11, Matrix10,
        Matrix11, Matrix10, Matrix11, Matrix10,
        Matrix11, Matrix10, Matrix11, Matrix10,
        Matrix11, Matrix10, Matrix11, Matrix10 
    );
    
    // Convert vector into 2 m512 columns to add to vectors
    const float OffsetX = Offset.x, OffsetY = Offset.y;
    const __m512 OffsetNumber = _mm512_set_ps(
        OffsetX, OffsetY, OffsetX, OffsetY,
        OffsetX, OffsetY, OffsetX, OffsetY,
        OffsetX, OffsetY, OffsetX, OffsetY,
        OffsetX, OffsetY, OffsetX, OffsetY
    );
    
    // Process 8 vectors per iteration
    size_t i = 0;
    for (; i + 7 < InVectors.size(); i += 8) {
        __m512 Vector = _mm512_loadu_ps(reinterpret_cast<const float*>(&InVectors[i]));
        __m512 x = _mm512_moveldup_ps(Vector);
        __m512 y = _mm512_movehdup_ps(Vector);
        
        __m512 res = _mm512_mul_ps(Column0, x);
        res = _mm512_fmadd_ps(Column1, y, res);
        res = _mm512_add_ps(res, OffsetNumber);
        
        _mm512_storeu_ps(reinterpret_cast<float*>(&OutVectors[i]), res);
    }
    
    // Handle leftover vectors (ranges from 0-7 vectors)
    for (; i < InVectors.size(); i++) OutVectors[i] = Matrix * InVectors[i] + Offset;
}
