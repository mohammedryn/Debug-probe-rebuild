# ARGUS Probe — RP2040 CMSIS-DAP v2 SWD Probe

ARGUS is an independently developed debug probe for the Raspberry Pi Pico W. It implements CMSIS-DAP v2 over USB and uses the RP2040's programmable I/O (PIO) to drive Serial Wire Debug (SWD). The hardware test target is a Raspberry Pi 5 running a custom bare-metal AArch64 kernel.

In the Pi 5 recovery demo, ARGUS retrieved a complete crash record over SWD without halting the core or using a UART. The saved program counter identified the exact instruction that faulted. After a manual switch to a healthy image and a power cycle, the same probe verified that the kernel was running by reading an advancing heartbeat.

## How it works

```text
Host tools ── USB ── [Pico W: USB core → command worker → PIO] ── SWD ── Pi 5
```

One Pico core services USB and tracks the connection. The other processes debug commands and owns the SWD engine. Bounded queues carry requests and replies between them. A session ID keeps replies from an earlier USB connection out of a new one. The SWD implementation handles bus turnaround, acknowledgement, parity, and bounded retries when the target asks the probe to wait.

The probe uses the Pico SDK and TinyUSB. ARGUS implements its own command processing, USB request and reply handling, and PIO wire engine. Raspberry Pi's [Debug Probe firmware](https://github.com/raspberrypi/debugprobe/tree/debugprobe-v2.3.1) serves as the comparison baseline.

The hardware demo used a host reader to drain the Pi kernel's Arm Debug Communications Channel (DCC) through the CPU debug registers. The firmware also includes a boot monitor for instrumented targets that expose a compatible mailbox through a system-memory access port. That monitor can classify a missing boot marker, stalled progress, or a recorded exception. The Pi 5 demo validated the DCC path and manual recovery. Unattended recovery was outside the measured scenario. The target kernel is a separate project.

## Hardware results

### Fault capture and recovery

The test kernel deliberately read an unmapped address after enabling the MMU. ARGUS retrieved all **320 bytes** of the exception record. The matching kernel ELF resolved the saved program counter to the faulting load.

| Evidence | Observed value |
| --- | --- |
| Exception syndrome | `0x96000007`, a level-3 translation fault on a data access |
| Faulting instruction | `ldr x10, [x10]` at `0x800d4` |
| Address the instruction tried to read | `0x105000` |
| Heartbeats after booting the healthy image | `1 → 13 → 14 → 15` |

ARGUS also retrieved the full **86-word timing report** from a single-core real-time kernel on the Pi 5. For the kernel's 1 ms deadline test, the report recorded 32 preemptions, 8 of 8 deadline misses with priority inheritance disabled, and 0 of 8 with it enabled. These are scheduler results from one hardware run. ARGUS carried the report back to the host.

### Comparison with stock

Both firmwares used the same Pico W, GP6/GP7 wiring, and Pi 5. The stock build was adapted for the Pico W and the matching pins. Each run read and verified the same two CoreSight registers. The host ran under WSL2 with USB/IP at a requested SWD clock of 100 kHz. These measurements include host, USB, and wire costs. The actual wire clock was unmeasured.

| Sequential read workload | ARGUS | Stock v2.3.1 |
| --- | ---: | ---: |
| Verified register reads per second | **267.0** | 252.4 |
| Median latency per two-register sample | **6.89 ms** | 7.37 ms |
| p99 latency per two-register sample | **18.11 ms** | 19.39 ms |
| Verified reads | 800 / 800 | 800 / 800 |

ARGUS delivered **5.8% higher throughput** in the sequential test, which ran ARGUS, stock, stock, then ARGUS. In the separate batched test, both firmwares received identical packets. Stock led at **350.3 reads/s**, while the two ARGUS runs delivered **321.6** and **343.9 reads/s**.

### Measured SWD optimization

The original SWD engine issued separate PIO commands for turnaround and acknowledgement. The optimized engine samples both in one read and discards the turnaround bits. That removes one CPU-to-PIO handoff while preserving the configured number of wire cycles.

| Requested SWD clock | Before | After | Reduction |
| --- | ---: | ---: | ---: |
| 100 kHz | 473.5 µs | 456.0 µs | 3.7% |
| 1 MHz | 54.0 µs | 51.0 µs | 5.5% |

The Pico measured the mean duration of a full SWD attempt in instrumented builds. Both builds returned the expected register values and recorded the same number of retries. These figures measure time inside the probe.

## Build and smoke test

Use Pico SDK 2.3.1 with the TinyUSB submodule initialized, Arm GNU Toolchain for `arm-none-eabi`, CMake, Ninja, and picotool. Point `PICO_SDK_PATH` at the SDK checkout.

```sh
cmake -S . -B build/pico-w -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build/pico-w
```

Hold **BOOTSEL** while connecting the Pico W over USB, then copy `build/pico-w/argus.uf2` to its boot volume. For a Pi 5 with SWD enabled in its boot configuration (`enable_jtag_gpio=1`), connect the three signals through the J16 debug connector between the HDMI ports. Power both boards separately and wire them with power disconnected.

| Pi 5 J16 signal | Default Pico W firmware | Pico W hardware benchmark build |
| --- | --- | --- |
| Pin 1 · SWCLK | GP2, physical pin 4 | GP6, physical pin 9 |
| Pin 2 · GND | GND, physical pin 3 | GND, physical pin 8 |
| Pin 3 · SWDIO | GP3, physical pin 5 | GP7, physical pin 10 |

The checked-in pin assignments are in [`firmware/wire.h`](firmware/wire.h). The GP6/GP7 bench build changed those two assignments and kept the optional GP6 power gate disabled.

With Python 3, PyUSB, and access to the probe's USB device (`cafe:4010`), run a debug-port and access-port scan from the repository root.

```sh
python3 -m tools.argusctl --speed 100000 --scan 8
```

The Pi 5 bench returned debug port ID `0x2ba01477` and access port 0 ID `0x24770002`. The host tests use a native C compiler and Python 3 and run without attached hardware.

```sh
tools/test-host.sh
python3 -m unittest discover -s tests -p 'test_*.py'
```
