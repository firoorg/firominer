Firominer v1.7.0 adds a hung-GPU watchdog, restarts the miner from the desktop launcher after a GPU error or hang, and compiles each block's CUDA kernel once for GPUs of the same kind.

### Changes

- Hung-GPU watchdog: firominer warns when a GPU has not finished a search batch for three minutes. With `--exit` it then exits, so a script or the launcher can restart it. A shutdown that `--exit` triggers after a mining error now returns exit code 5 instead of 0; a requested stop still returns 0.
- The launcher starts the miner with `--exit` and restarts it after five seconds when it stops by itself, or stops answering, after it had been mining. After three restarts without a launch lasting 30 minutes, it leaves the miner stopped and reports the failure. A miner that fails before it has mined at all since you started it is not restarted, so a setup problem is reported straight away.
- On a rig with more than one GPU, the third restart runs without `--exit`: a GPU that fails again is left idle while the other GPUs keep mining, and a notice says that it was the last restart. The launcher does not restart the miner for that GPU again; stop and start mining to retry it.
- CUDA compiles each block's FiroPoW kernel once and shares it between GPUs of the same compute capability, instead of compiling it once per GPU.
- Solo mining polls the node every 500 ms by default, as documented, instead of every 1000 ms. Set `--farm-recheck` to change it.
- Fixed data races in simulation and benchmark mode (`-Z`, `-M`).

### Downloads and compatibility

| Package variant | Requirements |
| --- | --- |
| `cuda12.9-opencl` | NVIDIA driver 575.57.08 or newer on Linux, or 576.57 or newer on Windows. Includes CUDA, OpenCL, and CPU diagnostics. |
| `opencl` | A vendor OpenCL driver for GPU mining. Includes OpenCL and CPU diagnostics. Use this variant on machines without a suitable NVIDIA driver. |

Packages target compatible Ubuntu 22.04 or newer x86-64 systems and Windows 10/11 x64. The Linux GUI requires X11 or XWayland; native Wayland plugins are not included. CUDA runtime/compiler libraries and the Windows Visual C++ runtime are bundled. GPU drivers must be installed separately; a full CUDA Toolkit installation is unnecessary.

Extract the entire archive and keep its directory layout intact. Start `./bin/firominer-gui` on Linux or `bin\firominer-gui.exe` on Windows. The GUI supports Mainnet Stratum pool mining and direct solo mining against your own Firo node. Other networks and advanced options remain available through `./bin/firominer` or `.\bin\firominer.exe`. Windows packages also include the editable `bin\mine_firo.bat` launcher.

See the included `docs/GUI.md` for launcher use and `docs/TESTING.md` for command-line examples and verification. `SHA256SUMS-v1.7.0.txt` covers all four downloadable archives, and each archive includes an internal manifest. Keep the bundled `sources/` directory and license notices with redistributed packages.

### Validation

Publication is gated on core tests, AddressSanitizer/UndefinedBehaviorSanitizer, ThreadSanitizer, Linux and Windows CUDA/OpenCL package builds, GUI and solo-node tests, relocated-package smoke tests, and checksum verification. Linux package checks load both the bundled offscreen and X11 Qt plugins. GUI tests run on Qt 6.2 and 6.4 on Linux and Qt 6.8 on Windows. The workflow also verifies that the tag matches the source version and is on main.

The release workflow does not exercise physical GPU mining or accepted live-pool or solo blocks. The watchdog and the launcher restarts were tested with injected faults and a test miner, and the shared CUDA kernel was not run on physical GPUs. No measured hashrate increase is claimed. Keep host solution verification enabled, and use `--cl-no-subgroup` if needed for driver compatibility.

[Full changes since v1.6.0](https://github.com/firoorg/firominer/compare/v1.6.0...v1.7.0). Includes [#42](https://github.com/firoorg/firominer/pull/42), [#44](https://github.com/firoorg/firominer/pull/44) and [#45](https://github.com/firoorg/firominer/pull/45).
