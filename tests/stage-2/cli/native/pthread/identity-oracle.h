/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_PTHREAD_IDENTITY_ORACLE_H
#define WOVE_PTHREAD_IDENTITY_ORACLE_H
#include <pthread.h>
pthread_t screen_peer(void);
int screen_start(void);
int screen_stop(void);
int screen_expected(int which);
#endif
