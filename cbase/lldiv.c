/* Copyright 2026 Joey Qytyku */
/* SPDX-License-Identifier: ISC */

struct ret {
    long long quot;
    long long rem;
} lldiv(long long n, long long d)
{
	struct ret r;
	r.quot = n / d;
	r.rem  = n % d;
}
