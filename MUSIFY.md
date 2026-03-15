# MUSIFY — ethminer

| Field | Value |
|-------|-------|
| Project | ethminer |
| Source repo | https://github.com/ethereum-mining/ethminer |
| Migration branch | musa |
| MUSA SDK version | 4.3.5 |
| torch_musa version | v2.7.1 |
| MT GPU type | S5000 |
| Pipeline start | 2026-03-15 01:42:21 UTC |
| Pipeline end | |
| Elapsed | |
| Last updated | 2026-03-15 01:42 |
| Director | xiaofeng |
| Status | in-progress |

## Migration Plan

ethminer is a standalone Ethereum mining application (App type) with a small CUDA footprint:
- 1 CUDA kernel file (.cu), 3 CUDA headers (.cuh), 1 C++ wrapper (CUDAMiner.cpp)
- Uses CUDA Runtime API, kernel launches, warp shuffle intrinsics, PTX inline assembly, constant memory
- Build system: CMake with Hunter package manager, uses legacy `find_package(CUDA)` / `cuda_add_library`
- No external CUDA dependencies requiring musification
- Migration strategy: rename CUDA API calls to MUSA equivalents, port PTX assembly to MUSA-compatible form, adapt build system from CUDA to MUSA

## CUDA Dependencies

None — all dependencies are MUSA-compatible or CUDA-free.

## Pipeline Progress

### ethminer (Main)

| Stage | Status | Started | Completed | Notes |
|-------|--------|---------|-----------|-------|
| 0. sdk-version | done | 2026-03-15 01:42 | 2026-03-15 01:43 | v2.7.1 / 4.3.5 |
| 1a. reader (code analysis) | done | 2026-03-15 01:42 | 2026-03-15 01:44 | 1 .cu, 3 .cuh, 1 .cpp |
| 1b. lookuper (document-site) | skipped | | | Not needed for this small project |
| 1c. lookuper (docker setup) | pending | | | |
| 2. api-mapping | done | 2026-03-15 01:44 | 2026-03-15 01:44 | Direct CUDA runtime API mappings |
| 3. musa-adapt | in-progress | 2026-03-15 01:44 | | |

#### Stage Details

**Stage 0 — SDK Version Resolution (Core):**
- torch_musa version: v2.7.1
- MUSA SDK version: 4.3.5
- Docker image: sh-harbor.mthreads.com/mcctest/musa-train:4.3.5_kuae2.1_20260119_torch2.7.1_ubuntu

**Stage 1 — Code Analysis:**

*1a. Reader (code analysis):*
- Project type: App (standalone application)
- CUDA files: 1 .cu (ethash_cuda_miner_kernel.cu), 3 .cuh (keccak.cuh, fnv.cuh, dagger_shuffled.cuh)
- C++ wrapper: CUDAMiner.cpp, CUDAMiner.h
- Headers: cuda_helper.h, ethash_cuda_miner_kernel.h, ethash_cuda_miner_kernel_globals.h
- CUDA APIs: Runtime API (cudaMalloc, cudaMemcpy, cudaStream*, etc.), kernel launches, warp shuffles, constant memory, PTX inline assembly
- Dependencies requiring musification: none

**Stage 2 — API Mapping:**
- All CUDA Runtime API calls have direct MUSA equivalents (cuda* -> musa*)
- CUDA intrinsics (__shfl_sync, __byte_perm, __funnelshift_*, __ldg) need MUSA equivalents
- PTX inline assembly needs adaptation to MUSA ISA
- __CUDA_ARCH__ / CUDA_VERSION macros need MUSA equivalents

## Issues

| # | Team | Stage | Severity | Summary | Status | Resolution |
|---|------|-------|----------|---------|--------|------------|

## Knowledge Base

## Final Report
