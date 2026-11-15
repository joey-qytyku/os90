/* Copyright 2025-2026 Joey Qytyku */
/* SPDX-License-Identifier: ISC */

int isspace (int _C)
{
    return _C == ' ' || (_C >= 0x09U && _C <= 0x0DU);
}
