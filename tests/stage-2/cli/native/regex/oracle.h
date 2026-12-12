/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_REGEX_ORACLE_H
#define WOVE_REGEX_ORACLE_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <regex.h>
void fixture_configure(uint32_t attempts, uint32_t releases, uint32_t errors);
void fixture_pattern(const uint8_t *input, size_t width, int flags);
int fixture_flags(int flags);
bool fixture_match(const regmatch_t *match);
int fixture_regcomp(regex_t *preg, const char *pattern, int flags);
size_t fixture_regerror(int error, const regex_t *preg, char *output, size_t capacity);
void fixture_regfree(regex_t *preg);
void fixture_exec_expect(uint32_t calls, uint32_t effects);
void fixture_expect_refusal(void);
void fixture_execution(const uint8_t *input, size_t width, size_t count, regmatch_t *matches, size_t capacity, int flags);
int fixture_exec_flags(int flags);
int fixture_regexec(const regex_t *preg, const char *input, size_t count, regmatch_t *matches, int flags);
#define regcomp fixture_regcomp
#define regerror fixture_regerror
#define regexec fixture_regexec
#define regfree fixture_regfree
#endif
