# Music Visualizer

A simple music visualizer base on raylib and taglib.

## Build from Source

Clone this repo with `--recurse-submodules`:

- `git clone --recurse-submodules https://github.com/ainerpony/visualizer.git`

### CMake

```console
$ cmake -B build -DCMAKE_BUILD_TYPE=Release
$ cmake --build build --config Release
```

*Note: If build in Debug mode, resource files will not be bundled into the final executable, which means the executable file and the resources folder should be located in the same directory.*