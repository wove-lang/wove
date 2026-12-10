/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0 */
#if defined(FIXTURE_REAL)
typedef double Value;
#elif defined(FIXTURE_PAIR)
typedef struct Value { int value; } Value;
#else
typedef int Value;
#endif
/* A genuine object-pointer callback interface supplies the configured complete Value. */
static inline int fixture_invoke(int (*receive)(const void *)) {
 const Value value = {42};
 return receive(&value);
}
/* Observe the original configured object without a representation conversion. */
static inline int fixture_read(const Value *value) {
#if defined(FIXTURE_PAIR)
 return value->value;
#else
 return *value == 42 ? 42 : 1;
#endif
}
/* The typed ABI keeps a distinct private signature for the same Wove receiver. */
static inline int fixture_typed(int (*receive)(const Value *)) {
 const Value value = {42};
 return receive(&value);
}
/* An ordinary by-value native callback shares the canonical leaf resolver. */
static inline int fixture_value(int (*receive)(Value)) {
 const Value value = {42};
 return receive(value);
}
/* Observe the complete original native value supplied by that callback. */
static inline int fixture_value_read(Value value) {
#if defined(FIXTURE_PAIR)
 return value.value;
#else
 return value == 42 ? 42 : 1;
#endif
}
void fixture_drop(void *value);
typedef struct PlainRecord { int value; } PlainRecord;
