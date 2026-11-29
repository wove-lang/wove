/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-variable"
typedef void (*callback)(int);
static const char *ordinary = "quote \" and backslash \\";
static const char *utf = u8"bytes λ and // not a comment";
static const int character = L'\n';
static const int escaped = u8'\'';
static const unsigned long long wide = 0x1234abcdefULL;
static const double fraction = 0x1.4p-8 + .5e+2;
int observed(int a, int b, int c) {
	a >>= 3; a <<= 2; a += b; a -= c;
	a *= b; a /= c; a %= b; a &= c; a |= b; a ^= c;
	++a; --b;
	return a->field == b && a != c || a <= b || a >= c ? a << 2 : a >> 1;
}
/* Delimiters in this comment: " ' # } { ... */
#pragma clang diagnostic pop
