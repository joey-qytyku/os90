/* Copyright 2026 Joey Qytyku
/* SPDX-License-Identifier: ISC */

struct ret {
    int quot;
    int rem;
} div(
	int n,
	int d)
{
	struct ret r;
	r.quot = n / d;
	r.rem  = n % d;
}
