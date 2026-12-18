# Build

Preferred build:

```bash
./build-rex.sh $HOME/p3c-install Release
```

Manual CMake workflow:

```bash
mkdir -p build
cmake -S . -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=$HOME/p3c-install
cmake --build build -j"$(nproc)"
cmake --install build
```
