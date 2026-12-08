/* Copyright 2025-2026 Joey Qytyku */
/* SPDX-License-Identifier: ISC */

int ispunct (int c)
{
    return  (c >= 0x21 && c <= 0x2F) ||
            (c >= 0x3A && c <= 0x40) ||
            (c >= 0x5b && c <= 0x5F) ||
            (c == 0x60) ||
            (c >= 0x7B && c <= 0x7E);
}
