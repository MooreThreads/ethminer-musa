#include <cstdio>
#include <cstring>

__global__ void test_shfl_width4(uint32_t* output) {
    int tid = threadIdx.x;
    uint32_t val = tid;
    uint32_t result = __shfl_sync(0xFFFFFFFF, val, tid % 4, 4);
    output[tid] = result;
}

__constant__ uint32_t d_test_val;

__global__ void test_constant_mem(uint32_t* output) {
    output[threadIdx.x] = d_test_val + threadIdx.x;
}

__global__ void test_simple_write(uint32_t* output) {
    output[threadIdx.x] = threadIdx.x + 100;
}

int main() {
    uint32_t* d_out;
    uint32_t h_out[256];
    musaError_t err;

    err = musaMalloc(&d_out, 256 * sizeof(uint32_t));
    printf("musaMalloc: %s\n", musaGetErrorString(err));

    // Zero device memory
    err = musaMemset(d_out, 0, 256 * sizeof(uint32_t));
    printf("musaMemset: %s\n", musaGetErrorString(err));

    // Test 1: Simple write (no shuffle, no constant mem)
    printf("\n--- Test 1: simple write ---\n");
    memset(h_out, 0xFF, sizeof(h_out));
    test_simple_write<<<1, 32>>>(d_out);
    err = musaDeviceSynchronize();
    printf("Sync: %s\n", musaGetErrorString(err));
    err = musaMemcpy(h_out, d_out, 32 * sizeof(uint32_t), musaMemcpyDeviceToHost);
    printf("Memcpy: %s\n", musaGetErrorString(err));
    printf("Expected: 100 101 102 103 104 105 106 107\n");
    printf("Got:      ");
    for (int i = 0; i < 8; i++) printf("%u ", h_out[i]);
    printf("\n");

    // Test 2: Shuffle with width 4
    printf("\n--- Test 2: __shfl_sync width=4 ---\n");
    err = musaMemset(d_out, 0, 256 * sizeof(uint32_t));
    memset(h_out, 0xFF, sizeof(h_out));
    test_shfl_width4<<<1, 128>>>(d_out);
    err = musaDeviceSynchronize();
    printf("Sync: %s\n", musaGetErrorString(err));
    err = musaMemcpy(h_out, d_out, 128 * sizeof(uint32_t), musaMemcpyDeviceToHost);
    printf("Memcpy: %s\n", musaGetErrorString(err));
    printf("Expected: 0 1 2 3 0 1 2 3 0 1 2 3 0 1 2 3\n");
    printf("Got:      ");
    for (int i = 0; i < 16; i++) printf("%u ", h_out[i]);
    printf("\n");

    // Test 3: Constant memory
    printf("\n--- Test 3: constant memory ---\n");
    uint32_t val = 42;
    err = musaMemcpyToSymbol(d_test_val, &val, sizeof(uint32_t));
    printf("MemcpyToSymbol: %s\n", musaGetErrorString(err));
    err = musaMemset(d_out, 0, 256 * sizeof(uint32_t));
    memset(h_out, 0xFF, sizeof(h_out));
    test_constant_mem<<<1, 32>>>(d_out);
    err = musaDeviceSynchronize();
    printf("Sync: %s\n", musaGetErrorString(err));
    err = musaMemcpy(h_out, d_out, 32 * sizeof(uint32_t), musaMemcpyDeviceToHost);
    printf("Memcpy: %s\n", musaGetErrorString(err));
    printf("Expected: 42 43 44 45 46 47 48 49\n");
    printf("Got:      ");
    for (int i = 0; i < 8; i++) printf("%u ", h_out[i]);
    printf("\n");

    musaFree(d_out);
    printf("\nDone\n");
    return 0;
}
