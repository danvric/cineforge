# First video

This is a self-contained C++20 prototype. It uses only the C++ standard library.

Build with WinLibs:

```bash
g++ -std=c++20 -O2 -Wall -Wextra -pedantic examples/first.cpp -o cineforge.exe
```

Run from the repository root:

```bash
cineforge.exe
```

Output: `output/first.avi`

The demo renders a rotating colored cube, a moving sphere, a checker floor, hard shadows, diffuse/specular lighting and a sky gradient. Frames are rendered on the CPU and written into an uncompressed 24-bit AVI file by the code itself.

No FFmpeg, OpenGL, Vulkan, graphics engine, image library or video library is used.

This is a deliberately small prototype, not the final rendering architecture. The AVI output is uncompressed so the first milestone can validate the complete C++-to-video pipeline without introducing a third-party codec.
