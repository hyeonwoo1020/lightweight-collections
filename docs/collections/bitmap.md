# Bitmap

[All collections](../../README.md#collections) · [`bitmap.h`](../../include/lwc/bitmap.h) · [한국어](../ko/collections/bitmap.md)

The header-only `LWC_BITMAP` template takes a positive integer constant expression for the number of bits. Each object contains only a `uint32_t` array named `words`. Assigning the object makes an independent copy.

```c
#include <lwc/bitmap.h>

#define LWC_TEMPLATE LWC_BITMAP(channel_flags, 10)
#include <lwc/template.h>

int main(void) {
    channel_flags active = LWC_BITMAP_TMPL_INITIALIZER;

    if(!channel_flags_set(&active, 9))
        return 1;

    return channel_flags_test(&active, 9) ? 0 : 1;
}
```

- **Initialization** — Use `LWC_BITMAP_TMPL_INITIALIZER` or call `channel_flags_init(&active)` to start with all bits clear. The [channel flags example](../../examples/basic/src/bitmap.c) saves a copy before turning off channel 9.
- **Single bits** — `set`, `unset` and `flip` set, clear and invert a bit. They return `true` for indices 0 through 9 in this example, even if the requested value already matches. Other indices return `false` without changes. `test` returns `true` only for a valid, set bit.
- **Storage** — Bit 0 is the least significant bit of `words[0]`. You can update the words directly. Queries ignore unused high bits in the last word. Both `clear` and `fill` zero those bits while setting all usable bits to zero or one, respectively.
- **Queries** — `get_capacity` returns the declared bit count and `get_count` counts set bits across the words. `is_empty` stops at the first set bit and `is_full` stops at the first clear bit.
- **Bit counting** — GCC and Clang use a population count builtin. On x86 and x64 they use it only when the compilation target enables `POPCNT`. MSVC on x86 and x64 checks for `POPCNT` on the first call per thread and caches the result. The portable fallback uses SWAR.
- **Cost** — Single-bit operations and `get_capacity` take O(1) time. Other operations take O(w) time in the worst case for w words.
