# Build and run

On macOS, install GLFW and CMake if needed:

```sh
brew install glfw cmake
```

From the project folder:

```sh
sh ./build-macos.sh
./build/Template
```

The executable is also available at `build/cmake/Template`.

Click Start, then wait for the introduction or press Enter to skip it.
Click a lane or press 1, 2, or 3 to select it. Multiple lanes can be selected.

| Control | Action |
| --- | --- |
| M | Place melee units, 10 credits per selected lane |
| R | Place ranged units, 20 per lane; requires 40 credits to unlock |
| D | Place defense units, 30 per lane; requires 60 credits to unlock |
| Space / Up | Jump in the selected lanes |
| Down | Duck in the selected lanes |
| P / Escape | Pause or resume |
| Enter | Start, skip the introduction, resume, or play again |

Units move and attack automatically. Gold squares dropped by defeated enemies
give credits when a friendly unit touches them. Stop enemies reaching the left
edge and survive three waves.
