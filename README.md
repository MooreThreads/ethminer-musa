# ethminer-musa

`ethminer-musa` is the Moore Threads MUSA port of
[`ethereum-mining/ethminer`](https://github.com/ethereum-mining/ethminer).
It adds a MUSA backend for Moore Threads GPUs while retaining the upstream
project structure and optional CPU, OpenCL, and CUDA backends.

`ethminer-musa` 是摩尔线程基于开源项目 ethminer 进行的 MUSA 适配版本，
为 Ethash 工作负载提供面向摩尔线程 GPU 的构建和运行支持。

## Project information

| Item | Value |
| --- | --- |
| Maintainer | Moore Threads Technology Co., Ltd. |
| MUSA branch | `musa-v0.19.0` |
| Source version | `0.19.0` |
| Upstream repository | `ethereum-mining/ethminer` |
| Upstream baseline | `8eaf50ab3baad9a1747e04dc295793d46740dcae` |

The upstream baseline is newer than the upstream `v0.19.0` tag, while the
version declared by the inherited source remains `0.19.0`.

## MUSA adaptation

The port introduces the following MUSA-specific work:

- `libethash-musa/`: MUSA miner implementation and Ethash kernels.
- `ETHASHMUSA`: CMake option for enabling the MUSA backend.
- MUSA device discovery, streams, memory management, constant memory, and
  kernel launch support.
- Portable C++ replacements for NVIDIA PTX-only helper paths.
- Conditional integration with the existing ethminer farm, hardware monitor,
  pool protocol, and command-line code.

The original CPU, OpenCL, and CUDA source directories are retained to preserve
the inherited project structure and functionality. They are not required when
building the MUSA-only configuration below.

## Build

### Requirements

- Linux x86_64
- Moore Threads GPU and a compatible MUSA driver
- MUSA SDK with `mcc` and `FindMUSAToolkit.cmake`
- CMake and a C++17-capable compiler
- Boost system/filesystem/thread, jsoncpp, OpenSSL, and CLI11 development files
- Git, including access to the pinned `chfast/ethash` dependency

On Ubuntu, the host dependencies can be installed with:

```bash
sudo apt-get update
sudo apt-get install -y \
  git \
  libboost-system-dev \
  libboost-filesystem-dev \
  libboost-thread-dev \
  libjsoncpp-dev \
  libssl-dev \
  libcli11-dev
```

Initialize the repository and build the MUSA backend:

```bash
git submodule update --init --recursive

cmake -S . -B build \
  -DETHASHMUSA=ON \
  -DETHASHCUDA=OFF \
  -DETHASHCL=OFF \
  -DHUNTER_ENABLED=OFF \
  -DCMAKE_MODULE_PATH=/usr/local/musa/cmake \
  -DCMAKE_BUILD_TYPE=Release

cmake --build build -j"$(nproc)"
```

If the MUSA Toolkit is installed elsewhere, replace
`/usr/local/musa/cmake` with the directory containing
`FindMUSAToolkit.cmake`.

The build fetches `chfast/ethash` tag `v0.5.2`. For an offline build, provide
an existing checkout explicitly:

```bash
cmake -S . -B build \
  -DETHASHMUSA=ON \
  -DETHASHCUDA=OFF \
  -DETHASHCL=OFF \
  -DHUNTER_ENABLED=OFF \
  -DCMAKE_MODULE_PATH=/usr/local/musa/cmake \
  -DFETCHCONTENT_SOURCE_DIR_ETHASH=/path/to/ethash-v0.5.2 \
  -DCMAKE_BUILD_TYPE=Release
```

## Usage

After building, inspect the program version, command-line options, and MUSA
devices with:

```bash
./build/ethminer/ethminer --version
./build/ethminer/ethminer --help
./build/ethminer/ethminer --list-devices -U
```

The MUSA backend retains the upstream `-U` option and several CUDA-named
command-line options for command-line compatibility.

## Repository layout

- `libethash-musa/`: MUSA miner and kernel implementation.
- `ethminer/`: command-line application.
- `libethcore/`: miner orchestration and farm integration.
- `libpoolprotocols/`: upstream pool protocol implementation.
- `libethash-cuda/`, `libethash-cl/`, `libethash-cpu/`: inherited optional
  backends.
- `verify/`: focused MUSA test utilities.
- `docs/`: inherited upstream documentation.

## Upstream attribution

This project is derived from
[`ethereum-mining/ethminer`](https://github.com/ethereum-mining/ethminer).
The upstream authors and contributors retain attribution for the inherited
source. Moore Threads maintains the MUSA adaptation contained in this
repository.

## Contributing

Issues and pull requests for the MUSA backend are welcome. Reports should
include the branch or commit, MUSA SDK and driver versions, GPU model, build
options, and a minimal reproduction. Do not report this port's MUSA-specific
issues to the upstream ethminer project unless they can also be reproduced in
the unmodified upstream source.

## License

The project is distributed under the GNU General Public License Version 3.
See [LICENSE](LICENSE) for the Moore Threads project declaration, upstream
attribution, and the complete applicable license terms.

## Notice

Users are responsible for complying with all applicable laws, regulations,
network rules, electricity policies, and third-party terms. Moore Threads does
not provide cryptocurrency, investment, or profitability advice.
