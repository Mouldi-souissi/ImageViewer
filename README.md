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

## Downloads

Prebuilt Windows executables are published on the [GitHub Releases](https://github.com/Mouldi-souissi/ImageViewer/releases) page when available.

## Build on Windows

Builds require CMake 3.25 or newer, Visual Studio Build Tools with the matching C++ target tools, and a static wxWidgets 3.2 installation for the target architecture. ARM64 and x64 libraries are not interchangeable.

### ARM64

Open an ARM64 Visual Studio Developer Command Prompt and set `WXWIDGETS_DIR` to the directory containing `wxWidgetsConfig.cmake`. For the installation used by this project:

```bat
set WXWIDGETS_DIR=C:\dev\wxWidgets-install-arm64\lib\cmake\wxWidgets-3.2
cmake --preset arm64-release
cmake --build --preset arm64-release
```

The executable is `build\arm64-release\ImageViewer.exe`. The included `Open-ImageViewer-ARM64.cmd` initializes the ARM64 toolchain and opens the project in VS Code.

### x64

The current ARM64 development setup does not include the x64 Windows SDK libraries or an x64 wxWidgets package, so it cannot produce a working x64 executable as configured. To build x64, install the x64 MSVC and Windows SDK components. From an x64-target Visual Studio Developer Command Prompt, build and install static wxWidgets 3.2 for x64:

```bat
cmake -S C:\path\to\wxWidgets -B C:\path\to\wxWidgets-build-x64 ^
  -G "NMake Makefiles" ^
  -DCMAKE_BUILD_TYPE=Release ^
  -DwxBUILD_SHARED=OFF ^
  -DwxBUILD_INSTALL=ON ^
  -DwxBUILD_SAMPLES=OFF ^
  -DwxBUILD_TESTS=OFF ^
  -DwxBUILD_DEMOS=OFF ^
  -DCMAKE_INSTALL_PREFIX=C:\path\to\wxWidgets-install-x64

cmake --build C:\path\to\wxWidgets-build-x64 --parallel
cmake --install C:\path\to\wxWidgets-build-x64
```

Then configure and build ImageViewer against the installed x64 package:

```bat
cmake -S . -B build\windows-x64 -G "NMake Makefiles" ^
  -DCMAKE_BUILD_TYPE=Release ^
  -DwxWidgets_DIR=C:\path\to\wxWidgets-install-x64\lib\cmake\wxWidgets

cmake --build build\windows-x64
```

The executable is `build\windows-x64\ImageViewer.exe`. Use an x64-target developer prompt and x64 wxWidgets libraries; ARM64 libraries cannot be linked into an x64 executable.
