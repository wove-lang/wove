/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_SCATTER_FIXTURE_H
#define WOVE_SCATTER_FIXTURE_H
#include <stddef.h>
#include <stdint.h>
#define FIXTURE_MAX 3
struct fixture_span { unsigned char *data; size_t length; };
/* Write independent buffers using the original descriptor stride and lengths. */
static inline int32_t fixture_scatter(const struct fixture_span *vectors, int32_t count) {
 /* The original count domain and zero result retain native no-access behavior. */
 if (count < 0 || count > FIXTURE_MAX) { return count == -1 ? -17 : -19; }
 /* Zero count never inspects descriptor storage. */
 if (count == 0) { return 7; }
 /* Distinct live buffers expose both original pointer offsets and native lengths. */
 for (int32_t index = 0; index < count; ++index) {
  /* A native null has no pointed storage; nonzero length validity remains the caller's obligation. */
  if (vectors[index].length != 0) { vectors[index].data[0] = (unsigned char)(40 + index); }
 }
 return 42;
}
struct fixture_envelope { struct fixture_span inner; };
/* Nested native fields preserve their actual representation and writable children. */
static inline int32_t fixture_nested(const struct fixture_envelope *vectors, int32_t count) {
 /* Write each actual nested descriptor using its complete original layout. */
 for (int32_t index = 0; index < count; ++index) { vectors[index].inner.data[0] = (unsigned char)(40 + index); }
 return 42;
}
/* Two explicit scatter arrays must share one original call compatibility frontier. */
static inline int32_t fixture_pair(const struct fixture_span *first, int32_t first_count, const struct fixture_span *second, int32_t second_count) {
 return fixture_scatter(first, first_count) + fixture_scatter(second, second_count) == 84 ? 42 : 1;
}
/* A competing ordinary pointer argument retains its own original lender. */
static inline int32_t fixture_other(const struct fixture_span *vectors, int32_t count, const unsigned char *other, size_t length) {
 return length != 0 && other[0] == 0 ? fixture_scatter(vectors, count) : 1;
}
/* An ordinary scoped pointer argument must coexist with every scatter occurrence. */
static inline int32_t fixture_cursor(const struct fixture_span *vectors, int32_t count, unsigned char *other) {
 (void)other; return fixture_scatter(vectors, count);
}
/* Opaque native results retain lifetime only and may not acquire writable authority. */
static inline unsigned char *fixture_opaque(const unsigned char *source, size_t length) {
 (void)source; (void)length; return NULL;
}
#endif
