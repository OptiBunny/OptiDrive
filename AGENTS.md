# Working on OptiDrive

OptiDrive is a fork of [Test Drive Enhanced](https://github.com/kylofon/testdrive-enhanced). Target pull requests at `OptiBunny/OptiDrive` on `main`. Check the base repository before submitting. Keep changes to gameplay, the launcher and packaging separately reviewable.

## Build and check

To check the game target in isolation, install CMake 3.24 or newer, Ninja, a C11 compiler and the SDL3 development package. Windows defaults to static SDL3. Run these commands from the repository root.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DTDE_LAUNCHER=OFF
cmake --build build
git diff --check
```

For launcher changes, build with wxWidgets 3.2 and `-DTDE_LAUNCHER=ON`. Confirm that the launcher was built and that it passes the selected options to the game.

Use disposable copies of legally obtained game data. On Windows, `build\testdrive-enhanced.exe --game-dir Game --check` checks the DOS executable only. For menu changes, test PC mode, all eleven Amiga options together, and the menu option independently. Check car selection, a stage finish above and below the qualifying speed, scoring, lives and replay. Record the platform, revision, exact options and any shortcuts used.

## Review and distribution

The first OptiDrive release targets `v1.2.0-r1`. Keep the revision in `launcher/version.h` fixed across development builds. Advance it once per published OptiDrive release. Use commit IDs or checksums to distinguish builds.

Keep original game data, disk images, scores, local settings, captures and build output out of source control. Distribute one Windows x64 ZIP containing both the launcher and the game, with a matching SHA-256 checksum file. Verify the contents and retain license and dependency notices. Exclude repository review guides from packages. Do not run upstream publishing workflows for this fork.

Describe the behavior changed, tests run and remaining gaps in the pull request. Credit adapted work in the changelog with the relevant change. Review file handling against [the security model](SECURITY_MODEL.md) and follow [the reporting guidance](SECURITY.md) for sensitive findings.
