#pragma once
#include <cuda.h>
#include <cuda_runtime.h>

#define GLM_FORCE_CUDA
#include <glm/glm.hpp>
#include <vector>

using std::vector, glm::mat3, glm::vec3;

void BatchTransform2dCUDA(const mat3& Matrix, const vec3& Offset, const vector<vec3>& InVectors, vector<vec3>& OutVectors);