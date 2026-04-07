# RP2040 Debug Marker Reference

This file maps marker characters seen on UART to their source files and meaning.
It focuses on markers visible in recent boot traces like:

- `ABCEZN...`
- `...>H271...`
- mixed NSH/serial marker streams

## 1) Early boot markers (`ABCEZ`)

Source file:

- `PX4-Autopilot/platforms/nuttx/NuttX/nuttx/arch/arm/src/rp2040/rp2040_start.c`

Markers:

- `A`: UART low-level setup complete (`rp2040_lowsetup()` done)
- `B`: `.data` copy complete
- `C`: early serial init phase complete
- `D`: userspace init complete (only protected build path)
- `E`: board initialize complete
- `Z`: handing off to `nx_start()`

## 2) NSH console/session progress markers

Primary source files:

- `PX4-Autopilot/platforms/nuttx/NuttX/apps/nshlib/nsh_consolemain.c`
- `PX4-Autopilot/platforms/nuttx/NuttX/apps/nshlib/nsh_session.c`

Important note:

- In the current tree these marker macros are currently set to disabled comments in the RP2040 blocks:
  - `nshcprogress(c)` in `nsh_consolemain.c`
  - `nshprogress(c)` in `nsh_session.c`
- If these markers still appear on board, it usually means an older firmware image is flashed, or another marker source is active.

Common NSH markers and intent:

- `5`, `6`, `7`, `8`, `9`: major `nsh_consolemain()` lifecycle checkpoints
- `A`: stdio rebind succeeded in console bring-up
- `f`: stdio rebind failed path
- `B/C/D/E/F/O/u/G/H/J/K/L/N/j/h/...`: RP2040 stdio recovery branch checkpoints
- `P`, `p`: before/after prompt or parse call in `nsh_session`
- `L`, `R`, `l`, `S`: readline checkpoints (`R` before, `l` after, `S` success)
- `E`, `X`: EOF/retry control points

## 3) Serial driver markers (active and very relevant)

Source file:

- `PX4-Autopilot/platforms/nuttx/NuttX/nuttx/drivers/serial/serial.c`

These are currently active in RP2040 paths and can dominate traces.

Common markers:

- `@`, `$`: UART open-path progression
- `b` or `B`: nonblocking/blocking open flag state
- `0`, `1`, `F`, `m`, `M`: `open_count` state markers
- `>H`: direct hardware RX byte received in bounded polling window
- `K`: keepalive CR injection fallback
- `d`: RX interrupt disable point in legacy wait path
- `1`, `2`, `3`, `4`: semaphore wait/retry sub-steps in read wait branch
- `5x`: RP2040 safety gate fallback in read wait path
- `I`: marker in receive waiting path

Why `>H271` can appear:

- `>H` is emitted by the serial receive path when a byte is obtained from HW RX polling.
- `2`/`7`/`1` can come from adjacent serial/NSH progress emitters interleaving on UART output.
- The stream is often interleaved from multiple contexts (task + IRQ + SMP paths), so these are not always a single linear state machine.

## 4) Raw fault/pause markers

HardFault source file:

- `PX4-Autopilot/platforms/nuttx/NuttX/nuttx/arch/arm/src/armv6-m/arm_hardfault.c`

Markers:

- `!FAULT! PC=... LR=... SP=...`: raw hardfault print banner
- `TASK:... PID=... SP=... SZ=... USED=...`: raw task stack dump block (current instrumentation)

CPU pause source file:

- `PX4-Autopilot/platforms/nuttx/NuttX/nuttx/arch/arm/src/rp2040/rp2040_cpupause.c`

Markers:

- `[` and `]`: enter/exit of `up_cpu_paused()`
- `T`: timeout marker in pause/resume handshake path

## 5) Marker strings currently visible in your trace and likely origin

- `ABCEZ...`: `rp2040_start.c` boot progress
- `...A` near NSH handoff: `nsh_consolemain.c` rebind success marker
- `...>H...`: `serial.c` direct RX success marker
- `...L...R...l...`: `nsh_session.c` readline checkpoints (if enabled in built binary)
- `!FAULT!...`: `arm_hardfault.c` raw fault dump

## 6) Quick disable targets (for future manual edits)

If you want to suppress most marker noise later, the high-impact files are:

1. `PX4-Autopilot/platforms/nuttx/NuttX/nuttx/drivers/serial/serial.c`
2. `PX4-Autopilot/platforms/nuttx/NuttX/apps/nshlib/nsh_session.c`
3. `PX4-Autopilot/platforms/nuttx/NuttX/apps/nshlib/nsh_consolemain.c`
4. `PX4-Autopilot/platforms/nuttx/NuttX/nuttx/arch/arm/src/rp2040/rp2040_start.c`
5. `PX4-Autopilot/platforms/nuttx/NuttX/nuttx/arch/arm/src/rp2040/rp2040_cpupause.c`
6. `PX4-Autopilot/platforms/nuttx/NuttX/nuttx/arch/arm/src/armv6-m/arm_hardfault.c`
