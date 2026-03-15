#pragma once

__constant__ uint32_t d_dag_size;
__constant__ hash128_t* d_dag;
__constant__ uint32_t d_light_size;
__constant__ hash64_t* d_light;
__constant__ hash32_t d_header;
__constant__ uint64_t d_target;

// MUSA uses __shfl_sync like CUDA >= 9.0
#define SHFL(x, y, z) __shfl_sync(0xFFFFFFFF, (x), (y), (z))

#define LDG(x) __ldg(&(x))
