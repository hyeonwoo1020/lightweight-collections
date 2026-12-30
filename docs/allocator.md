# Allocator configuration

[All collections](../README.md#collections) · [Dynamic storage](templates.md#dynamic-storage) · [String interning](collections/strintern.md) · [한국어](ko/allocator.md)

With `-DLWC_ENABLE_ALLOCATOR=ON`, include `<lwc/allocator.h>` and link `lwc::lwc`. Dynamic collections and string intern tables share the library-wide allocator, initially `malloc` and `free`. Custom allocators must provide suitable alignment for each stored type.

Set a custom allocator before the first allocation. **Keep it unchanged while any allocation is outstanding.** Before switching, call `fini` on every dynamic collection, empty all string intern tables and release any other blocks. The caller must enforce this rule and synchronize changes with all uses of the allocator.

`lwc_set_allocator(&allocator)` copies both functions from a `struct lwc_allocator`. A NULL pointer or missing function returns `false` and preserves the current pair. `lwc_get_allocator()` returns a copy of the current pair.

The [custom allocator example](../examples/advanced/src/custom_allocator.c) rejects one growth request. The queue keeps `10` and `20`, then accepts `30` on retry. The program calls `fini` before restoring the original allocator.
