/* Copyright 2026 Joey Qytyku */
/* SPDX-License-Identifier: ISC */

char* strrchr(const char* str, int c)
{
	const char* last = 0;

	do {
		if (*str == (char)c)
         last = str;
	} while (*str++ != 0);

	return (char*)last;
}
