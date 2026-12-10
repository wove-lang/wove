// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "native.h"
#include <stddef.h>
static unsigned char *original[4];
static uint32_t original_count[4];
static bool captured[4];

// Observe the exact original address and one bounded native write before returning its alias or null.
void *mutable_cursor(unsigned char *input, uint32_t count, uint32_t slot, int32_t absent) {
 if (slot >= 4) return NULL;
 original[slot] = input;
 original_count[slot] = count;
 captured[slot] = true;
 if (count != 0) input[0] = 42;
 return absent != 0 ? NULL : input;
}

// Keep the secondary input call-scoped while returning only the original destination address.
void *mutable_pair(unsigned char *output, const unsigned char *input, uint32_t count, uint32_t slot) {
 void *result = mutable_cursor(output, count, slot, 0);
 // Both original bounds were checked by the authored Wove bridge before native entry.
 for (uint32_t index = 0; index < count; ++index) {
  output[index] = input[index];
 }
 return result;
}

// An opaque integer representation still retains its source without gaining numeric authority in Wove.
uintptr_t plain_cursor(unsigned char *input, uint32_t count, uint32_t slot) {
 return (uintptr_t)mutable_cursor(input, count, slot, 0);
}

// Original typed arrays retain their own element identity and ordinary exclusive restrictions.
void *mutable_words(uint32_t *input, uint32_t count, uint32_t slot) {
 if (slot >= 4) return NULL;
 original[slot] = (unsigned char *)input;
 original_count[slot] = count;
 captured[slot] = true;
 if (count != 0) input[0] = 42;
 return input;
}

// Compare opaque native bits with the recorded original pointer without borrowing that source again in Wove.
bool cursor_matches(void *cursor, uint32_t slot, uint32_t count, int32_t absent) {
 return slot < 4 && captured[slot] && original_count[slot] == count &&
  cursor == (absent != 0 ? NULL : original[slot]);
}

// The integer alias remains opaque to Wove while the native fixture observes its original identity.
bool plain_matches(uintptr_t cursor, uint32_t slot) {
 return slot < 4 && captured[slot] && cursor == (uintptr_t)original[slot];
}

// Existing alias-value output publication must preserve restrictions inherited from its actual opaque input.
void cursor_output(void *input, void **output) {
 *output = input;
}

// This valid native function does not make a mutable original source a supported alias-output declaration.
void mutable_output(unsigned char *input, uint32_t count, void **output) {
 (void)count;
 *output = input;
}

static uint32_t starts, counts;
// Make repeated original-view evaluation observable in its offset and a separate counter.
uint32_t next_start(void) { return ++starts; }
// Make repeated native count evaluation observable independently of its unchanged value.
uint32_t next_count(void) { ++counts; return 1; }
// Assert both authored argument expressions ran exactly once.
bool evaluated_once(void) { return starts == 1 && counts == 1; }
