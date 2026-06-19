// Copyright 2026 The IREE Authors
//
// Licensed under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include "iree/base/printf.h"

// The Quidditch device links against the snitch_cluster runtime, which bundles
// its own (mpaland) printf that exports the same public symbols (vsnprintf_,
// printf_, fctprintf, ...). Linking eyalroz/printf as a separate library would
// produce duplicate-symbol errors, yet the snitch printf lacks the va_list
// callback entry point (vfctprintf) that IREE needs. Compile eyalroz/printf
// directly into this TU with PRINTF_VISIBILITY=static so its symbols are
// internal and cannot clash, exposing vsnprintf_/vfctprintf only to the wrappers
// below. This is the upstream-documented mechanism for embedding the library.
#define PRINTF_VISIBILITY static

// eyalroz/printf calls putchar_ from printf_/vprintf_ (stdout output). IREE only
// uses snprintf_/vsnprintf_/vfctprintf so it is never called, but the library
// compiles unconditionally and needs the symbol.
static void putchar_(char c) { (void)c; }

#include "printf/printf.c"

int iree_snprintf(char* buffer, size_t count, const char* format, ...) {
  va_list varargs;
  va_start(varargs, format);
  int result = vsnprintf_(buffer, count, format, varargs);
  va_end(varargs);
  return result;
}

int iree_vsnprintf(char* buffer, size_t count, const char* format,
                   va_list varargs) {
  return vsnprintf_(buffer, count, format, varargs);
}

int iree_fctprintf(iree_printf_callback_t callback, void* user_data,
                   const char* format, ...) {
  va_list varargs;
  va_start(varargs, format);
  int result = vfctprintf(callback, user_data, format, varargs);
  va_end(varargs);
  return result;
}

int iree_vfctprintf(iree_printf_callback_t callback, void* user_data,
                    const char* format, va_list varargs) {
  return vfctprintf(callback, user_data, format, varargs);
}
