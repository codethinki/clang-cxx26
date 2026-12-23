// The runtime links with programs of either setting for wide printf formats.
// libc++ defines _CRT_STDIO_ISO_WIDE_SPECIFIERS, the default is the legacy one.

// RUN: %clangxx_profgen -o %t.legacy %s
// RUN: %run %t.legacy
// RUN: %clangxx_profgen -D_CRT_STDIO_ISO_WIDE_SPECIFIERS=1 -o %t.iso %s
// RUN: %run %t.iso

#include <stdio.h>

int main() { return printf("%d\n", 1) != 2; }
