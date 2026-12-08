# Image Viewer

Image Viewer is a lightweight Windows desktop image viewer built with C++17 and wxWidgets.

## Features

- Open individual images or folders
- Navigate through images with buttons or the Left/Right arrow keys
- Zoom in, zoom out, view at actual size, or fit to the window
- Drag and drop image files or folders
- Save images as PNG, JPEG, BMP, or TIFF
- Open an image passed on the command line or through Open With

Supported input formats: JPG, JPEG, PNG, BMP, GIF, TIF, and TIFF.

## Build

All builds require CMake 3.25 or newer and wxWidgets 3.2 built with static libraries and installed with its CMake package configuration. Build or install wxWidgets for the same operating system and architecture as the application; do not reuse a package built for another target.

The project currently documents these targets:

| Operating system | Architecture |
| --- | --- |
| Windows | ARM64 |
| Windows | x64 |
| Windows | x86 |
| Linux | x64 |
| Linux | ARM64 |

### Windows

Install Visual Studio or Visual Studio Build Tools with the C++ workload and the compiler toolchain for the target architecture. Open a matching Visual Studio Developer Command Prompt, and ensure the wxWidgets 3.2 CMake package is installed for that same architecture.

#### ARM64

The included `arm64-release` preset reads the wxWidgets package path from the `WXWIDGETS_DIR` environment variable. Set it to the directory containing `wxWidgetsConfig.cmake` before configuring, for example:

```bat
set WXWIDGETS_DIR=C:\path\to\wxWidgets\lib\cmake\wxWidgets-3.2
```

From an ARM64 Developer Command Prompt:

```bat
cmake --preset arm64-release
cmake --build --preset arm64-release
```

The executable is `build\arm64-release\ImageViewer.exe`. The included `Open-ImageViewer-ARM64.cmd` initializes the ARM64 toolchain and opens the project in VS Code.

#### x64 and x86

From the corresponding x64 or x86 Developer Command Prompt, configure and build with the matching wxWidgets package path:

```bat
cmake -S . -B build\windows-x64 -G "NMake Makefiles" ^
  -DCMAKE_BUILD_TYPE=Release ^
  -DwxWidgets_DIR="C:\path\to\wxWidgets-x64\lib\cmake\wxWidgets-3.2"
cmake --build build\windows-x64
```

For x86, use an x86 Developer Command Prompt and change both the build directory and wxWidgets path:

```bat
cmake -S . -B build\windows-x86 -G "NMake Makefiles" ^
  -DCMAKE_BUILD_TYPE=Release ^
  -DwxWidgets_DIR="C:\path\to\wxWidgets-x86\lib\cmake\wxWidgets-3.2"
cmake --build build\windows-x86
```

The executables are `build\windows-x64\ImageViewer.exe` and `build\windows-x86\ImageViewer.exe`, respectively.

### Linux x64

On an x64 Linux system, install a C++17 compiler, CMake 3.25 or newer, and wxWidgets 3.2 development libraries that provide the CMake package configuration. Configure `wxWidgets_DIR` to the directory containing `wxWidgetsConfig.cmake`:

```sh
cmake -S . -B build/linux-x64 \
  -DCMAKE_BUILD_TYPE=Release \
  -DwxWidgets_DIR=/path/to/wxWidgets/lib/cmake/wxWidgets-3.2
cmake --build build/linux-x64 --parallel
```

The executable is `build/linux-x64/ImageViewer`.

### Linux ARM64

On an ARM64 Linux system with a native ARM64 C++ compiler, CMake, and ARM64 wxWidgets 3.2 development package installed, build natively:

```sh
cmake -S . -B build/linux-arm64 \
  -DCMAKE_BUILD_TYPE=Release \
  -DwxWidgets_DIR=/path/to/wxWidgets/lib/cmake/wxWidgets-3.2
cmake --build build/linux-arm64 --parallel
```

The executable is `build/linux-arm64/ImageViewer`. Cross-compiling from another host additionally requires a CMake toolchain file and an ARM64 wxWidgets package; this project does not include a cross-compilation toolchain file.

## GitHub Actions builds

The [Build workflow](.github/workflows/build.yml) builds Windows ARM64, x64, and x86, plus Linux x64 and ARM64, on pushes, pull requests, or manual dispatch. Each platform's executable is uploaded as a separate workflow artifact for 30 days.

To publish a Windows ARM64 release, push a version tag such as `v1.0.0`. The workflow builds `ImageViewer-windows-arm64.exe` and attaches it to a GitHub Release without waiting for the other platform builds.
