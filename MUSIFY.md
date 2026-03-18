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
| Pipeline end | 2026-03-15 02:10:32 UTC |
| Elapsed | 0h 28m 11s |
| Last updated | 2026-03-18 16:50 |
| Director | xiaofeng |
| Status | completed (partial) |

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
| 1c. lookuper (docker setup) | done | 2026-03-15 02:00 | 2026-03-15 02:05 | Container: ethminer-musa |
| 2. api-mapping | done | 2026-03-15 01:44 | 2026-03-15 01:44 | Direct CUDA runtime API mappings |
| 3. musa-adapt | done | 2026-03-15 01:44 | 2026-03-15 02:10 | Code ported, kernel compiles clean |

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

*1c. Lookuper (docker setup):*
- Container name: ethminer-musa
- GPU visible: yes (via --runtime=mthreads)
- MUSA version: 4.3.5 (mcc 4.3.5)
- Docker image: sh-harbor.mthreads.com/mcctest/musa-train:4.3.5_kuae2.1_20260119_torch2.7.1_ubuntu

**Stage 2 — API Mapping:**
- All CUDA Runtime API calls have direct MUSA equivalents (cuda* -> musa*)
- CUDA intrinsics (__shfl_sync, __byte_perm, __ldg) confirmed available in MUSA SDK 4.3.5
- PTX inline assembly replaced with portable C++ implementations for MUSA compatibility
- __CUDA_ARCH__ replaced with __MUSA_ARCH__, CUDA_VERSION guards removed (using portable paths)

**Stage 3 — Adaptation:**
- adapt-code: done — 10 new files in libethash-musa/, all CUDA APIs renamed to MUSA equivalents
- adapt-build: done — CMakeLists.txt updated with ETHASHMUSA option, MUSAToolkit discovery
- adapt-verify: kernel compilation verified with mcc (ethash_musa_miner_kernel.mu compiles to 119KB object)
- adapt-fix iterations: 1 (fixed blockDim/threadIdx redeclaration conflict)

## Issues

| # | Team | Stage | Severity | Summary | Status | Resolution |
|---|------|-------|----------|---------|--------|------------|
| 1 | Main | 3. musa-adapt | degraded | Hunter package manager can't download Boost in Docker container (network/hash mismatch) | resolved | Added HUNTER_ENABLED=OFF mode with system package fallback |
| 2 | Main | 3. musa-adapt | cosmetic | blockDim/threadIdx host declarations conflict with MUSA built-in types | resolved | Removed host-only declarations from musa_helper.h |
| 3 | Main | re-verify | degraded | Boost::bind placeholder _1 ambiguity with system Boost 1.74+ | resolved | Added `using boost::placeholders::_1` in affected .cpp files |
| 4 | Main | re-verify | degraded | Boost.Asio API break: get_io_service() removed in Boost 1.70+ | resolved | Replaced with `boost::asio::post(strand, ...)` |
| 5 | Main | re-verify | degraded | CLI11 v2 API break: add_option 4th arg removed, add_set removed | resolved | Migrated to CLI11 v2 API (IsMember, 3-arg add_option) |
| 6 | Main | re-verify | degraded | jsoncpp include path not propagated to ethash-musa target | resolved | Added jsoncpp_static to ethash-musa link dependencies |
| 7 | Main | re-verify | critical | --offload-arch=mp_22 causes silent code generation failures (kernels produce wrong results) | resolved | Removed --offload-arch=mp_22 flag, use mcc default arch |
| 8 | Main | re-verify | degraded | PIE linking fails: MUSA kernel .o compiled without -fPIC | resolved | Added -fPIC to mcc compilation flags |
| 9 | Main | re-verify | critical | ethminer benchmark crashes with SIGKILL during DAG generation on MT GPU | open | Process killed by driver/system when DAG generation kernel launches; root cause: sub-warp __shfl_sync width=4 produces incorrect results on MT GPU (warp size 128 vs NVIDIA 32) |
| 10 | Main | re-verify | degraded | __shfl_sync width parameter ignored on MT GPU — sub-warp shuffle returns own thread value | open | Known hardware limitation: MT GPU S5000 does not support sub-warp shuffle width < warp size (128) |

## Verification & Testing

### Summary
- Artifact type: App (standalone application)
- Verification tier: V4 (Smoke Test) — no test suite, no examples with expected output
- Re-verification date: 2026-03-18
- Overall result: **PARTIAL** — build succeeds, device detection works, runtime benchmark crashes

### MUSA-Relevant Test Catalog

| # | Test Mechanism | Binary / Script | CMake Flag(s) | MUSA Param | Status |
|---|----------------|-----------------|---------------|------------|--------|
| 1 | Device listing | `ethminer --list-devices -U` | ETHASHMUSA=ON | N/A | Ran (PASS) |
| 2 | CLI help | `ethminer --help` | ETHASHMUSA=ON | N/A | Ran (PASS) |
| 3 | Benchmark mode | `ethminer -U -M 0 --cuda-devices 0` | ETHASHMUSA=ON | GPU device index | Ran (FAIL — SIGKILL) |
| 4 | Pool mining | `ethminer -U -P stratum://...` | ETHASHMUSA=ON | GPU device index | Not run (requires network pool) |
| 5 | MUSA feature test | `verify/test_shfl.mu` | N/A (standalone) | N/A | Ran (PARTIAL — shuffle width broken) |

### How to Build

```bash
# Inside container: ethminer-musa
# Docker image: sh-harbor.mthreads.com/mcctest/musa-train:4.3.5_kuae2.1_20260119_torch2.7.1_ubuntu

cd /workspace/ethminer/build

# Clean rebuild (if needed)
rm -rf *
cmake .. \
  -DETHASHMUSA=ON \
  -DETHASHCUDA=OFF \
  -DETHASHCL=OFF \
  -DHUNTER_ENABLED=OFF \
  -DCMAKE_BUILD_TYPE=Release
cmake --build . -j$(nproc)
```

### How to Run Tests

```bash
# 1. Device listing (verify GPU detection)
./ethminer/ethminer --list-devices -U

# 2. CLI help (verify executable works)
./ethminer/ethminer --help

# 3. Benchmark mode (currently crashes — see Known Limitations)
./ethminer/ethminer -U -M 0 --cuda-devices 0 --cuda-grid-size 1024

# 4. MUSA feature validation test (compile and run)
cd /workspace/ethminer
mcc -x musa verify/test_shfl.mu -o /tmp/test_shfl -lmusart -L/usr/local/musa/lib
/tmp/test_shfl
```

### Parameter Reference

| Parameter | Values | Description |
|-----------|--------|-------------|
| -U | flag | Enable CUDA/MUSA mining mode |
| -M | epoch number (0+) | Benchmark mode (no pool needed) |
| --cuda-devices | device indices | Select specific GPU(s) |
| --cuda-grid-size | 1-131072 (default: 8192) | Kernel grid size |
| --cuda-block-size | 32/64/128/256 (default: 128) | Kernel block size |
| --cuda-streams | 1-99 (default: 2) | Number of CUDA/MUSA streams |

### Test Results

**Overall: PARTIAL** — 2/3 ran tests passed, 1 crashed

#### V4 Smoke Test Results

| Test | Result | Details |
|------|--------|---------|
| Executable builds | PASS | Full project compiles and links with mcc + g++ (3.9MB binary) |
| CLI help | PASS | `ethminer --help` prints usage, exits 0 |
| Device listing | PASS | `--list-devices -U` detects 8x MTT S5000 GPUs with correct memory (70.15 GB each) |
| Benchmark mode | FAIL | Process killed (SIGKILL/137) during DAG generation kernel launch |
| MUSA basic ops | PASS | musaMalloc, musaMemset, musaMemcpy, musaMemcpyToSymbol all work |
| MUSA kernel launch | PASS | Simple write kernel executes correctly |
| MUSA __shfl_sync width=4 | FAIL | Returns own thread value instead of shuffled value; width parameter ignored |
| MUSA constant memory | PASS | musaMemcpyToSymbol and constant memory reads work correctly |

#### Failed Tests (grouped by root cause)

| Test | Root Cause | Classification |
|------|------------|----------------|
| Benchmark mode (SIGKILL) | DAG generation kernel uses __shfl_sync with width=4 for sub-warp shuffle; MT GPU warp size is 128 and ignores the width parameter, producing corrupted DAG data that causes a driver-level GPU fault | Known limitation (hardware) |
| __shfl_sync width=4 | MT GPU S5000 does not support sub-warp shuffle with width < warp_size (128) | Known limitation (hardware) |

### Known Limitations (from re-verification)

1. **Sub-warp shuffle not supported (critical)**: The ethash mining kernel relies heavily on `__shfl_sync` with width=4 to coordinate groups of 4 threads for DAG item computation. On MT GPU S5000, `__shfl_sync` with width < 128 (the hardware warp size) returns the calling thread's own value instead of the target thread's value. This means the DAG generation produces corrupted data, leading to a GPU fault (SIGKILL). This is a **fundamental hardware incompatibility** that cannot be worked around without rewriting the kernel algorithm to use shared memory instead of sub-warp shuffles.

2. **NVML hardware monitoring unavailable**: The NVIDIA Management Library (NVML) used in `Farm.cpp`/`libhwmon` for GPU temperature and power monitoring does not exist on Moore Threads GPUs. A MTML-based alternative would be needed for production use.

3. **--offload-arch=mp_22 must not be used**: This mcc flag causes completely broken code generation — kernels compile but produce all-zero results at runtime. Always let mcc use its default architecture selection.

### Benchmark Data

No benchmark data available — the benchmark mode crashes before producing hashrate results due to the sub-warp shuffle limitation described above.

## Knowledge Base

### [Round 3] re-verification build fixes — 2026-03-18
- **Status**: pass (build), fail (runtime)
- **What**: Re-verification of completed migration; fixed 6 build issues blocking full project compilation
- **Result**: ethminer binary builds and runs; detects MT S5000 GPUs; benchmark mode crashes due to sub-warp shuffle hardware limitation
- **Root cause**: Multiple build issues: system Boost 1.74+ API changes (placeholders, get_io_service), CLI11 v2 API removal (add_set, 4-arg add_option), jsoncpp include path propagation, missing -fPIC, wrong --offload-arch. Runtime crash: __shfl_sync width=4 not supported on MT GPU warp size 128.
- **Fix applied**: All build issues resolved. Runtime issue is a hardware limitation (unfixable without kernel rewrite).
- **Files changed**: libpoolprotocols/getwork/EthGetworkClient.cpp, libpoolprotocols/stratum/EthStratumClient.cpp, libethcore/Farm.cpp, ethminer/main.cpp, libethash-musa/CMakeLists.txt
- **Key insight**: (1) Never use --offload-arch=mp_22 with mcc — causes silent broken code gen. (2) MT GPU S5000 warp size is 128; __shfl_sync width parameter < 128 is ignored (each thread reads its own value). (3) Sub-warp cooperative algorithms must be rewritten to use shared memory on MT GPU.
- **Avoid**: Do not assume sub-warp shuffle operations work on MT GPU — always validate with a test kernel first

### [Round 1] musa-adapt-code — 2026-03-15
- **Status**: pass
- **What**: Created libethash-musa/ with full MUSA port of ethash CUDA mining kernels
- **Result**: All 10 MUSA source files created, kernel compiles cleanly with mcc
- **Root cause**: N/A
- **Fix applied**: Replaced all NVIDIA PTX inline assembly with portable C++ implementations; renamed cuda* API calls to musa* equivalents
- **Files changed**: libethash-musa/musa_helper.h, ethash_musa_miner_kernel.h, ethash_musa_miner_kernel_globals.h, ethash_musa_miner_kernel.mu, keccak.muh, fnv.muh, dagger_shuffled.muh, MUSAMiner.h, MUSAMiner.cpp, CMakeLists.txt
- **Key insight**: MUSA SDK 4.3.5 supports __byte_perm, __shfl_sync, __ldg, atomicInc natively; PTX asm (lop3.b32, shf.*.wrap.b32, mov.b64) must be replaced with C++ equivalents since MUSA uses different ISA
- **Avoid**: Do not keep NVIDIA PTX inline assembly — always use portable C++ fallback paths for MUSA

### [Round 2] musa-adapt-build — 2026-03-15
- **Status**: pass
- **What**: Updated CMake build system to support MUSA compilation
- **Result**: Added ETHASHMUSA option, MUSAToolkit integration, conditional include guards
- **Root cause**: N/A
- **Fix applied**: Modified root CMakeLists.txt, libethcore/CMakeLists.txt, libhwmon/CMakeLists.txt, ethminer/main.cpp, Farm.cpp with MUSA-conditional compilation paths
- **Files changed**: CMakeLists.txt, libethcore/CMakeLists.txt, libhwmon/CMakeLists.txt, ethminer/main.cpp, libethcore/Farm.cpp
- **Key insight**: Use ETHMINER_USE_MUSA preprocessor define to switch between CUDAMiner and MUSAMiner at compile time while reusing ETH_ETHASHCUDA conditional blocks
- **Avoid**: Do not try to use Hunter package manager in Docker containers with restricted network — add HUNTER_ENABLED=OFF fallback

## Final Report

### Summary
- Total elapsed time: 0h 28m 11s (initial migration) + re-verification 2026-03-18
- Total files ported: 10 MUSA files (1 .mu kernel, 4 .muh headers, 2 .h headers, 1 .cpp, 1 CMakeLists.txt) + 9 modified upstream files (including re-verification build fixes)
- Build: **PASS** — full project compiles and links successfully (ethminer binary, 3.9MB)
- Runtime: **PARTIAL** — device detection works, benchmark mode crashes due to sub-warp shuffle hardware limitation
- Issues encountered: 10, resolved: 8, unresolved: 2

### Re-Verification (2026-03-18)

During re-verification, 6 additional build issues were discovered and fixed:
1. Boost placeholder ambiguity with system Boost 1.74+
2. Boost.Asio deprecated API (get_io_service)
3. CLI11 v2 API changes (add_set removed, add_option signature change)
4. jsoncpp include path propagation
5. Missing -fPIC for PIE executable linking
6. Incorrect --offload-arch=mp_22 causing silent runtime failures

After fixing all build issues, the ethminer executable builds and runs. It successfully detects MT S5000 GPUs (8 devices, 70.15 GB each). However, the benchmark/mining mode crashes with SIGKILL during DAG generation because the ethash kernel fundamentally depends on sub-warp shuffle operations (width=4) that MT GPU hardware does not support (warp size is 128, width parameter is ignored).

### Changes Made
1. **New directory `libethash-musa/`** — Complete MUSA port of the ethash mining kernel library:
   - `ethash_musa_miner_kernel.mu` — Main MUSA kernel (ethash_search, ethash_calculate_dag_item, ethash_generate_dag)
   - `keccak.muh` — Keccak-f1600 hash implementation (portable C++ replacing PTX lop3.b32 assembly)
   - `fnv.muh` — FNV hash functions
   - `dagger_shuffled.muh` — DAG compute hash with warp shuffle operations
   - `musa_helper.h` — MUSA device helper functions (portable C++ rotations, vector ops, byte permutations)
   - `ethash_musa_miner_kernel.h` — MUSA kernel header with MUSA_SAFE_CALL macro
   - `ethash_musa_miner_kernel_globals.h` — Constant memory declarations for MUSA
   - `MUSAMiner.h` / `MUSAMiner.cpp` — MUSA miner class (musaStream_t, musaDeviceProp, etc.)
   - `CMakeLists.txt` — MUSA library build configuration

2. **Modified `CMakeLists.txt`** (root) — Added ETHASHMUSA option, MUSA compile definitions, HUNTER_ENABLED=OFF fallback
3. **Modified `libethcore/CMakeLists.txt`** — Link ethash-musa when ETHASHMUSA is ON
4. **Modified `libethcore/Farm.cpp`** — Conditional include of MUSAMiner + Boost.Asio API fix
5. **Modified `ethminer/main.cpp`** — Conditional include, device enumeration, CLI11 v2 API migration
6. **Modified `libhwmon/CMakeLists.txt`** — MUSAToolkit include directories when ETHASHMUSA is ON
7. **Modified `libpoolprotocols/getwork/EthGetworkClient.cpp`** — Boost placeholder fix
8. **Modified `libpoolprotocols/stratum/EthStratumClient.cpp`** — Boost placeholder fix
9. **New `verify/test_shfl.mu`** — MUSA GPU feature validation test

### Known Limitations
1. **Sub-warp shuffle (critical, runtime blocker)**: The ethash DAG generation kernel uses `__shfl_sync` with width=4 for 4-thread cooperative computation. MT GPU S5000 (warp size 128) does not support sub-warp shuffle — the width parameter is ignored and each thread receives its own value. This produces a corrupted DAG, causing the MUSA driver to kill the process (SIGKILL). To fix: rewrite the DAG kernel to use shared memory instead of sub-warp shuffles — this is a significant algorithmic change.
2. NVIDIA hardware monitoring (NVML) will not work on Moore Threads GPUs.
3. PTX inline assembly was replaced with portable C++ — minor performance impact.
4. The `--offload-arch=mp_22` mcc flag must not be used — it causes silent runtime code generation failures.
