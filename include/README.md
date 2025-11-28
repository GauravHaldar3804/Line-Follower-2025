# include/

This directory holds project header files (.h) used across the firmware.

Purpose

- Share declarations, constants and prototypes between `src/` files.
- Keep public interfaces for modules (for example `LineSensor.h`) here.

How to use

Include headers from `src/` with double quotes, for example:

```cpp
#include "LineSensor.h"
```

Conventions

- Header files end with `.h`.
- Keep implementation in `src/*.cpp` and declarations in headers.

See the GCC/C++ docs for more on header files and include guards.
