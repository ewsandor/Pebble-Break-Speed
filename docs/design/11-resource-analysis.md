## 11. Resource Analysis

### 11.1 Memory

| Item | Measured (SDK 4.44 emulators) |
|---|---|
| Code | Release text: 14,568 B emery, 14,476 B flint, 14,540 B gabbro (`arm-none-eabi-size`, v1.2) |
| Static data | 248 B data, 304 B bss; detector state under 256 B |
| Frame buffer | None; frames are processed in the callback |
| Heap | Under 2 KB peak, including two ball windows and the table window |
| Microphone service | About 644 B of the app heap, held from the first capture until exit |

flint (64 KB for code and heap) is the binding constraint. Per-frame CPU and hardware figures
remain E-9.

### 11.2 CPU per frame

A 320-sample frame needs about one multiply-accumulate, one rectify-and-smooth and one compare
per sample: a few thousand cycles, far below 1 % of the 20 ms frame period (E-9). While a pair
is being timed, the app avoids drawing and flash writes (§3.2).

### 11.3 Power

See §8.5.
