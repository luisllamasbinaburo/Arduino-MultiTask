# Documentation simulator

Compile the real scheduler with a deterministic 32-bit millis clock and generate
the README assets. No Arduino hardware or graphics packages are needed.

From the repository root, with CMake 3.16+ and a C++17 compiler:

```sh
cmake -S tools/simulator -B build/simulator
cmake --build build/simulator --config Release
```

Windows with Visual Studio:

```powershell
.\build\simulator\Release\multitask_sim.exe docs/images
```

Linux or macOS with a single-configuration generator:

```sh
./build/simulator/multitask_sim docs/images
```

Outputs in docs/images:

- banner.svg: title and illustrative task tracks.
- timeline.svg: actual events from six alternating LED actions (250 ms), four
  sensor actions (400 ms) and a delayed callback at 1300 ms that schedules a
  follow-up 200 ms later. Update runs every 50 ms.
- how-it-works.svg: the callback-safe scheduler lifecycle.

The simulator verifies its event count and completion before writing files.
Coordinates and inputs are deterministic; CI checks regeneration produces no diff.
