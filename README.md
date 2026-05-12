# STM32F411xE GPIO Driver Simulation

A register-level GPIO driver simulation based on the STM32F411xE microcontroller, written in C. The driver manipulates GPIO registers as expected on real hardware, with a simulation layer that models the silicon behaviour and logs pin state changes to the console.

This project demonstrates embedded systems concepts including memory-mapped register manipulation, atomic bit set/reset via BSRR, read-modify-write register patterns, and hardware-accurate GPIO configuration — without requiring a physical microcontroller.

---

## Reference Material

All register definitions, bit field layouts, reset values, and base addresses are sourced directly from the official ST documentation:

- **RM0383** — STM32F411xC/E Reference Manual (GPIO chapter: Section 8.4)
- **STM32F411xE Datasheet** — Memory map: Section 2.3

---

## Project Structure

```
stm32f411-gpio-sim/
├── include/
│   ├── stm32f411xe.h      # Register structs, base addresses, bit definitions
│   ├── gpio_driver.h      # Driver API — what firmware calls
│   └── gpio_sim.h         # Simulation layer API
├── src/
│   ├── gpio_driver.c      # Driver implementation — register manipulation
│   └── gpio_sim.c         # Simulation engine — models hardware behaviour
├── main.c                 # Demo — realistic firmware usage
└── README.md
```

### Layer separation

The project is split into three layers:


| Layer      | Files             | Purpose                                            |
| ------------ | ------------------- | ---------------------------------------------------- |
| Register   | `stm32f411xe.h`   | Mirrors the hardware register layout exactly       |
| Driver     | `gpio_driver.h/c` | Register manipulation — portable to real hardware |
| Simulation | `gpio_sim.h/c`    | Models silicon behaviour, logs output to console   |

The driver layer has no knowledge of the simulation layer. `gpio_driver.c` operates only on `GPIO_TypeDef` register pointers and can be compiled for a real STM32F411.

---

## Building and Running

### Requirements

- GCC (MinGW on Windows, native on Linux/macOS)

### Compile and run

```bash
gcc -I./include src/gpio_driver.c src/gpio_sim.c main.c -o gpio_sim
./gpio_sim
```

On Windows:

```bash
gcc -I./include src/gpio_driver.c src/gpio_sim.c main.c -o gpio_sim.exe
gpio_sim.exe
```

---

## Expected Output

```
[GPIO SIM] Simulation initialised — all ports set to reset state
Configuring PA5 as output (onboard LED)
[GPIO SIM] GPIOA Pin 5: configured as OUTPUT | PUSH-PULL | LOW SPEED | NO PULL
Turning LED on (PA5 HIGH)
[BSRR]     GPIOA Pin 5: ATOMIC SET
[GPIO SIM] GPIOA Pin 5: STATE -> HIGH
Turning LED off (PA5 LOW)
[BSRR]     GPIOA Pin 5: ATOMIC RESET
[GPIO SIM] GPIOA Pin 5: STATE -> LOW
Toggling PA5 (should go HIGH)
[BSRR]     GPIOA Pin 5: ATOMIC SET
[GPIO SIM] GPIOA Pin 5: STATE -> HIGH
Toggling PA5 again (should go LOW)
[BSRR]     GPIOA Pin 5: ATOMIC RESET
[GPIO SIM] GPIOA Pin 5: STATE -> LOW
Configuring PC13 as input with pull-up (user button)
[GPIO SIM] GPIOC Pin 13: configured as INPUT | PUSH-PULL | LOW SPEED | PULL-UP
Simulating button not pressed (PC13 HIGH via pull-up)
[SIM INPUT] GPIOC Pin 13: external signal -> HIGH
[GPIO SIM] GPIOC Pin 13: STATE -> HIGH
[FIRMWARE] Button read: NOT PRESSED
Simulating button pressed (PC13 LOW)
[SIM INPUT] GPIOC Pin 13: external signal -> LOW
[GPIO SIM] GPIOC Pin 13: STATE -> LOW
[FIRMWARE] Button read: PRESSED
```

---

## Output Explained

### Register dump — MODER after PA5 configured as output

```
MODER: 0xA8000400
```

`0xA8000000` is the GPIOA reset value per RM0383. The additional `0x00000400` represents pin 5's mode bits (bits 11:10) set to `01` (output mode). Pin position is calculated as `pin * 2 = 10`, so bit 10 is set.

### Register dump — MODER after DEINIT

```
MODER: 0xA8000000
```

DeInit clears pin 5's bits using a read-modify-write operation without disturbing any other pin's configuration. MODER returns to its reset value.

### LCKR after DEINIT

```
LCKR: 0x00010020
```

Bit 16 (`0x10000`) is LCKK (lock key active) and bit 5 (`0x20`) is LCK5 (pin 5 locked). DeInit intentionally does not clear LCKR — on real hardware the lock register cannot be cleared until the next chip reset, so this behaviour is hardware accurate.

### Why BSRR instead of ODR for writes

Writing to ODR requires a read-modify-write operation. If an interrupt fires between the read and the write it could corrupt the result. BSRR is a write-only register that performs atomic set/reset in a single operation — bits 15:0 set pins, bits 31:16 clear pins. If both set and reset bits are written for the same pin, set takes priority.

---

## GPIO Registers Implemented


| Register | Offset | Description                                           |
| ---------- | -------- | ------------------------------------------------------- |
| MODER    | 0x00   | Pin mode — input, output, alternate function, analog |
| OTYPER   | 0x04   | Output type — push-pull or open-drain                |
| OSPEEDR  | 0x08   | Output speed — low, medium, high, very high          |
| PUPDR    | 0x0C   | Pull-up / pull-down resistor selection                |
| IDR      | 0x10   | Input data register — current pin voltage            |
| ODR      | 0x14   | Output data register — driven output state           |
| BSRR     | 0x18   | Bit set/reset — atomic pin control                   |
| LCKR     | 0x1C   | Configuration lock register                           |
| AFRL     | 0x20   | Alternate function selection pins 0–7                |
| AFRH     | 0x24   | Alternate function selection pins 8–15               |

---

## Driver API

```c
GPIO_STATUS_T GPIO_INIT(GPIO_TypeDef *gpio, GPIO_PORT_T port, const GPIO_InitTypeDef *init);
GPIO_STATUS_T GPIO_DEINIT(GPIO_TypeDef *gpio, GPIO_PORT_T port, uint8_t pin);
GPIO_STATUS_T GPIO_WRITEPIN(GPIO_TypeDef *gpio, GPIO_PORT_T port, uint8_t pin, GPIO_PINSTATE_T state);
GPIO_STATUS_T GPIO_READEPIN(GPIO_TypeDef *gpio, GPIO_PORT_T port, uint8_t pin, GPIO_PINSTATE_T *state);
GPIO_STATUS_T GPIO_TOGGLEPIN(GPIO_TypeDef *gpio, GPIO_PORT_T port, uint8_t pin);
GPIO_STATUS_T GPIO_LOCKPIN(GPIO_TypeDef *gpio, GPIO_PORT_T port, uint8_t pin);
```

All functions return `GPIO_STATUS_T` — a status code rather than void, following standard embedded C practice where exceptions are unavailable and the caller must be able to detect failure.

---

## Key Concepts Demonstrated

**Volatile registers** — all register fields are declared `volatile uint32_t`, preventing the compiler from caching register reads or optimising away writes.

**Read-modify-write pattern** — register writes always clear target bits first then set the new value, preserving the configuration of other pins sharing the same register.

**Atomic BSRR operation** — pin writes use BSRR rather than ODR to eliminate the read-modify-write race condition that would occur if an interrupt fired mid-operation.

**Hardware reset values** — the simulation initialises registers to their RM0383 reset values (e.g. GPIOA MODER = `0xA8000000`) rather than zero, accurately reflecting the chip's power-on state.

**Input simulation** — `GPIO_SIM_SETINPUTPIN()` drives IDR directly to simulate external signals, modelling how a real voltage change on a physical pin would be reflected in the input data register.
