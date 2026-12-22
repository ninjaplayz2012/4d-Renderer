// GPUWrapper.cu
#include "GPUWrapper.hpp"

__global__ void TransformKernel(const mat3 Matrix, const vec3 Offset, const vec3* __restrict__ InVectors, vec3* __restrict__ OutVectors, const size_t VectorCount) {
    size_t Index = blockIdx.x * blockDim.x + threadIdx.x;
    if (Index < VectorCount) OutVectors[Index] = Matrix * InVectors[Index] + Offset;
}

void BatchTransform2dCUDA(const mat3& Matrix, const vec3& Offset, const vector<vec3>& InVectors, vector<vec3>& OutVectors) {
    static vec3* DataIn = nullptr;
    static vec3* DataOut = nullptr;
    static size_t Capacity = 0;
    
    size_t Count = InVectors.size();
    if (Count == 0) {
        OutVectors.clear();
        return;
    }
    
    if (Count > Capacity) {
        if (DataIn)  cudaFree(DataIn);
        if (DataOut) cudaFree(DataOut);
        
        size_t AllocationBytes = Count * sizeof(vec3);
        cudaMalloc(&DataIn, AllocationBytes);
        cudaMalloc(&DataOut, AllocationBytes);
        Capacity = Count;
    }
    
    OutVectors.resize(Count);
    size_t Bytes = Count * sizeof(vec3);
    
    cudaMemcpy(DataIn, InVectors.data(), Bytes, cudaMemcpyHostToDevice);
    
    const int ThreadsPerBlock = 256;
    const int BlocksPerGrid = static_cast<int>((Count + ThreadsPerBlock - 1) / ThreadsPerBlock);
    TransformKernel<<<BlocksPerGrid, ThreadsPerBlock>>>(Matrix, Offset, DataIn, DataOut, Count);
    
    cudaMemcpy(OutVectors.data(), DataOut, Bytes, cudaMemcpyDeviceToHost);
}
