# Rubik's Cube Ray Tracer

A C++17 CPU path tracer I built for a computer graphics project. The main scene features a Rubik's Cube with a rotating top layer, a procedural marble floor, a small volume of smoke, and an emissive light source. I used the project to explore how ray tracing techniques work together, from basic ray-object intersections to effects such as motion blur and adaptive sampling.

## Features

- **Procedural Rubik's Cube:** Builds the 3x3x3 cube from reusable cubie and sticker geometry.
- **Ray-tracing geometry:** Supports sphere, triangle, and quad intersections, along with transformed instances.
- **BVH acceleration:** Uses bounding volume hierarchies to reduce unnecessary intersection tests.
- **Materials and lighting:** Includes diffuse, metal, dielectric, and emissive materials, with importance sampling for direct light.
- **Camera effects:** Supports motion blur on the rotating top layer and depth of field.
- **Textures and volumes:** Includes image texture mapping, OBJ mesh loading, Perlin-style procedural noise, and volumetric smoke.
- **Performance features:** Uses CPU multithreading and adaptive sampling to reduce the number of samples needed for converged pixels.
- **Image output:** Writes a PPM render and a PFM file containing linear floating-point color values.

The final scene uses diffuse materials for the cube and floor, along with the emissive light and smoke. The renderer also includes metal and dielectric materials, image textures, and mesh-loading support that can be used when building other scenes.

## Build and Run

### Requirements

- CMake 3.15 or later
- A C++17-compatible compiler
- A compiler toolchain with thread support

The `stb_image` header is included in the `external` folder, so it does not need to be installed separately.

### Build

From the project directory, configure and build with:

```bash
cmake -S . -B build
cmake --build build --config Release
```

### Run on Windows

With the MinGW Makefiles generator, run the following from the project directory:

```powershell
cmd /c ".\build\rubiks_raytracer.exe > image.ppm 2> render.log"
```

If you use a Visual Studio CMake generator, the executable may instead be under `build\Release`.

The program writes the PPM image to standard output, which is why the command redirects it to `image.ppm`. It also creates `image.pfm` in the current working directory. Progress messages and render statistics are redirected to `render.log`.

## Changing the Scene

Most scene and render settings are in `src/main.cpp`. You can adjust the camera, image size, sample count, light, smoke, and top-layer rotation there. The cube's colors, cubie dimensions, and sticker dimensions are defined in `include/rubiks.h`.

## Project Report

The report explains the renderer's design and implementation in more detail, including its geometry, materials, sampling, motion blur, depth of field, procedural textures, volume rendering, and performance results.

[Read the Rubik's Cube Ray Tracer project report (PDF)](docs/Rubiks_Cube_Ray_Tracer_Report_Maxim_Duncan.pdf)

## References

- [Ray Tracing in One Weekend](https://raytracing.github.io/)
- [stb_image](https://github.com/nothings/stb)
