# ethminer-musa Migration Notes

This document describes the Moore Threads MUSA adaptation of ethminer. It is
intended to record the source baseline, MUSA-specific implementation, and build
integration without replacing the inherited upstream documentation.

## Ownership and scope

- Project: `ethminer-musa`
- MUSA maintainer: Moore Threads Technology Co., Ltd.
- Published branch: `musa-v0.19.0`
- Inherited source version: `0.19.0`
- Upstream project: `ethereum-mining/ethminer`
- Upstream baseline: `8eaf50ab3baad9a1747e04dc295793d46740dcae`

The MUSA work adds a Moore Threads GPU backend. The inherited CPU, OpenCL, and
CUDA code is retained so that the repository continues to represent the
complete source baseline rather than a reduced MUSA-only source snapshot.

## Migration overview

### Build integration

The top-level CMake configuration adds the `ETHASHMUSA` option. When enabled,
it builds `libethash-musa` and links the MUSA backend into the ethminer command
line application and core miner orchestration.

The recommended MUSA-only configuration disables the inherited CUDA and
OpenCL backends:

```bash
cmake -S . -B build \
  -DETHASHMUSA=ON \
  -DETHASHCUDA=OFF \
  -DETHASHCL=OFF \
  -DHUNTER_ENABLED=OFF \
  -DCMAKE_MODULE_PATH=/usr/local/musa/cmake \
  -DCMAKE_BUILD_TYPE=Release
```

The build uses the upstream `chfast/ethash` dependency at tag `v0.5.2`. It can
be supplied from a local checkout with `FETCHCONTENT_SOURCE_DIR_ETHASH` for an
offline build.

### Runtime integration

The MUSA backend provides:

- MUSA device discovery and selection.
- Stream and event management.
- Device and host memory allocation.
- Ethash light cache and DAG buffer management.
- Constant-memory setup and MUSA kernel launch paths.
- Miner registration in the existing `Farm` orchestration.
- Hardware-monitor and pool-protocol compatibility adjustments.

The command-line interface retains the upstream `-U` switch and several
CUDA-named options for compatibility. In this branch, `-U` selects the MUSA
backend when the project is built with `ETHASHMUSA=ON`.

### Kernel migration

The migrated kernel sources are under `libethash-musa/`:

- `ethash_musa_miner_kernel.mu`
- `ethash_musa_miner_kernel.h`
- `ethash_musa_miner_kernel_globals.h`
- `musa_helper.h`
- `dagger_shuffled.muh`
- `keccak.muh`
- `fnv.muh`

NVIDIA PTX-specific bit-manipulation helpers were replaced with portable C++
implementations where possible.

## Source preservation

The following inherited directories remain intentionally present:

- `libethash-cuda/`
- `libethash-cl/`
- `libethash-cpu/`
- `docs/`

Removing those directories would reduce upstream functionality and would not
remove the root ethminer license obligations. They are excluded through build
options when producing a MUSA-only binary.

## License and attribution

This repository is derived from the upstream ethminer project. Upstream
authors retain attribution for inherited code, and Moore Threads maintains the
MUSA adaptation. See [LICENSE](LICENSE) for the Moore Threads declaration,
upstream attribution, and the complete license terms.
