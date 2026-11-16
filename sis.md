---
title: SIS - Simple Instruction Simulator
date: 2026-11-09
author: Jiri Gaisler (<jiri@gaisler.se>)
tags: [markdown, documentation, web-dev]
draft: false
---

# SIS - Simple Instruction Simulator

*Author: Jiri Gaisler (<jiri@gaisler.se>)*

SIS Manual © 2026 by Jiri Gaisler.

This work is licensed under Creative Commons Attribution 4.0 International (CC
BY 4.0). To view a copy of this license, visit
[https://creativecommons.org/licenses/by/4.0/](https://creativecommons.org/licenses/by/4.0/)

## Introduction

SIS is a SPARC V7/V8 and RISC-V RV32IMACFD architecture simulator. It consist
of three main parts: an event-based simulator core, a cpu (SPARC/RISCV)
emulation module and system-specific memory and peripheral modules.

SIS can emulate six specific systems:

| System       | Description                                               |
| ------------ | --------------------------------------------------------- |
| **`ERC32`**  | ERC32 SPARC V7 processor                                  |
| **`LEON2`**  | LEON2 SPARC V8 processor                                  |
| **`LEON3`**  | LEON3 SPARC V8 processor                                  |
| **`GR740`**  | LEON4 SPARC V8 processor                                  |
| **`GRISCV`** | RISC-V (RV32IMACFD) processor with GRLIB peripherals      |
| **`RV32`**   | RISC-V (RV32IMACFD) processor with CLINT and ns16550 UART |

The LEON3/4 and RISC-V emulation supports SMP with up to eight processor cores.

## Invoking sis

The simulator is started as follows:

```
sis [options] [file]
```

The following options are recognized:

| Option                     | Description                                                                                                                                                                                                                   |
| -------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **`-help`**                | Display a help message                                                                                                                                                                                                        |
| **`-erc32`**               | Emulate the SPARC V7 ERC32 processor                                                                                                                                                                                          |
| **`-leon2`**               | Emulate the SPARC V8 LEON2 processor                                                                                                                                                                                          |
| **`-leon3`**               | Emulate the SPARC V8 LEON3 processor                                                                                                                                                                                          |
| **`-gr740`**               | Emulate a (limited) GR740 SOC device                                                                                                                                                                                          |
| **`-griscv`**              | Emulate a GRISCV (RISCV/GRLIB) SOC device                                                                                                                                                                                     |
| **`-rv32`**                | Emulate a RISC-V RV32IMACFD processor with CLINT module.                                                                                                                                                                      |
| **`-v`**                   | Increase the debug level with 1, to provide more diagnostic messages. Can be added multiple times.                                                                                                                            |
| **`-r`**                   | Start execution immediately without an interactive shell. This is useful for automated testing.                                                                                                                               |
| **`-tlim <value> <unit>`** | Used together with *-r* to limit the amount of simulated time that the simulator runs for before exiting. The following units are recognized: *us*, *ms* and *s*. To limit simulated time to 100 seconds, use: *-tlim 100 s*. |
| **`-c <file>`**            | Read sis commands from *file* at startup.                                                                                                                                                                                     |
| **`-gdb`**                 | Start a gdb server, listening on port 1234. An alternative port can be specified with *-port nn*.                                                                                                                             |
| **`-port <gdb_port>`**     | Use *gdb_port* for the gdb server. Default is port 1234.                                                                                                                                                                      |
| **`-cov`**                 | Enable code coverage and write a coverage file at exit.                                                                                                                                                                       |
| **`-freq <freq>`**         | Set frequency of emulated cpu. This is used by the 'perf' command to calculate the MIPS figure for a particular configuration. The frequency must be an integer indicating the frequency in MHz.                              |
| **`-d <clocks>`**          | Set the the number of *clocks* in each time-slice for multi-processor                                                                                                                                                         |
| **`-rt`**                  | Real-time mode. When enabled, the simulator tries to synchronize the simulator time to the wall (host) time. Useful for interactive programs. Enabled by default when networking is used.                                     |
| **`-extirq <irq_num>`**    | Set the external IRQ that injects a hardware interrupt *irq_num* as soon as the simulated program starts executing.                                                                                                           |
| **`-ift`**                 | Enable the trace of every instruction fetch. Useful for debugging.                                                                                                                                                            |
| **`-nfp`**                 | Disable the simulated FPU, so each FPU instruction will generate an FPU disabled trap.                                                                                                                                        |
| **`-bridge <bridge>`**     | Connect the tap device used for networking to the host *bridge*.                                                                                                                                                              |
| **`-m <cores>`**           | Enable the number of *cores* (2 - 8) in a leon3 or RISC-V multi-processor system.                                                                                                                                             |
| **`-uart1 <device>`**      | Connect UART1 (console) of the simulator to *device*. stdin/stdout is default.                                                                                                                                                |
| **`-uart2 <device>`**      | Connect UART2 (console) of the simulator to *device*. Disabled by default.                                                                                                                                                    |
| **`-nouartrx`**            | When this option is set, it disables UART RX (receive). It disables polling of keyboard input to be sent to the simulated UART port.                                                                                          |
| **`-wrp`**                 | Enable write protection in certain memory regions for the ERC32 processor.                                                                                                                                                    |
| **`-rom8`**                | When enabled, it treats the ROM as an 8-bit wide device for ERC32 processors. Useful when you want to simulate the timing and data-bus behavior of an 8-bit ROM.                                                              |
| **`-uben`**                | Enable console on UART B (ERC32 only).                                                                                                                                                                                        |
| **`file`**                 | The executable file to be loaded must be an SPARC or RISCV ELF file. On start-up, the file is loaded into the simulated memory.                                                                                               |

## Commands

Below is the description of commands that are recognized by the simulator. The
command-line is parsed using GNU readline. A command history of 64 commands is
maintained. Use the up/down arrows to recall previous commands. For more
details, see the readline documentation.

| Command                                     | Description                                                                                                                                                                                                                                                                                                                          |
| ------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| **`batch <file>`**                          | Execute a batch file of SIS commands.                                                                                                                                                                                                                                                                                                |
| **`+bp <address>`**, **`break <address>`**  | Set a breakpoint at *address*.                                                                                                                                                                                                                                                                                                       |
| **`bp`**                                    | Print all breakpoints.                                                                                                                                                                                                                                                                                                               |
| **`delete <num>`**                          | Delete breakpoint *num*. Use `bp` or `break` to see which number is assigned to the breakpoints.                                                                                                                                                                                                                                     |
| **`csr`**                                   | Show RISC-V CSR registers                                                                                                                                                                                                                                                                                                            |
| **`cont [<count>]`**                        | Continue execution at present position, optionally for *count* instructions.                                                                                                                                                                                                                                                         |
| **`dis [<addr>] [<count>]`**                | Disassemble \[*count*\] instructions at address \[*addr*\]. Default values for *count* is 16 and *addr* is the present program counter.                                                                                                                                                                                              |
| **`echo <string>`**                         | Print *string* to the simulator window.                                                                                                                                                                                                                                                                                              |
| **`gdb [<port>]`**                          | Start the gdb server interface. Default port is 1234, but can be overridden using the *port* argument. `gdb` should be started with `target extended-remote localhost:1234`.                                                                                                                                                         |
| **`go <address> [<count>]`**                | Set pc to *address* and resume execution. If *count* is given, `sis` will stop after *count* instructions have been executed.                                                                                                                                                                                                        |
| **`help`**                                  | Print a small help menu for the SIS commands.                                                                                                                                                                                                                                                                                        |
| **`hist [<trace_length>]`**                 | Enable the instruction trace buffer. The *trace_length* last executed instructions will be placed in the trace buffer. A `hist` command without a *trace_length* will display the trace buffer. Specifying a zero trace length will disable the trace buffer.                                                                        |
| **`load  <file_name>`**                     | Load an ELF file into simulator memory.                                                                                                                                                                                                                                                                                              |
| **`mem [<addr>] [<count>]`**                | Display memory at \[*addr*\] for \[*count*\] bytes. Same default values as for the `dis` command.                                                                                                                                                                                                                                    |
| **`quit`**                                  | Exits the simulator.                                                                                                                                                                                                                                                                                                                 |
| **`perf [reset]`**                          | The `perf` command will display various execution statistics. A `perf reset` command will reset the statistics. This can be used if statistics shall be calculated only over a part of the program. The `run` and `reset` command also resets the statisticinformation.                                                              |
| **`reg [<reg_name>] [<value>]`**            | Print or set the CPU registers. `reg` without parameters prints the CPU registers. `reg` *reg_name value* sets the corresponding register to *value*. Valid register names for SPARC are psr, tbr, wim, y, g1-g7, o0-o7 and l0-l7. Valid register names for RISCV-V are mtvec, mstatus, pc, ra, sp, gp, tp, t0-t6, s0-s11 and a0-a7. |
| **`reset`**                                 | Perform a power-on reset. This command is equal to `run 0`.                                                                                                                                                                                                                                                                          |
| **`run [<count>]`**                         | Reset the simulator and start execution from the entry point of the loaded ELF file. If an instruction count is given (*count*), the simulator will stop after the specified number of instructions. The event queue is emptied but any set breakpoints remain.                                                                      |
| **`step`**                                  | Execute one instruction and print it to the simulator console. Equal to command `trace 1`                                                                                                                                                                                                                                            |
| **`sym`**                                   | List symbols and corresponding addresses in the loaded program.                                                                                                                                                                                                                                                                      |
| **`trace [<count>]`**                       | Resume the simulator at the present position and print each execute instruction executes. If an instruction count is given (*count*), the simulator will stop after the specified number of instructions.                                                                                                                            |
| **`wmem <addr data>`**                      | Write *data* to memory at *addr*. Data is written as a 32-bit word.                                                                                                                                                                                                                                                                  |
| **`wp`**                                    | Print all watchpoints                                                                                                                                                                                                                                                                                                                |
| **`+wpr <address>`**                        | Adds an read watchpoint at address <address>.                                                                                                                                                                                                                                                                                        |
| **`-wpr <num>`**                            | Delete read watchpoint *num*. Use *wp* to see which number is assigned to the watchpoints.                                                                                                                                                                                                                                           |
| **`+wpw <address>`**, **`watch <address>`** | Adds an write watchpoint at *address*.                                                                                                                                                                                                                                                                                               |
| **`-wpw <num>`**                            | Delete write watchpoint *num*. Use `wp` to see which number is assigned to the watchpoints.                                                                                                                                                                                                                                          |

Typing a 'Ctrl-C' will interrupt a running simulator.

Short forms of the commands are allowed, e.g 'c' 'co' or 'con' are all
interpreted as 'cont'.

## Emulated Systems

`sis` is capable of emulating four different processor systems:

- **`ERC32`** - ERC32 SPARC V7 processor

- **`LEON2`** - LEON2 SPARC V8 processor

- **`LEON3`** - LEON3 SPARC V8 processor

- **`RISC-V`** - RISC-V (RV32IMACFD) processor

The following sections outline the emulation characteristics of the four
supported systems.

### ERC32 SPARC V7 processor

The radiation-hard ERC32 processor was developed by ESA in the mid-90's for
critical space application. It was used in the control computer for the
International Space Station (ISS) and also in the ATV re-supply ship for the
ISS. The sub-sequent single-chip ERC32SC was used in a multitude of satellites,
launchers and interplanetary probes, and is still being manufactured by Atmel.
See the ESA ERC32 page
[https://www.esa.int/articles/erc32-page-at-estec](https://www.esa.int/articles/erc32-page-at-estec)
for additional information.

Sis emulates the original three-chip version of the ERC32 processor, consisting
of the integer unit (IU), floating-point unit (FPU) and the memort controller
(MEC). The IU is based on the Cypress CY601 SPARC V7 processor, while the FPU
is based on the Meiko FPU. The MEC implements various peripheral functions and
a memory controller. The single-chip verion of ERC32 (ERC32SC/TSC695F) is
functionally identical to the original chip-set, but can operate at a higher
frequency (25 MHz)

The following functions of the ERC32 are emulated by sis:

- IU & FPU with accurate timing
- UART A & B
- Real-time clock
- General purpose timer
- Interrupt controller
- Breakpoint register
- Watchpoint register
- 16 Mbyte ROM
- 16 Mbyte RAM

#### IU and FPU instruction timing

The simulator provides cycle true simulation for ERC32. The following table
shows the emulated instruction timing for IU & FPU:

| Instruction       | Cycles |
| ----------------- | ------ |
| jmpl, rett        | 2      |
| load              | 2      |
| store             | 3      |
| load double       | 3      |
| store double      | 4      |
| other integer ops | 1      |
| fabs              | 2      |
| fadds             | 4      |
| faddd             | 4      |
| fcmps             | 4      |
| fcmpd             | 4      |
| fdivs             | 20     |
| fdivd             | 35     |
| fmovs             | 2      |
| fmuls             | 5      |
| fmuld             | 9      |
| fnegs             | 2      |
| fsqrts            | 37     |
| fsqrtd            | 65     |
| fsubs             | 4      |
| fsubd             | 4      |
| fdtoi             | 7      |
| fdots             | 3      |
| fitos             | 6      |
| fitod             | 6      |
| fstoi             | 6      |
| fstod             | 2      |

The parallel operation between the IU and FPU is modelled. This means that a
FPU instruction will execute in parallel with other instructions as long as no
data or resource dependency is detected. See the 90C602E data sheet for the
various types of dependencies. Tracing using the 'trace' command will display
the current simulator time in the left column. This time indicates when the
instruction is fetched. If a dependency is detected, the following fetch will
be delayed until the conflict is resolved.

The load dependency in the IU is also modelled - if the destination register of
a load instruction is used by the following instruction, an idle cycle is
inserted.

#### UART A and B

UART A is by default connected to the console, while UART B is disabled. Both
UARTs can be connected to any file/device using the -uart1 and -uart2 options
at start-up. The following registers are implemented:

| Register                  | Address    |
| ------------------------- | ---------- |
| UART A RX and TX register | 0x01f800e0 |
| UART B RX and TX register | 0x01f800e4 |
| UART status register      | 0x01f800e8 |

The UARTs generate interrupt 4 and 5 after each received or transmitted
character. The error interrupt is generated if overflow occurs - other errors
cannot occur.

#### Real-time clock and general purpose timer A

The following registers are implemented:

| Register                                 | Address    |
| ---------------------------------------- | ---------- |
| Real-time clock timer                    | 0x01f80080 |
| Real-time clock scaler program register  | 0x01f80084 |
| Real-time clock counter program register | 0x01f80080 |
| General purpose timer                    | 0x01f80088 |
| Real-time clock scaler program register  | 0x01f8008c |
| General purpose timer counter register   | 0x01f80088 |
| Timer control register                   | 0x01f80098 |

#### Interrupt controller

The interrupt controller is implemented as in the MEC specification with the
exception of the interrupt shape register. Since external interrupts are not
possible, the interrupt shape register is not implemented. The only internal
interrupts that are generated are the real-time clock, the general purpose
timer and UARTs. However, all 15 interrupts can be tested via the interrupt
force register.

The following registers are implemented:

| Register                   | Address    |
| -------------------------- | ---------- |
| Interrupt pending register | 0x01f80048 |
| Interrupt mask register    | 0x01f8004c |
| Interrupt clear register   | 0x01f80050 |
| Interrupt force register   | 0x01f80054 |

#### System fault status registers

The system fault status register and fist failing address register are
implemented and updated accordingly. Implemented registers are:

| Register                       | Address    |
| ------------------------------ | ---------- |
| System fault status register   | 0x01f800a0 |
| First failing address register | 0x01f800a4 |

#### ERC32 Memory interface

The following memory areas are valid for the ERC32 simulator:

| Register                | Address        |
| ----------------------- | -------------- |
| 0x00000000 - 0x01000000 | ROM (16 Mbyte) |
| 0x02000000 - 0x03000000 | RAM (16 Mbyte) |
| 0x01f80000 - 0x01f800ff | MEC registers  |

Access to unimplemented MEC registers or non-existing memory will result in a
memory exception trap.

The memory configuration register is used to define available memory in the
system. The fields RSIZ and PSIZ are used to set RAM and ROM size, the
remaining fields are not used. NOTE: after reset, the MEC is set to decode 4
Kbyte of ROM and 256 Kbyte of RAM. The memory configuration register has to be
updated to reflect the available memory.

The waitstate configuration register is used to generate waitstates. This
register must also be updated with the correct configuration after reset.

The memory protection scheme is implemented - it is enabled through bit 3 in
the MEC control register.

The following registers are implemented:

| Register                         | Address    |
| -------------------------------- | ---------- |
| MEC control register             | 0x01f80000 |
| Memory control register          | 0x01f80010 |
| Waitstate configuration register | 0x01f80018 |
| Memory access register 0         | 0x01f80020 |
| Memory access register 1         | 0x01f80024 |

#### Watchdog

The watchdog is implemented as in the specification. The input clock is always
the system clock regardless of WDCS bit in MEC configuration register.

The following registers are implemented:

| Register                              | Address    |
| ------------------------------------- | ---------- |
| Watchdog program/acknowledge register | 0x01f80060 |
| Watchdog trap door set register       | 0x01f80064 |

#### Software reset register

Implemented as in the specification (0x01f800004, write-only).

#### ERC32 Power-down mode

The power-down register (0x01f800008) is implemented as in the specification.
During power-down, the simulator skips time until next event in the event
queue. Ctrl-C in the simulator window will exit the power-down mode.

#### MEC control register

The following bits are implemented in the MEC control register:

| Bit | Name | Function                 |
| --- | ---- | ------------------------ |
| 0   | PRD  | Power-down mode enable   |
| 1   | SWR  | Soft reset enable        |
| 2   | APR  | Access protection enable |

### LEON2 emulation

In LEON2 mode, SIS emulates a LEON2 system as defined in the LEON2 IP manual.
The emulated system includes the LEON2 standard peripherals, 16 Mbyte ROM and
16 Mbyte RAM. The SPARC emulation supports an FPU but not the LEON2 MMU.

To start sis in LEON2 mode, use the -leon2 switch.

#### LEON2 peripherals

SIS emulates one LEON2 UART, the interrupt controller and the timer unit. The
interrupt controller is implemented as described in the LEON2 IP manual, with
the exception of the interrupt level register. Secondary interrupts are not
supported. The timer unit is configured with two timers and separate interrupts
(8 and 9). The scaler is configured to 16 bits, while the counters are 32 bits.
The UART generates interrupt 3.

#### LEON2 Memory interface

The following memory areas are valid for LEON2:

| Address                 | Type           |
| ----------------------- | -------------- |
| 0x00000000 - 0x01000000 | ROM (16 Mbyte) |
| 0x40000000 - 0x41000000 | RAM (16 Mbyte) |
| 0x80000000 - 0x80000100 | APB bus        |

Access to non-existing memory will result in a memory exception trap.

#### LEON2 Power-down mode

The LEON2 power-down register (0x80000018) is supported. When power-down is
entered, time is skipped forward until the next event in the event queue. A
Ctrl-C in the simulator window will exit the power-down mode.

### LEON3 emulation

In LEON3 mode, SIS emulates a LEON3 system as defined in the GRLIP IP manual.
The emulated system includes the standard peripherals such as APBUART, GPTIMER,
IRQMP and SRCTRL. The emulated system includes 32 Mbyte ROM and 32 Mbyte RAM.
The SPARC emulation supports an FPU but not the LEON3 MMU.

To start sis in LEON3 mode, use the -leon3 switch.

#### LEON3 peripherals

The following IP cores from GRLIB are emulated in LEON3 mode:

| IP Core | Address    | Interrupt |
| ------- | ---------- | --------- |
| APBMAST | 0x80000000 | -         |
| APBUART | 0x80000100 | 3         |
| IRQMP   | 0x80000200 | -         |
| GPTIMER | 0x80000300 | 8, 9      |
| GRETH   | 0x80000B00 | 6         |

#### LEON3 Memory interface

The following memory areas are valid for LEON3:

| Address                 | Type           |
| ----------------------- | -------------- |
| 0x00000000 - 0x01000000 | ROM (16 Mbyte) |
| 0x40000000 - 0x41000000 | RAM (64 Mbyte) |
| 0x80000000 - 0x81000000 | APB bus        |
| 0xFFFFF000 - 0xFFFFFFFF | AHB plug&play  |

Access to non-existing memory will result in a memory exception trap.

#### LEON3 Power-down mode

The LEON3 power-down register (%ars19) is supported. When power-down is
entered, time is skipped forward until the next event in the event queue. A
Ctrl-C in the simulator window will exit the power-down mode.

### GR740 emulation

In GR740 mode, SIS emulates a limited subset of the GR740 quad-core LEON4
system as defined in the GR740 datasheet. The emulated system includes only
standard peripherals such as APBUART, GPTIMER, IRQMP GRETHm and SRCTRL. The
emulated system includes 16 Mbyte ROM and 64 Mbyte RAM. The SPARC emulation
supports an FPU but not the LEON3 MMU.

To start sis in GR740 mode, use the -gr740 switch.

#### GR740 peripherals

The following IP cores from GRLIB are emulated in GR740 mode:

| IP Core | Address    | Interrupt |
| ------- | ---------- | --------- |
| L2CACHE | 0xF0000000 | -         |
| APBMAST | 0xFF900000 | -         |
| APBUART | 0xFF900000 | 3         |
| IRQMP   | 0xFF904000 | -         |
| GPTIMER | 0xFF908000 | 1, 2      |
| GRETH   | 0xFF940000 | 6         |

#### GR740 Memory interface

The following memory areas are valid for GR740:

| Address                 | Type           |
| ----------------------- | -------------- |
| 0x00000000 - 0x04000000 | RAM (64 Mbyte) |
| 0xC0000000 - 0xC1000000 | ROM (16 Mbyte) |
| 0xF0000000 - 0xF0100000 | L2 cache       |
| 0xFF900000 - 0xFFA00000 | APB bus        |
| 0xFFFFF000 - 0xFFFFFFFF | AHB plug&play  |

Access to non-existing memory will result in a memory exception trap.

### RISC-V emulation

In RISC-V mode, SIS emulates a RV32IMACFD processor as defined in the RISC-V
specification 1.9. Two different SOCs can be emulated, GRISCV and a CLINT base
system.

The GRISCV SOC uses the same peripherals and memory maps as a SPARC LEON3
processor. A CLINT based system uses a CLINT core for timers and UARTs with the
following address map:

| Address                 | Type           |
| ----------------------- | -------------- |
| 0x02000000 - 0x02100000 | CLINT          |
| 0x0C000000 - 0x0C200000 | PLIC           |
| 0x10000000 - 0x10000100 | NS16550 UART   |
| 0x20000000 - 0x21000000 | ROM (16 Mbyte) |
| 0x80000000 - 0x84000000 | RAM (64 Mbyte) |

The DTB (device-tree table) is located at the end of ROM (0x20FF0000).

#### RISC-V Power-down mode

The RISC-V power-down feature (WFI) is supported. When power-down is entered,
time is skipped forward until the next event in the event queue. Ctrl-C in the
simulator window will exit the power-down mode.

#### RISC-V Code coverage

Code coverage is currently only supported for 32-bit instructions, i.e. the
C-extension can not be used when code coverage is measured.

#### RISC-V 64-bit timer

The standard RISC-V 64-bit timer is provided and can be read through the time
and timeh CSR.

## Multi-processing

When emulating a LEON3 or RISC-V processor, SIS can emulate up to four cores in
the target system (SMP). The cores are simulated in a round-robin fashion with
a time-slice of 50 clocks. Shorter or longer time-slices can be selected using
-d <clocks>.

To start SIS with SMP, use the switch -m <n> when starting the simulator where
n can be 2 - 4.

## Networking

### Networking Introduction

SIS supports the emulation of the GRLIB/GRETH 10/100 Mbit network interface,
for leon3 and RISC-V targets. The network interface creates a tun/tap interface
on the host, through which ethernet packets can be sent and received.

The tap device is automatically created when the application enables the GRETH
core. The tap can optionally be connected to a host bridge using -bridge br0 or
similar at invocation. Networking requires SIS to be run as root or with sudo.

Networking is currently only supported on 64-bit linux hosts. On other hosts,
the networking emaultion is disabled during compilation.

### Emulation of GRETH

The 10/100 Mbit GRETH interface is emulated accurately and allows execution of
unmodified target applications using the network interface. An ethernet PHY
connected to the GRETH MDIO interface is also emulated and indicates 100 Mbit
connection when accessed.

The ethernet address of the host tap is equal to what the application programs
into the GRETH MAC registers. Care has to be taken so that a valid ethernet
address is choosen or the host can reject the address and a mismatch error will
occur. The ethernet address cannot be changed once it has been set.

DMA operation and interrupt generation operates as defind in the GRETH
specification. There is no support for multi-cast or the EDCL debug support
link.

### Usage

To simplify operation, a bridge should be created on the linux host using brctl
or similar. This will create an isolated environment for network applications.
Installing the lxc package on the host will in most cases automatically create
a bridge called lxcbr0 with subnet 10.0.3.1. The network applications should
then be configured to use an IP on the bridge subnet. Below is an example of
SIS runnig the ttcp performance application under RTEMS:

```
$ sudo ./sis  -riscv ./ttcp.exe -bridge lxcbr0

 SIS - SPARC/RISCV instruction simulator 2.23
 RISCV emulation enabled, 1 cpus online, delta 50 clocks
 Loaded ttcp.exe, entry 0x40000000

sis> run

net: using tap0, ether 829991919191, bridge lxcbr0
greth: driver attached
**** PHY ****
Vendor: 885   Device: 11   Revision: 2
Current Operating Mode: 100 Mbit Full Duplex
Autonegotiation Time: 0ms
>>> ttcp -rs
ttcp-r: buflen=8192, nbuf=2048, align=16384/0, port=5001  tcp
ttcp-r: socket
ttcp-r: accept from 10.0.3.1
ttcp-r: 3012285 bytes in 0.53 real seconds = 5580.46 KB/sec +++
ttcp-r: 453 I/O calls, msec/call = 1.19, calls/sec = 859.35
ttcp-r: 0.0user 0.0sys 0:00real 100% 0i+0d 0maxrss 0+0pf 0+0csw
-----------------------------------------------------------------------
                      CPU USAGE BY THREAD
------------+--------------------------------+---------------+---------
 ID         | NAME                           | SECONDS       | PERCENT
------------+--------------------------------+---------------+---------
 0x09010001 | IDLE                           |      5.643012 |  91.406
 0x0a010001 | UI1                            |      0.000000 |   0.000
 0x0a010002 | ntwk                           |      0.118958 |   1.926
 0x0a010003 | DCrx                           |      0.337919 |   5.472
 0x0a010004 | TTCP                           |      0.074758 |   1.210
------------+--------------------------------+---------------+---------
 TIME SINCE LAST CPU USAGE RESET IN SECONDS:                  6.174651
-----------------------------------------------------------------------
************ MBUF STATISTICS ************
mbufs:2048    clusters: 128    free:  96
drops:   0       waits:   0  drains:   0
      free:2015          data:33          header:0           socket:0
       pcb:0           rtable:0           htable:0           atable:0
    soname:0           soopts:0           ftable:0           rights:0
    ifaddr:0          control:0          oobdata:0
************ INTERFACE STATISTICS ************
***** lo0 *****
Address:127.0.0.1       Net mask:255.0.0.0
Flags: Up Loopback Running Multicast
Send queue limit:50   length:0    Dropped:0
***** gr_eth1 *****
Ethernet Address: 82:99:91:91:91:91
Address:10.0.3.2  Broadcast Address:10.0.3.255 Net mask:255.255.255.0
Flags: Up Broadcast Running Simplex
Send queue limit:50   length:0    Dropped:0
Rx Interrupts:186   Rx Packets:2234  Length:0 Non-octet:0
Bad CRC:0  Overrun:0  Tx Interrupts:0  Maximal Frags:1 GBIT MAC:0
************ IP Statistics ************
             total packets received        2233
 datagrams delivered to upper level        2233
    total ip packets generated here         369
************ TCP Statistics ************
               connections accepted           1
            connections established           1
      conn. closed (includes drops)           1
     segs where we tried to get rtt           2
                 times we succeeded           2
                  delayed acks sent           3
                 total packets sent         369
              ack-only packets sent           5
    window update-only packets sent         363
 control (SYN|FIN|RST) packets sent           1
             total packets received        2233
       packets received in sequence        2230
         bytes received in sequence     3012285
                   rcvd ack packets           2
           bytes acked by rcvd acks           2
 times hdr predict ok for data pkts        2228
*** FATAL ***
fatal source: 5 (RTEMS_FATAL_SOURCE_EXIT)
fatal code: 0 (0x00000000)
RTEMS version: 6.0.0.c1164b650a2754335b15910e6408a9b144aa5162
RTEMS tools: 10.2.1 20200918 (RTEMS 6, RSB ed5030bc24dbfdfac52074ed78cf4231bf1f353d, Newlib 749cbcc)
executing thread ID: 0x08a010004
executing thread name: TTCP
cpu 0 in error mode (tt = 0x101)
 445299412  4004af30:  00000073   ecall
sis>
```

## Interfacing to GDB

SIS can be connected to gdb through a network socket using the gdb remote
interface. Either start SIS with -gdb, or issue the 'gdb' command inside SIS,
and connect gdb with 'target extended-remote localhost:1234'. The port can be
changed using the -port option.

## Code coverage

Code coverage data will be produce if sis is started with the -cov switch. The
coverage data will be stored in a file name same as the file used with the load
command, appended with .cov. For instance, if sis is run with hello.exe, the
coverage data will be stored in hello.exe.cov. The coverage file is created
when the simulator is exited.

The coverage file data consists of a starting address, and a number of coverage
points indicating incremental 32-bit word addresses:

0x40000000 0 0 0 19 9 1 1 1 1 0 .....

The coverage points are in hexadecimal format. Bit 0 (lsb) indicates an
executed instruction. Bit 3 indicates taken branch and bit 4 indicates an
untaken branch. Bits 2 and 3 are currently not used.

For RISC-V, code coverage is only supported for 32-bit instructions, i.e. the
C-extension can not be used when code coverage is measured.

## Building SIS

SIS uses the GNU autoconf system, and can simply be build using `./configure`
followed by `make`. To build a PDF version of the manual, do `make sis.pdf`.

The following custom configure options are recognized:

- **`--enable-l1cache`**

  Enable the emulation of a L1 cache in multi-processor systems. Each core in
  an MP LEON3/RISC-V system will have a 4Kbyte instruction cache and a 4 Kbyte
  data cache. The cache only affects instruction timing, and has no effect on
  instruction behaviour.
