# FRDM-MCXN236 bare-metal CAN-FD (FlexCAN1)

Register-level C for the FRDM-MCXN236 board (MCXN236, Cortex-M33). No NXP SDK
drivers, no CMSIS, no newlib: own register map, startup code and linker script.

- CAN1 on P4_15 (RX) / P4_16 (TX), onboard TJA1057 transceiver, bus on header J13
- CAN-FD: 500 kbit/s nominal, 2 Mbit/s data (BRS), 64-byte payload, ISO CAN-FD
- TX node: sends a 64-byte frame (ID 0x123) every 500 ms
- RX node: checks every byte of the payload and the sequence

## Build
```
make ROLE=TX     # build/can1_fd_tx.{elf,bin,hex}
make ROLE=RX     # build/can1_fd_rx.{elf,bin,hex}
make both
make regcheck SDK_ROOT=/path/to/mcuxsdk   # compare inc/mcxn236_regs.h with NXP headers
```

## LEDs
| LED | TX node | RX node |
|---|---|---|
| Green toggles | frame sent | frame received and verified |
| Red on | previous frame not ACKed | bad frame or overrun |
| Blue on | - | nothing received for 2 s |

## Files
| File | What |
|---|---|
| `inc/mcxn236_regs.h` | hand-written register map (only what is used) |
| `src/startup.c` | vector table, Reset_Handler, chip init |
| `linker/mcxn236_flash.ld` | memory map |
| `src/board.c` | SysTick 1 ms, RGB LED |
| `src/can1_fd.c` | FlexCAN1 CAN-FD driver |
| `src/main.c` | TX / RX application |
| `tools/regcheck.c` | register map cross-check against the NXP SDK |
