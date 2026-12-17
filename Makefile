# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

# Finish independent test targets after a failure, including recursive Make groups.
ifneq ($(filter test test-%,$(MAKECMDGOALS)),)
MAKEFLAGS += --keep-going
endif

PYTHON ?= python3
NODE ?= node
NPM ?= npm
CLANG ?= clang
CFLAGS ?= -O1 -fno-inline-functions
BUILD_DIR ?= build
export BUILD_DIR
VSCE ?= npx --yes @vscode/vsce@4.1.1
VSCODE_EXTENSION := editors/vscode
VSCODE_PACKAGE := $(BUILD_DIR)/editors/vscode/wove-language.vsix
VSCODE_GRAMMAR := $(VSCODE_EXTENSION)/syntaxes/wove.tmLanguage.json
VSCODE_SOURCES := $(addprefix $(VSCODE_EXTENSION)/,package.json package.json.license \
	language-configuration.json language-configuration.json.license README.md LICENSE)
VSCODE_LICENSES := LICENSE-MIT LICENSE-APACHE
VSCODE_TEST_DIRECTORY := $(BUILD_DIR)/editors/vscode-test
VSCODE_TEST_DEPS := $(VSCODE_TEST_DIRECTORY)/node_modules/.package-lock.json

BUILD_VERSION := $(BUILD_DIR)/version.txt
# Select build metadata through the same compile-time binding used by user modules.
export WOVE_VERSION_PATH := $(abspath $(BUILD_VERSION))
VERSION_GENERATOR := tools/build-info.sh
VERSION_FIXTURES := tests/stage-2/version

STAGE1 := $(BUILD_DIR)/stage-1
STAGE2 := $(BUILD_DIR)/stage-2
BOOTSTRAP_COMPILER := $(STAGE1)/wovec
COMPILER_ROOT := stage-2/wovec.wove
NATIVE_COMPILER := $(STAGE2)/wovec
FINAL_COMPILER := $(BUILD_DIR)/wovec
# General tests share the normal final release compiler; stage checks select their subject explicitly.
TEST_COMPILER ?= $(FINAL_COMPILER)
SELF_HOST_VERIFIED := $(STAGE2)/wovec-self-hosted
SELF_HOST_SMOKE := $(BUILD_DIR)/self-host-smoke
SELF_HOST_FIXTURES := tests/stage-2/self_host
# Name library inputs explicitly so a first build can populate the submodule.
LIB_HASHING := vendor/wove-lib/hashing
LIB_BASE_INPUTS := $(addprefix vendor/wove-lib/base/,base16/base16.wove base62/base62.wove encoder/encoder.wove)
LIB_COMPILER_INPUTS := $(LIB_BASE_INPUTS) \
	vendor/wove-lib/bytes/packed/packed.wove \
	vendor/wove-lib/cli/argv/argv.wove \
	vendor/wove-lib/io/write/write.wove \
	vendor/wove-lib/io/process/process.wove \
	vendor/wove-lib/io/process/files.wove \
	vendor/wove-lib/io/process/child.wove \
	vendor/wove-lib/io/process/descriptors.wove \
	vendor/wove-lib/io/temp/temp.wove \
	vendor/wove-lib/json/json.wove \
	vendor/wove-lib/bytes/writer/writer.wove \
	vendor/wove-lib/text/escape/escape.wove \
	vendor/wove-lib/collections/capacity/capacity.wove \
	vendor/wove-lib/base/base10/base10.wove \
	vendor/wove-lib/bytes/bytes.wove \
	vendor/wove-lib/collections/hash_filter/hash_filter.wove \
	vendor/wove-lib/collections/byte_keys/byte_keys.wove \
	vendor/wove-lib/collections/hash_index/hash_index.wove \
	vendor/wove-lib/collections/hash_map/hash_map.wove \
	vendor/wove-lib/collections/hash_set/hash_set.wove \
	vendor/wove-lib/collections/integer_keys/integer_keys.wove \
	vendor/wove-lib/collections/sort/sort.wove \
	vendor/wove-lib/math/uint128/uint128.wove \
	vendor/wove-lib/path/posix/posix.wove \
	vendor/wove-lib/text/width/width.wove \
	vendor/wove-lib/text/utf8/utf8.wove \
	$(addprefix $(LIB_HASHING)/,hasher/hasher.wove fnv1a/fnv1a.wove blake2b/blake2b.wove)
LIB_SHA_INPUTS := $(addprefix $(LIB_HASHING)/,sha1/sha1.wove sha256/sha256.wove sha32.wove)
# Track live files and directories, including newly added or removed inputs. The /. spelling avoids the stage-2 goal.
COMPILER_INPUTS := wovec.jsonc $(wildcard worker/pool/*.wove worker/pool/*.h) $(LIB_COMPILER_INPUTS) stage-2/. $(sort $(filter-out stage-2,$(shell find stage-2 -print)))
COMPILER_BUILD_INPUTS := $(COMPILER_INPUTS) $(sort $(shell find runtime -print))
BUILD_COMMAND := tools/run-build-command.py
HASHING_FIXTURES := tests/stage-2/hashing
HASHING_CASES := $(HASHING_FIXTURES)/cases.tsv
HASHING_PROGRAMS := $(addprefix $(STAGE2)/hashing/,base62 base16)
HASHING_NATIVE_PROGRAMS := $(addprefix $(STAGE2)/hashing/native/,base62 base16)
BLAKE2B_FIXTURES := $(HASHING_FIXTURES)/blake2b
BLAKE2B_PROBE := $(STAGE2)/hashing/blake2b
SHA_FIXTURES := $(HASHING_FIXTURES)/sha
SHA_PROBE := $(STAGE2)/hashing/sha
SHA_INPUTS := $(LIB_SHA_INPUTS) $(wildcard $(SHA_FIXTURES)/*) tests/support/source_probe/arguments.wove
# Runtime vector/driver files are consumed after the hashing helpers are built.
HASHING_DRIVER_INPUTS := $(HASHING_CASES) $(addprefix $(BLAKE2B_FIXTURES)/,cases.tsv check.sh driver.wove driver.jsonc project.jsonc)
HASHING_FIXTURE_INPUTS := $(HASHING_FIXTURES)/. \
	$(filter-out $(HASHING_DRIVER_INPUTS),$(shell find $(HASHING_FIXTURES) -name __pycache__ -prune -o -print | LC_ALL=C sort | sed 's/ /\\ /g'))
BLAKE2B_SHARED_INPUTS := tests/support/source_probe/arguments.wove
SEED_BLAKE2B_PROBE := $(STAGE1)/hashing/blake2b
JSON_FIXTURES := tests/stage-2/json
JSON_CASES := $(JSON_FIXTURES)/cases.tsv
JSON_PROGRAMS := $(addprefix $(STAGE2)/json/,writer writer_errors control_escapes reader reader_errors utf8 frame kinds symbol_write_errors)
# JSON helpers import production modules and retain only their own fixture membership here.
JSON_UNIT_INPUTS := $(JSON_FIXTURES)/. $(shell find $(JSON_FIXTURES) -name __pycache__ -prune -o -print | LC_ALL=C sort | sed 's/ /\\ /g')
BYTE_SPAN_FIXTURES := tests/stage-2/byte_spans
BYTE_SPAN_PROGRAMS := $(addprefix $(STAGE2)/byte_spans/,writer c_writer emission_products capacity diagnostic tree preparation type_shapes prepared_graph provider_facts selection binding_interval provider_definitions publication_frontier disk_edges binding_view function_lookup member_lookup field_operands fixed_array_walk array_witnesses array_witness_later receiver_states c_argument_modes head_chains completions published template_candidates summaries probe_context equality heads comparison_faults coordinates count_snapshots)
BYTE_SPAN_RUNTIME := $(STAGE2)/byte_spans/runtime
BYTE_SPAN_MACROS := $(STAGE2)/byte_spans/runtime_macros.o
# Runtime manifests and direct native consumers are separate from compiled Wove fixtures.
BYTE_SPAN_RUNTIME_INPUTS := $(addprefix $(BYTE_SPAN_FIXTURES)/,cases.tsv runtime.tsv comparison-faults.tsv completions.args.tsv runtime.c runtime_macros.c)
BYTE_SPAN_SHARED_INPUTS := tests/support/json/table.wove \
	tests/stage-2/graph/targets/entry.wove tests/stage-2/graph/targets/deployment.wove \
	tests/stage-2/cli/native/borrowed-types/misplaced-wove-function.wove
BYTE_SPAN_FIXTURE_INPUTS := $(BYTE_SPAN_FIXTURES)/. \
	$(filter-out $(BYTE_SPAN_RUNTIME_INPUTS),$(shell find $(BYTE_SPAN_FIXTURES) -name __pycache__ -prune -o -print | LC_ALL=C sort | sed 's/ /\\ /g')) \
	$(BYTE_SPAN_SHARED_INPUTS)
C_EXT_VOCABULARY_FIXTURES := tests/stage-2/c_ext_vocabulary
C_EXT_VOCABULARY_PROGRAM := $(STAGE2)/c_ext_vocabulary/helpers
# Other vocabulary fixtures are consumed by the graph/native runners.
C_EXT_VOCABULARY_RUNTIME_INPUTS := $(addprefix $(C_EXT_VOCABULARY_FIXTURES)/,cases.tsv library-cases.jsonc library.jsonc owned.wove unknown.wove unselected.wove protected.wove disabled.wove retired-export.wove retired-owned.wove export.wove precedence.wove export-consumer.c protected.h)
C_EXT_VOCABULARY_INPUTS := $(C_EXT_VOCABULARY_FIXTURES)/. \
	$(filter-out $(C_EXT_VOCABULARY_RUNTIME_INPUTS),$(shell find $(C_EXT_VOCABULARY_FIXTURES) -name __pycache__ -prune -o -print | LC_ALL=C sort | sed 's/ /\\ /g'))
DIAGNOSTIC_FIXTURES := tests/stage-2/diagnostics
# Retain embedded diagnostic fixtures while the host runner reads its manifest at runtime.
DIAGNOSTIC_FIXTURE_INPUTS := $(DIAGNOSTIC_FIXTURES)/. \
	$(filter-out $(DIAGNOSTIC_FIXTURES)/cases.tsv,$(shell find $(DIAGNOSTIC_FIXTURES) -name __pycache__ -prune -o -print | LC_ALL=C sort | sed 's/ /\\ /g'))
DIAGNOSTIC_PROGRAM := $(STAGE2)/diagnostics/json
DIAGNOSTIC_ARGV_OPTIONS := $(STAGE2)/diagnostics/argv_options
DIAGNOSTIC_ARGV_READER := $(STAGE2)/diagnostics/argv_option_reader
DIAGNOSTIC_ARGV_PROFILES := $(STAGE2)/diagnostics/argv_profiles
DIAGNOSTIC_PACKET := $(STAGE2)/diagnostics/packet
DIAGNOSTIC_CAPTURED_FACTS := $(STAGE2)/diagnostics/captured_facts
DIAGNOSTIC_OPERATION_SIGNATURES := $(STAGE2)/diagnostics/operation_signatures
DIAGNOSTIC_REFERENCE := $(STAGE2)/diagnostics/reference
DIAGNOSTIC_FUNCTION_REFERENCE := $(STAGE2)/diagnostics/function_reference
DIAGNOSTIC_ASSIGNMENT_TARGET := $(STAGE2)/diagnostics/assignment_target
DIAGNOSTIC_CALL_REFERENCE := $(STAGE2)/diagnostics/call_reference
DIAGNOSTIC_ARGUMENT_TYPES := $(STAGE2)/diagnostics/argument_types
DIAGNOSTIC_LEXICAL := $(STAGE2)/diagnostics/lexical
DIAGNOSTIC_BUILTIN_NAMES := $(STAGE2)/diagnostics/builtin_names
DIAGNOSTIC_INTEGERS := $(STAGE2)/diagnostics/integer_literals
DIAGNOSTIC_DECLARATIONS := $(STAGE2)/diagnostics/duplicate_declarations
DIAGNOSTIC_RETURNS := $(STAGE2)/diagnostics/return_values
DIAGNOSTIC_INITIALIZER_VALUES := $(STAGE2)/diagnostics/field_initializer_values
DIAGNOSTIC_FIELD_REFERENCE := $(STAGE2)/diagnostics/field_reference
DIAGNOSTIC_INDIRECT_ARITY := $(STAGE2)/diagnostics/indirect_arity
DIAGNOSTIC_GENERIC_ARITY := $(STAGE2)/diagnostics/generic_application_arity
DIAGNOSTIC_GENERIC_TYPE_ARGUMENTS := $(STAGE2)/diagnostics/generic_type_arguments
DIAGNOSTIC_GENERIC_CONSTANT_ARGUMENTS := $(STAGE2)/diagnostics/generic_constant_arguments
DIAGNOSTIC_ARRAY_STORE_TYPES := $(STAGE2)/diagnostics/array_store_types
DIAGNOSTIC_STRUCT_FIELD_STORE_TYPES := $(STAGE2)/diagnostics/struct_field_store_types
DIAGNOSTIC_CONTROL_CONDITION_TYPES := $(STAGE2)/diagnostics/control_condition_types
DIAGNOSTIC_CONTROL_RANGE_BOUND_TYPES := $(STAGE2)/diagnostics/control_range_bound_types
DIAGNOSTIC_CONTROL_RANGE_TYPES := $(STAGE2)/diagnostics/control_range_types
DIAGNOSTIC_FUNCTION_SECTIONS := $(STAGE2)/diagnostics/function_sections
DIAGNOSTIC_FUNCTION_SECTION_READER := $(STAGE2)/diagnostics/function_section_reader
DIAGNOSTIC_CONFIG_READER := $(STAGE2)/diagnostics/config_reader
DIAGNOSTIC_CONFIG_SYNTAX := $(STAGE2)/diagnostics/config_syntax
DIAGNOSTIC_CONFIGURATION := $(STAGE2)/diagnostics/configuration
DIAGNOSTIC_STRUCT_FIELD_INITIALIZER_TYPES := $(STAGE2)/diagnostics/struct_field_initializer_types
DIAGNOSTIC_ASSIGNMENT_OWNERSHIP := $(STAGE2)/diagnostics/assignment_ownership
DIAGNOSTIC_NON_CALLABLE := $(STAGE2)/diagnostics/non_callable
DIAGNOSTIC_INDIRECT_ARGUMENT_TYPES := $(STAGE2)/diagnostics/indirect_argument_types
DIAGNOSTIC_LOCAL_ASSIGNMENT_TYPES := $(STAGE2)/diagnostics/local_assignment_types
DIAGNOSTIC_ARRAY_INDEX_TYPES := $(STAGE2)/diagnostics/array_index_types
DIAGNOSTIC_ARRAY_RANGE_BOUND_TYPES := $(STAGE2)/diagnostics/array_range_bound_types
DIAGNOSTIC_ARRAY_ALLOCATION_COUNT_TYPES := $(STAGE2)/diagnostics/array_allocation_count_types
DIAGNOSTIC_ARRAY_REPEAT_VALUE_TYPES := $(STAGE2)/diagnostics/array_repeat_value_types
DIAGNOSTIC_ARRAY_RESERVE_CAPACITY_TYPES := $(STAGE2)/diagnostics/array_reserve_capacity_types
DIAGNOSTIC_ARRAY_LIST_ELEMENT_TYPES := $(STAGE2)/diagnostics/array_list_element_types
DIAGNOSTIC_ARRAY_PUSH_VALUE_TYPES := $(STAGE2)/diagnostics/array_push_value_types
DIAGNOSTIC_ARRAY_MUTATION_OPERAND_TYPES := $(STAGE2)/diagnostics/array_mutation_operand_types
DIAGNOSTIC_ENUM_PAYLOAD_TYPES := $(STAGE2)/diagnostics/enum_payload_types
DIAGNOSTIC_REQUIRED_FIELDS := $(STAGE2)/diagnostics/required_fields
DIAGNOSTIC_MISSING_RETURN := $(STAGE2)/diagnostics/missing_return
DIAGNOSTIC_UNREACHABLE := $(STAGE2)/diagnostics/unreachable
DIAGNOSTIC_MATCH_FORMS := $(STAGE2)/diagnostics/match_forms
DIAGNOSTIC_MATCH_BINDERS := $(STAGE2)/diagnostics/match_binders
DIAGNOSTIC_NOMINAL_TYPES := $(STAGE2)/diagnostics/nominal_types
DIAGNOSTIC_NOMINAL_TYPE_FACTS := $(STAGE2)/diagnostics/nominal_type_facts
DIAGNOSTIC_RECURSIVE_LAYOUTS := $(STAGE2)/diagnostics/recursive_layouts
DIAGNOSTIC_ENUM_VARIANTS := $(STAGE2)/diagnostics/enum_variants
DIAGNOSTIC_ARRAY_INITIALIZER_COUNTS := $(STAGE2)/diagnostics/array_initializer_counts
DIAGNOSTIC_ENUM_PAYLOAD_ARITY := $(STAGE2)/diagnostics/enum_payload_arity
DIAGNOSTIC_DUPLICATE_ENUM_CASES := $(STAGE2)/diagnostics/duplicate_enum_cases
DIAGNOSTIC_MISSING_ENUM_CASES := $(STAGE2)/diagnostics/missing_enum_cases
DIAGNOSTIC_DUPLICATE_STRUCT_INITIALIZERS := $(STAGE2)/diagnostics/duplicate_struct_initializers
DIAGNOSTIC_OPERATOR_TYPES := $(STAGE2)/diagnostics/operator_types
DIAGNOSTIC_UNKNOWN_OPERATIONS := $(STAGE2)/diagnostics/unknown_operations
DIAGNOSTIC_RETURN_TYPES := $(STAGE2)/diagnostics/return_types
DIAGNOSTIC_CONVERSION_WARNINGS := $(STAGE2)/diagnostics/conversion_warnings
CLI_FIXTURES := tests/stage-2/cli
CLI_CASES := $(CLI_FIXTURES)/cases.tsv
CLI_PROGRAMS := $(addprefix $(STAGE2)/cli/,aliases boolean_word forms outcomes argv argv_errors host_entry jobs options options_errors)
SEED_CLI_ENTRY := $(STAGE1)/cli/host_entry
CONFIG_FIXTURES := tests/stage-2/config
CONFIG_COMMAND_SHARED_INPUTS := tests/support/driver/input.wove tests/support/driver/report.wove \
	tests/support/source_probe/arguments.wove
# Project JSON and error fixtures are loaded through argv by the host checks.
CONFIG_RUNTIME_INPUTS := $(addprefix $(CONFIG_FIXTURES)/,check.py cases.tsv empty.jsonc examples.jsonc trailing-comment.jsonc sizing.jsonc empty-profiles.jsonc errors)
CONFIG_FIXTURE_INPUTS := $(CONFIG_FIXTURES)/. \
	$(filter-out $(CONFIG_RUNTIME_INPUTS) $(CONFIG_FIXTURES)/errors/%,$(shell find $(CONFIG_FIXTURES) -name __pycache__ -prune -o -print | LC_ALL=C sort | sed 's/ /\\ /g')) \
	$(CONFIG_COMMAND_SHARED_INPUTS)
CONFIG_PROGRAM := $(STAGE2)/config/project
COMMAND_FIXTURES := $(CLI_FIXTURES)/command
COMMAND_RUNTIME_INPUTS := $(addprefix $(COMMAND_FIXTURES)/,cases.tsv check.py profiles.jsonc cflags.jsonc invalid.jsonc)
COMMAND_FIXTURE_INPUTS := $(COMMAND_FIXTURES)/. \
	$(filter-out $(COMMAND_RUNTIME_INPUTS),$(shell find $(COMMAND_FIXTURES) -name __pycache__ -prune -o -print | LC_ALL=C sort | sed 's/ /\\ /g')) \
	$(CONFIG_COMMAND_SHARED_INPUTS)
COMMAND_PROGRAM := $(STAGE2)/cli/command
NATIVE_CLI_FIXTURES := $(CLI_FIXTURES)/native
# General CLI units share one helper; command/native groups and seed-only inputs are separate.
CLI_UNIT_RUNTIME_INPUTS := $(addprefix $(CLI_FIXTURES)/,cases.tsv seed-cases.tsv host_entry_bad.wove command.wove)
CLI_UNIT_SHARED_INPUTS := $(CLI_FIXTURES)/fixture_data.wove
CLI_UNIT_INPUTS := $(CLI_FIXTURES)/. \
	$(filter-out $(CLI_UNIT_RUNTIME_INPUTS),$(shell find $(CLI_FIXTURES) -path $(NATIVE_CLI_FIXTURES) -prune -o -path $(COMMAND_FIXTURES) -prune -o -name __pycache__ -prune -o -print | LC_ALL=C sort | sed 's/ /\\ /g')) \
	$(CLI_UNIT_SHARED_INPUTS)
NATIVE_HEADER_CASES := $(NATIVE_CLI_FIXTURES)/headers/targets.tsv
NATIVE_HEADER_GROUPS := $(shell awk '$$2 == "ir" || $$2 == "run" { print $$1 }' "$(NATIVE_HEADER_CASES)")
NATIVE_HEADER_IR_GROUPS := $(shell awk '$$2 == "ir" { print $$1 }' "$(NATIVE_HEADER_CASES)")
NATIVE_HEADER_SHARDS ?= 0 1 2 3
# Keep context identity independent of the selected CI work inventory.
NATIVE_HEADER_SHARD_COUNT := 4
NATIVE_HEADER_TESTS := $(addprefix test-native-,$(NATIVE_HEADER_GROUPS))
NATIVE_HEADER_TARGETS := $(foreach group,$(NATIVE_HEADER_GROUPS),$(addprefix test-native-header/$(group)/,$(NATIVE_HEADER_SHARDS)))
NATIVE_HEADER_EXTRA_nl_types := test-native-catalog
NATIVE_HEADER_EXTRA_utime := test-native-utime-oracle
NATIVE_HEADER_EXTRA_regex := test-native-regex-startend-oracle
NATIVE_HEADER_EXTRA_spawn := test-native-spawn-deployment
NATIVE_HEADER_EXTRA_stdlib := test-native-stdlib-termination
NATIVE_HEADER_EXTRA_dlfcn := test-native-loader-paths
NATIVE_HEADER_AUX_TARGETS := test-stage-2-header-shards $(foreach group,$(NATIVE_HEADER_GROUPS),$(NATIVE_HEADER_EXTRA_$(group)))
NATIVE_HEADER_WORK := $(NATIVE_HEADER_TARGETS) $(NATIVE_HEADER_AUX_TARGETS)
NATIVE_HEADER_PARTITION ?=
NATIVE_HEADER_PARTITIONS ?= 4
# Validate only when the CI recipe is reached, including through another goal.
NATIVE_HEADER_CI_TARGETS = $(or $(shell $(PYTHON) "$(NATIVE_CLI_FIXTURES)/headers/partitions.py" \
	"$(NATIVE_HEADER_PARTITION)" "$(NATIVE_HEADER_PARTITIONS)" $(NATIVE_HEADER_WORK)),\
	$(error Invalid or empty native header CI partition))
WORKER_FIXTURES := $(NATIVE_CLI_FIXTURES)/workers
WORKER_RUNTIME := $(STAGE2)/workers/runtime.o
WORKER_PROBE := $(STAGE2)/workers/failure
WORKER_QUEUE_PROBE := $(STAGE2)/workers/queue-failure
WORKER_POOL_PROBE := $(STAGE2)/workers/pool
WORKER_UNSUPPORTED_PROBE := $(STAGE2)/workers/unsupported
BYTE_SNAPSHOT_FIXTURES := $(NATIVE_CLI_FIXTURES)/byte-snapshot
SNAPSHOT_PROBE_RUNTIME := $(STAGE2)/snapshot/runtime.o
SNAPSHOT_PROBE_SUPPORT := tests/support/snapshot
BYTE_SNAPSHOT_PROBE := $(STAGE2)/byte-snapshot/failure
PACKED_SNAPSHOT_FIXTURES := $(NATIVE_CLI_FIXTURES)/packed-snapshot
PACKED_SNAPSHOT_PROBE := $(STAGE2)/packed-snapshot/failure
PROCESS_FIXTURES := tests/stage-2/process
OBJECT_JOB_FIXTURES := tests/stage-2/cli/native/object_jobs
STAGED_BUILD_FIXTURES := $(NATIVE_CLI_FIXTURES)/staged_build
PREPARED_ENTRY_FIXTURES := $(NATIVE_CLI_FIXTURES)/prepared-entry
PROCESS_CASES := $(PROCESS_FIXTURES)/cases.tsv
PROCESS_DESCRIPTOR_CASES := $(PROCESS_FIXTURES)/descriptors.tsv
PROCESS_INHERITANCE_CASES := $(PROCESS_FIXTURES)/inheritance.tsv
PROCESS_OUTCOME_CASES := $(PROCESS_FIXTURES)/outcomes.tsv
CLANG_FIXTURES := tests/stage-2/clang
CLANG_TEMPLATE := runtime/templates/clang/probe_header.tmpl.h
AST_LIVE := $(STAGE2)/ast/live
ARRAY_SYNTAX_HEADS := $(STAGE2)/source/array-heads
ARRAY_SYNTAX_KEYWORDS := $(STAGE2)/source/array-keywords
AST_FIXTURES := tests/support/ast
AST_PROBE := $(STAGE2)/ast/probe
SCALAR_KIND_CHECK := $(STAGE2)/clang/scalars
# Keep the Clang executable group's imported support, embedded JSON and fixture membership local.
CLANG_UNIT_PROGRAMS := $(AST_PROBE) $(AST_LIVE) $(SCALAR_KIND_CHECK)
CLANG_UNIT_FIXTURES := $(AST_FIXTURES) tests/support/driver $(CLANG_FIXTURES)
CLANG_UNIT_INPUTS := $(addsuffix /.,$(CLANG_UNIT_FIXTURES)) $(shell find $(CLANG_UNIT_FIXTURES) -name __pycache__ -prune -o -print | LC_ALL=C sort | sed 's/ /\\ /g')
BORROWED_TYPE_CHECK := $(STAGE2)/source/c_borrowed
DESCRIPTOR_PROVENANCE_CHECK := $(STAGE2)/scalar/descriptor
DESCRIPTOR_FORMAL_CHECK := $(STAGE2)/scalar/descriptor_formals
NUMERIC_SITE_CHECK := $(STAGE2)/scalar/numeric_sites
DESCRIPTOR_UNIT_PROGRAMS := $(BORROWED_TYPE_CHECK) $(DESCRIPTOR_PROVENANCE_CHECK) $(DESCRIPTOR_FORMAL_CHECK) $(NUMERIC_SITE_CHECK)
DESCRIPTOR_UNIT_FIXTURES := tests/stage-2/source tests/stage-2/scalar
DESCRIPTOR_SHARED_INPUTS := tests/support/json/table.wove tests/stage-2/cli/native/borrowed-types/provider.wove
DESCRIPTOR_UNIT_INPUTS := $(addsuffix /.,$(DESCRIPTOR_UNIT_FIXTURES)) $(shell find $(DESCRIPTOR_UNIT_FIXTURES) -name __pycache__ -prune -o -print | LC_ALL=C sort | sed 's/ /\\ /g') $(DESCRIPTOR_SHARED_INPUTS)
SOURCE_SCAN := $(STAGE2)/source_scan
CHARACTER_PROGRAM := $(STAGE2)/text/character
CHARACTER_FIXTURES := tests/stage-2/text
CHARACTER_INPUTS := $(CHARACTER_FIXTURES)/. \
	$(filter-out $(CHARACTER_FIXTURES)/byte_equality.wove,$(shell find $(CHARACTER_FIXTURES) -name __pycache__ -prune -o -print | LC_ALL=C sort | sed 's/ /\\ /g'))
SOURCE_PROBE_ROOT := tests/support/source_probe/main.wove
# Compile the probe helpers without coupling the executable to its host transport/consumer files.
SOURCE_PROBE_FIXTURES := tests/support/source_probe
SOURCE_PROBE_DRIVER_INPUTS := $(addprefix $(SOURCE_PROBE_FIXTURES)/,expectations.py observe.wove transport.jsonc)
SOURCE_PROBE_SHARED_INPUTS := tests/support/driver/input.wove tests/stage-2/replay/literal_array.wove tests/stage-2/binding_blocks.wove
SOURCE_PROBE_INPUTS := $(SOURCE_PROBE_FIXTURES)/. \
	$(filter-out $(SOURCE_PROBE_DRIVER_INPUTS),$(shell find $(SOURCE_PROBE_FIXTURES) -name __pycache__ -prune -o -print | LC_ALL=C sort | sed 's/ /\\ /g')) \
	$(SOURCE_PROBE_SHARED_INPUTS)
NAMING_FACTS := $(STAGE2)/emit/name-facts
SEED_SOURCE_ABI := $(STAGE1)/source-abi
SEED_SOURCE_ABI_ROOT := tests/stage-2/source_scan.wove
SEED_SOURCE_ABI_EMITTER := tests/stage-2/emit_source_probe.py
AGGREGATION_CHECK := $(STAGE2)/emit/aggregation/plan
FIELD_FRONTIER_EMBED := tests/stage-2/cli/native/dependent-generic-fields/frontier-input.wove
TYPE_RECEIVER_SUPPORT := tests/stage-2/constructors/structure.wove tests/stage-2/shared_prefix/structure.wove
FIELD_FRONTIER_FIXTURES := tests/stage-2/generics
FIELD_FRONTIER_INPUTS := $(FIELD_FRONTIER_FIXTURES)/. $(shell find $(FIELD_FRONTIER_FIXTURES) -name __pycache__ -prune -o -print | LC_ALL=C sort | sed 's/ /\\ /g') $(FIELD_FRONTIER_EMBED)
TYPE_RECEIVER_FIXTURES := tests/stage-2/type_receivers
TYPE_RECEIVER_INPUTS := $(TYPE_RECEIVER_FIXTURES)/. $(shell find $(TYPE_RECEIVER_FIXTURES) -name __pycache__ -prune -o -print | LC_ALL=C sort | sed 's/ /\\ /g') $(TYPE_RECEIVER_SUPPORT)
RETURN_PROVENANCE_FIXTURES := tests/stage-2/provenance_sets
RETURN_PROVENANCE_INPUTS := $(RETURN_PROVENANCE_FIXTURES)/. $(shell find $(RETURN_PROVENANCE_FIXTURES) -name __pycache__ -prune -o -print | LC_ALL=C sort | sed 's/ /\\ /g')
AGGREGATION_FIXTURES := tests/stage-2/emit/aggregation
AGGREGATION_INPUTS := $(AGGREGATION_FIXTURES)/. $(shell find $(AGGREGATION_FIXTURES) -name __pycache__ -prune -o -print | LC_ALL=C sort | sed 's/ /\\ /g')
# Compile native-include parity from its fixture tree and embedded graph sources.
NATIVE_INCLUDE_FIXTURES := tests/stage-2/native_header_includes
NATIVE_INCLUDE_ROOT := $(NATIVE_INCLUDE_FIXTURES)/parity.wove
NATIVE_INCLUDE_SHARED_INPUTS := tests/stage-2/cli/native/native-includes/main.wove \
	tests/stage-2/cli/native/native-includes/provider.wove
NATIVE_INCLUDE_INPUTS := $(NATIVE_INCLUDE_FIXTURES)/. $(shell find $(NATIVE_INCLUDE_FIXTURES) -name __pycache__ -prune -o -print | LC_ALL=C sort | sed 's/ /\\ /g') $(NATIVE_INCLUDE_SHARED_INPUTS)
UNIT_PROGRAMS := $(AGGREGATION_CHECK) $(HASHING_PROGRAMS) $(CHARACTER_PROGRAM) $(JSON_PROGRAMS) $(BYTE_SPAN_PROGRAMS) $(C_EXT_VOCABULARY_PROGRAM) $(CLI_PROGRAMS) $(DIAGNOSTIC_PROGRAM) $(DIAGNOSTIC_ARGV_OPTIONS) $(DIAGNOSTIC_ARGV_READER) $(DIAGNOSTIC_ARGV_PROFILES) $(DIAGNOSTIC_PACKET) $(DIAGNOSTIC_REFERENCE) $(DIAGNOSTIC_CALL_REFERENCE) $(DIAGNOSTIC_ARGUMENT_TYPES) $(DIAGNOSTIC_LEXICAL) $(DIAGNOSTIC_INTEGERS) $(DIAGNOSTIC_BUILTIN_NAMES) $(DIAGNOSTIC_DECLARATIONS) $(DIAGNOSTIC_RETURNS) $(DIAGNOSTIC_INITIALIZER_VALUES) $(DIAGNOSTIC_FIELD_REFERENCE) $(DIAGNOSTIC_INDIRECT_ARITY) $(DIAGNOSTIC_GENERIC_ARITY) $(DIAGNOSTIC_GENERIC_TYPE_ARGUMENTS) $(DIAGNOSTIC_GENERIC_CONSTANT_ARGUMENTS) $(DIAGNOSTIC_RETURN_TYPES) $(DIAGNOSTIC_OPERATOR_TYPES) $(DIAGNOSTIC_UNKNOWN_OPERATIONS) $(DIAGNOSTIC_ARRAY_INDEX_TYPES) $(DIAGNOSTIC_ARRAY_STORE_TYPES) $(DIAGNOSTIC_STRUCT_FIELD_STORE_TYPES) $(DIAGNOSTIC_CONTROL_CONDITION_TYPES) $(DIAGNOSTIC_CONTROL_RANGE_BOUND_TYPES) $(DIAGNOSTIC_CONTROL_RANGE_TYPES) $(DIAGNOSTIC_FUNCTION_SECTIONS) $(DIAGNOSTIC_FUNCTION_SECTION_READER) $(DIAGNOSTIC_CONFIG_READER) $(DIAGNOSTIC_CONFIGURATION) $(DIAGNOSTIC_CONFIG_SYNTAX) $(DIAGNOSTIC_STRUCT_FIELD_INITIALIZER_TYPES) $(DIAGNOSTIC_ASSIGNMENT_OWNERSHIP) $(DIAGNOSTIC_LOCAL_ASSIGNMENT_TYPES) $(DIAGNOSTIC_INDIRECT_ARGUMENT_TYPES) $(DIAGNOSTIC_CONVERSION_WARNINGS) $(DIAGNOSTIC_NON_CALLABLE) $(SCALAR_KIND_CHECK) $(BORROWED_TYPE_CHECK) $(DESCRIPTOR_PROVENANCE_CHECK) $(DESCRIPTOR_FORMAL_CHECK) $(NUMERIC_SITE_CHECK) $(DIAGNOSTIC_FUNCTION_REFERENCE) $(DIAGNOSTIC_ASSIGNMENT_TARGET) $(DIAGNOSTIC_ARRAY_RANGE_BOUND_TYPES) $(DIAGNOSTIC_ARRAY_ALLOCATION_COUNT_TYPES) $(DIAGNOSTIC_ARRAY_REPEAT_VALUE_TYPES) $(DIAGNOSTIC_ARRAY_LIST_ELEMENT_TYPES) $(DIAGNOSTIC_ARRAY_PUSH_VALUE_TYPES) $(DIAGNOSTIC_ARRAY_RESERVE_CAPACITY_TYPES) $(DIAGNOSTIC_ARRAY_MUTATION_OPERAND_TYPES) $(DIAGNOSTIC_ENUM_PAYLOAD_TYPES) $(DIAGNOSTIC_ENUM_PAYLOAD_ARITY) $(DIAGNOSTIC_ARRAY_INITIALIZER_COUNTS) $(DIAGNOSTIC_REQUIRED_FIELDS) $(DIAGNOSTIC_RECURSIVE_LAYOUTS) $(DIAGNOSTIC_MATCH_FORMS) $(DIAGNOSTIC_MATCH_BINDERS) $(DIAGNOSTIC_ENUM_VARIANTS) $(DIAGNOSTIC_NOMINAL_TYPE_FACTS) $(DIAGNOSTIC_NOMINAL_TYPES) $(DIAGNOSTIC_DUPLICATE_ENUM_CASES) $(DIAGNOSTIC_MISSING_ENUM_CASES) $(DIAGNOSTIC_DUPLICATE_STRUCT_INITIALIZERS) $(DIAGNOSTIC_CAPTURED_FACTS) $(DIAGNOSTIC_OPERATION_SIGNATURES) $(DIAGNOSTIC_MISSING_RETURN) $(DIAGNOSTIC_UNREACHABLE)
# These existing native catalogs publish their loaded input closure through the public compiler.
NATIVE_DEPENDENCY_PROGRAMS := $(sort $(UNIT_PROGRAMS) $(CLANG_UNIT_PROGRAMS) $(SOURCE_SCAN))
DIAGNOSTIC_PROGRAMS := $(filter $(STAGE2)/diagnostics/%,$(UNIT_PROGRAMS))
SEED_TARGET := stage-1/target.py
SEED := stage-1/wovec.py stage-1/boolean_aliases.py stage-1/syntax.py stage-1/compiler.py stage-1/payload_enums.py stage-1/tag_enums.py stage-1/bridge_types.py stage-1/environment.py stage-1/inputs.py stage-1/make_deps.py $(SEED_TARGET)
# Quote the seed executable and its separate native argument list for the shell.
shell_quote = '$(subst ','"'"',$(1))'
SEED_FRONTEND = WOVE_SEED_CLANG=$(call shell_quote,$(CLANG)) WOVE_SEED_CFLAGS=$(call shell_quote,$(CFLAGS))
SEED_COMPILER = $(SEED_FRONTEND) $(PYTHON) stage-1/wovec.py
SEED_EMIT := stage-1/emit.py
SEED_EMIT_SOURCES := $(SEED_EMIT) stage-1/boolean_aliases.py stage-1/inputs.py stage-1/syntax.py stage-1/make_deps.py stage-1/environment.py
NATIVE_FIXTURE_TOOLS := $(SOURCE_SCAN) $(SEED_EMIT_SOURCES)
EMIT_NATIVE_FIXTURE = $(PYTHON) "$(SEED_EMIT)" "$(SOURCE_SCAN)"
RUNTIME := runtime/wove_runtime.c
RUNTIME_HEADER := runtime/wove_runtime.h
OWNERSHIP_TESTS := tests/stage-1
OWNERSHIP_CASES := $(OWNERSHIP_TESTS)/cases.tsv

# Build native programs for executable cases. The runner handles compile-only rejections.
TEST_PROGRAMS := $(shell awk '$$1 ~ /^(run|run-argv|tracked|bounds-trap|conversion-trap|range-trap|range-span-trap|shift-trap|shift-span-trap|division-trap|division-span-trap|arithmetic-trap|byte-width-trap|truncate-span-trap|nonnull-byte-span-trap|optional-span-trap)$$/ { \
	name = $$2; sub(/\.wove$$/, "", name); print name; \
	if ($$1 == "tracked") print name ".tracked" \
	}' "$(OWNERSHIP_CASES)")

STAGE1_FIXTURE_C := $(addprefix $(STAGE1)/,$(addsuffix .c,$(sort $(filter-out %.tracked,$(TEST_PROGRAMS)))))
STAGE1_FIXTURE_OBJECTS := $(STAGE1_FIXTURE_C:.c=.fixture.o) $(STAGE1_FIXTURE_C:.c=.tracked.o)
SEED_GRAPH_C := $(SEED_SOURCE_ABI).c $(STAGE1_FIXTURE_C) $(SEED_BLAKE2B_PROBE).c $(SEED_CLI_ENTRY).c

# Add a "# suite: <group>" comment to schedule a TSV fixture in one of these groups.
# Read the comments only for goals that schedule graph or native manifests.
ifneq ($(filter test test-stage-2 test-stage-2-language test-stage-2-interop \
	test-stage-2-interop-headers test-stage-2-interop-native test-stage-2-native \
	test-stage-2-native-cli test-stage-2-native-interop test-graph/% test-native/%,$(MAKECMDGOALS)),)
SUITE_TAG := \# suite:
SUITE_CASES := $(sort $(shell find tests/stage-2 -type f -name '*.tsv' \
	-exec awk 'index($$0, "$(SUITE_TAG) ") == 1 { print $$3 ":" FILENAME }' {} +))
endif

# Map each marked manifest to its existing public target within the fixture tree.
suite_targets = $(patsubst $(1):$(2)/%,$(3)/%,$(filter $(1):$(2)/%,$(SUITE_CASES)))
GRAPH_LANGUAGE_TESTS := $(call suite_targets,graph-language,tests/stage-2,test-graph)
GRAPH_INTEROP_TESTS := $(call suite_targets,graph-interop,tests/stage-2,test-graph)
GRAPH_TRACKED_TESTS := $(call suite_targets,graph-tracked,tests/stage-2,test-graph)
GRAPH_TESTS := $(GRAPH_LANGUAGE_TESTS) $(GRAPH_INTEROP_TESTS) $(GRAPH_TRACKED_TESTS)
NATIVE_CLI_TESTS := $(call suite_targets,native-cli,$(NATIVE_CLI_FIXTURES),test-native)
NATIVE_INTEROP_TESTS := $(call suite_targets,native-interop,$(NATIVE_CLI_FIXTURES),test-native)
# Keep the non-header native checks shared by the focused CI and complete local targets.
# Keep numeric work independent while sharing the ordinary native test environment.
NATIVE_NUMERIC_TESTS := test-native-numeric-sites test-native-half test-native-quad \
	test-native-int128 test-native-int256
NATIVE_INTEROP_CHECKS := $(NATIVE_INTEROP_TESTS) test-native-numeric test-native-library \
	test-native-c-ext-library \
	test-native-emission test-native-macro-modes test-native-fcntl-optional test-native-limits test-stage-2-borrowed \
	test-native-optional-array-fields-ledgers test-native-record-options-ledgers test-native-optional-storage-ledgers test-native-array-syntax-ledgers \
	test-native-enum-array-payloads-ledgers \
	test-native-enum-fixed-ledgers test-native-shared-index-ledgers test-native-indexed-field-ledgers test-native-record-push-ledgers \
	test-native-byte-parameter-ledgers test-native-named-record-ledgers test-native-aggregate-provenance-ledgers test-native-owned-field-store-contracts

.PHONY: all clean stage-1 stage-2 self-host test test-stage-2 test-stage-2-json test-stage-2-cli test-stage-2-config test-stage-2-clang test-stage-2-diagnostics
.PHONY: test-stage-2-hashing test-stage-2-blake2b test-stage-2-native test-stage-2-f80 test-stage-2-workers test-stage-2-process test-stage-2-version force-build-info
.PHONY: test-stage-2-inventory vscode test-stage-1 test-stage-2-source test-stage-2-language test-stage-2-utilities
.PHONY: test-stage-2-interop test-stage-2-runtime test-stage-2-self-host test-stage-2-array-copy
.PHONY: test-stage-2-interop-headers test-stage-2-interop-headers-ci test-stage-2-interop-native
.PHONY: test-stage-2-c-ext-vocabulary
.PHONY: test-stage-2-native-cli test-stage-2-native-interop test-stage-2-self-host-incremental $(GRAPH_TESTS)
.DELETE_ON_ERROR:
# Retain generated intermediates without marking compiler inputs or executables intermediate.
.SECONDARY: $(SEED_GRAPH_C) $(STAGE1_FIXTURE_OBJECTS)

all: $(FINAL_COMPILER)

# Follow the superproject pin on first checkout and after a revision change.
.PHONY: submodule
submodule:
	@if test -e .git; then git submodule update --init --checkout -- vendor/wove-lib; fi

# Share preparation across parallel builds without forcing a compiler rebuild.
$(LIB_COMPILER_INPUTS) $(LIB_SHA_INPUTS): | submodule
	@test -f "$@" || { echo "Missing library input $@" >&2; exit 1; }

# Remove the selected build tree, including retained C and compiler caches.
clean: export WOVE_CLEAN_BUILD_DIR = $(BUILD_DIR)
clean:
	@$(PYTHON) tools/clean-build.py

# Package the editor extension without building the compiler.
vscode: test-vscode $(VSCODE_PACKAGE)

# Exercise real TextMate token scopes before packaging the extension.
.PHONY: test-vscode
test-vscode: $(VSCODE_TEST_DEPS)
	NODE_PATH="$(abspath $(VSCODE_TEST_DIRECTORY)/node_modules)" $(NODE) "$(VSCODE_EXTENSION)/test/tokenization.cjs"

# Keep pinned test-only tokenizer dependencies in the selected build tree.
$(VSCODE_TEST_DEPS): $(VSCODE_EXTENSION)/package.json $(VSCODE_EXTENSION)/package-lock.json
	mkdir -p "$(VSCODE_TEST_DIRECTORY)"
	cp $^ "$(VSCODE_TEST_DIRECTORY)/"
	$(NPM) ci --prefix "$(VSCODE_TEST_DIRECTORY)" --cache "$(abspath $(BUILD_DIR)/editors/npm-cache)" --ignore-scripts --include=dev --no-audit --no-fund

# Stage only the extension files and both license texts for the packager.
$(VSCODE_PACKAGE): $(VSCODE_SOURCES) $(VSCODE_GRAMMAR) $(VSCODE_GRAMMAR).license $(VSCODE_LICENSES)
	mkdir -p "$(@D)"
	set -eu; \
	package_dir=$$(mktemp -d "$(@D)/package.XXXXXX"); \
	trap 'rm -rf "$$package_dir"' EXIT; \
	mkdir "$$package_dir/syntaxes"; \
	cp $(VSCODE_SOURCES) $(VSCODE_LICENSES) "$$package_dir/"; \
	cp "$(VSCODE_GRAMMAR)" "$(VSCODE_GRAMMAR).license" "$$package_dir/syntaxes/"; \
	(cd "$$package_dir" && $(VSCE) package --no-dependencies --out wove-language.vsix); \
	mv "$$package_dir/wove-language.vsix" "$@"

stage-1: $(BOOTSTRAP_COMPILER)

stage-2: $(NATIVE_COMPILER)

# Compare generated C, headers and manifests, validate objects, and exercise the final executable.
self-host: $(FINAL_COMPILER)
	"$(FINAL_COMPILER)" build --release "$(COMPILER_ROOT)" -o "$(SELF_HOST_VERIFIED)"
	$(PYTHON) tests/support/native/compare.py "$(BUILD_DIR)/.wovec-cache/release/wovec/bin/modules/modules.json" "$(STAGE2)/.wovec-cache/release/wovec-self-hosted/bin/modules/modules.json"
	"$(FINAL_COMPILER)" build "$(NATIVE_CLI_FIXTURES)/input.wove" -o "$(SELF_HOST_SMOKE)"
	@status=0; "$(SELF_HOST_SMOKE)" || status=$$?; test "$$status" -eq 42
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) "$(SELF_HOST_FIXTURES)/check_only.py" "$(FINAL_COMPILER)" "$(BUILD_VERSION)" $(LIB_COMPILER_INPUTS)

# Keep the complete local suite and expose independent groups for CI.
test: test-stage-1 test-stage-2
test-stage-2: $(TEST_COMPILER) test-stage-2-language test-stage-2-utilities test-stage-2-native-cli \
	test-stage-2-interop test-stage-2-runtime test-stage-2-version
test-stage-2-language: test-stage-2-source test-stage-2-c-ext-vocabulary test-graph-consumer-control $(GRAPH_LANGUAGE_TESTS) $(GRAPH_TRACKED_TESTS)
UTILITY_WORK += test-stage-2-sha
UTILITY_WORK += test-inspect-expressions test-inspect-context test-inspect-modules test-inspect-fields test-inspect-native-retry test-inspect-plan test-inspect-bindings test-native-scalar-observation test-native-owned-u32 test-native-owned-bool test-native-record-field-move test-native-inspect test-stage-2-hashing test-stage-2-json test-stage-2-cli test-stage-2-config \
	test-stage-2-diagnostics test-stage-2-blake2b test-stage-2-byte-spans
test-stage-2-interop: test-stage-2-interop-headers test-stage-2-interop-native
test-stage-2-interop-headers: $(NATIVE_HEADER_WORK)
# Recursive Make inherits the four-worker jobserver and propagates any selected failure.
test-stage-2-interop-headers-ci:
	+$(MAKE) $(NATIVE_HEADER_CI_TARGETS)
# Offer the independent numeric work before the remaining native inventory.
NATIVE_INTEROP_WORK += test-native-numeric $(GRAPH_INTEROP_TESTS) \
	$(filter-out test-native-numeric,$(NATIVE_INTEROP_CHECKS)) test-stage-2-clang test-stage-2-f80
NATIVE_INTEROP_WORK += test-native-byte-snapshot-failures test-native-packed-snapshot-failures test-native-generic-integer-facts

# Exercise native-only prerequisites with both project and bundled provenance through the same graph resolver.
.PHONY: test-native-header-includes
NATIVE_INTEROP_WORK += test-native-header-includes
test-native-header-includes: $(STAGE2)/source/native-includes
	"$<"

$(STAGE2)/source/native-includes: $(NATIVE_INCLUDE_ROOT) $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) $(NATIVE_INCLUDE_INPUTS) Makefile
	$(call build_unit_program)

# Check nominal native generic reuse and collision handling through checked Wove facts.
.PHONY: test-native-generic-integer-facts
test-native-generic-integer-facts: $(TEST_COMPILER) $(STAGE2)/generics/native-keys
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/generic-native-integers/facts.jsonc" --value keys "$(abspath $(STAGE2)/generics/native-keys)"

# Compile the checked-key fixture with the final compiler and strict native sanitizer checks.
$(STAGE2)/generics/native-keys: tests/stage-2/generics/native_keys.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Check native owner nominal keys, graph renumbering and exact collision rejection through checked Wove facts.
.PHONY: test-native-generic-owner-facts
NATIVE_INTEROP_WORK += test-native-generic-owner-facts
test-native-generic-owner-facts: $(TEST_COMPILER) $(STAGE2)/generics/owner-keys
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/generic-native-owners/facts.jsonc" --value keys "$(abspath $(STAGE2)/generics/owner-keys)"

# Build the native owner key control with the final compiler and strict sanitizer checks.
$(STAGE2)/generics/owner-keys: tests/stage-2/generics/owner_keys.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Compare shared four-word constant operations with the existing native 128-bit operators.
.PHONY: test-stage-2-constant-arithmetic
UTILITY_WORK += test-stage-2-constant-arithmetic
test-stage-2-constant-arithmetic: $(STAGE2)/constant-arithmetic/native
	@status=0; "$(STAGE2)/constant-arithmetic/native" || status=$$?; test "$$status" -eq 42

# Build the allocation-free arithmetic unit through the final public compiler and strict sanitizer flags.
$(STAGE2)/constant-arithmetic/native: tests/stage-2/constant_arithmetic/native.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Check exact callable keys after changing their storage and generic admission boundary.
.PHONY: test-stage-2-callable-storage-keys
UTILITY_WORK += test-stage-2-callable-storage-keys
test-stage-2-callable-storage-keys: $(STAGE2)/generics/callable-keys $(STAGE2)/generics/callable-capacity
	@status=0; "$(STAGE2)/generics/callable-keys" "$(NATIVE_CLI_FIXTURES)/callable-storage/generic.wove" || status=$$?; test "$$status" -eq 42
	@status=0; "$(STAGE2)/generics/callable-capacity" || status=$$?; test "$$status" -eq 42

# Exercise bounded registration failures through the actual ordinary scanner.
$(STAGE2)/generics/callable-capacity: tests/stage-2/generics/callable_capacity.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Close provenance classifications against raw and unrelated internal domains.
.PHONY: test-native-provenance-kind-types
test-stage-2-provenance-sets: test-native-provenance-kind-types
test-native-provenance-kind-types: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(TEST_COMPILER)" "tests/stage-2/provenance_sets/inline_refusals/cases.jsonc" --value source_root "$(CURDIR)"

# Shared semantic case assertions are part of each importing provenance root.
$(STAGE2)/provenance/values $(STAGE2)/provenance/capture $(STAGE2)/provenance/record \
$(STAGE2)/provenance/inline $(STAGE2)/provenance/complete $(STAGE2)/provenance/walk \
$(STAGE2)/provenance/leaf $(STAGE2)/provenance/partial-record $(STAGE2)/provenance/backing: tests/stage-2/provenance_sets/component_cases.wove

# Check exact immutable provenance unions, unknown facts, hash collisions, and finite convergence.
.PHONY: test-stage-2-provenance-sets
test-stage-2-language: test-stage-2-provenance-sets
test-stage-2-provenance-sets: $(STAGE2)/provenance/sets $(STAGE2)/provenance/values \
	$(STAGE2)/provenance/flow $(STAGE2)/provenance/scope $(STAGE2)/provenance/capture $(STAGE2)/provenance/backing \
	$(STAGE2)/provenance/loans $(STAGE2)/provenance/context $(STAGE2)/provenance/evaluation \
	$(STAGE2)/provenance/leaf $(STAGE2)/provenance/record $(STAGE2)/provenance/inline $(STAGE2)/provenance/array $(STAGE2)/provenance/order \
	$(STAGE2)/provenance/complete $(STAGE2)/provenance/walk $(STAGE2)/provenance/lifetime \
	$(STAGE2)/provenance/effects $(STAGE2)/provenance/blocks $(STAGE2)/provenance/reference $(STAGE2)/provenance/grants $(STAGE2)/provenance/reference-scope
	@status=0; "$(STAGE2)/provenance/sets" || status=$$?; test "$$status" -eq 42
	@status=0; "$(STAGE2)/provenance/values" || status=$$?; test "$$status" -eq 42
	@status=0; "$(STAGE2)/provenance/flow" || status=$$?; test "$$status" -eq 42
	@status=0; "$(STAGE2)/provenance/scope" || status=$$?; test "$$status" -eq 42
	@status=0; "$(STAGE2)/provenance/capture" || status=$$?; test "$$status" -eq 42
	@status=0; "$(STAGE2)/provenance/backing" || status=$$?; test "$$status" -eq 42
	@status=0; "$(STAGE2)/provenance/loans" || status=$$?; test "$$status" -eq 42
	@status=0; "$(STAGE2)/provenance/context" || status=$$?; test "$$status" -eq 42
	@status=0; "$(STAGE2)/provenance/evaluation" || status=$$?; test "$$status" -eq 42
	@status=0; "$(STAGE2)/provenance/leaf" || status=$$?; test "$$status" -eq 42
	@status=0; "$(STAGE2)/provenance/record" || status=$$?; test "$$status" -eq 42
	@status=0; "$(STAGE2)/provenance/inline" || status=$$?; test "$$status" -eq 42
	@status=0; "$(STAGE2)/provenance/array" || status=$$?; test "$$status" -eq 42
	@status=0; "$(STAGE2)/provenance/order" || status=$$?; test "$$status" -eq 42
	@status=0; "$(STAGE2)/provenance/complete" || status=$$?; test "$$status" -eq 42
	@status=0; "$(STAGE2)/provenance/walk" || status=$$?; test "$$status" -eq 42
	@status=0; "$(STAGE2)/provenance/lifetime" || status=$$?; test "$$status" -eq 42
	@status=0; "$(STAGE2)/provenance/effects" || status=$$?; test "$$status" -eq 42
	@status=0; "$(STAGE2)/provenance/blocks" || status=$$?; test "$$status" -eq 42
	@status=0; "$(STAGE2)/provenance/reference" || status=$$?; test "$$status" -eq 42
	@status=0; "$(STAGE2)/provenance/grants" || status=$$?; test "$$status" -eq 42
	@status=0; "$(STAGE2)/provenance/reference-scope" || status=$$?; test "$$status" -eq 42

# Preserve one exclusive obligation through transfer, suspension, scope ownership and finite branch flow.
$(STAGE2)/provenance/grants: tests/stage-2/provenance_sets/grants.wove tests/stage-2/provenance_sets/current_keeper.wove tests/stage-2/provenance_sets/native_cursor_results.wove tests/stage-2/provenance_sets/occurrences.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Failed incoming call products preserve prior exact lenders and publish no provisional target, result or association.
$(STAGE2)/provenance/reference-scope: tests/stage-2/consumed_holder_locals/atomic_scope.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Build the shared carrier primitive through the final public compiler with native sanitizer checks.
$(STAGE2)/provenance/sets: tests/stage-2/provenance_sets/main.wove stage-2/scalar/provenance/sets.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Check exact component extraction, immutable copies, distinct storage identities, and incomplete facts.
$(STAGE2)/provenance/values: tests/stage-2/provenance_sets/values.wove stage-2/scalar/provenance/values.wove stage-2/scalar/provenance/sets.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Keep branch maps, live heap captures, initialization summaries and lexical history independent.
$(STAGE2)/provenance/flow: tests/stage-2/provenance_sets/flow.wove stage-2/scalar/provenance/flow.wove stage-2/scalar/provenance/values.wove stage-2/scalar/provenance/sets.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Retire checked scope facts while preserving transitive heap captures and unknown live references.
$(STAGE2)/provenance/scope: tests/stage-2/provenance_sets/scope.wove stage-2/scalar/provenance/scope.wove stage-2/scalar/provenance/flow.wove stage-2/scalar/provenance/values.wove stage-2/scalar/provenance/sets.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Resolve current transitive heap captures without changing prior immutable snapshots or unrelated values.
$(STAGE2)/provenance/capture: tests/stage-2/provenance_sets/capture.wove stage-2/scalar/provenance/capture.wove stage-2/scalar/provenance/scope.wove stage-2/scalar/provenance/flow.wove stage-2/scalar/provenance/values.wove stage-2/scalar/provenance/sets.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Keep current result backing distinct from passive history through optional unwrap and another helper.
$(STAGE2)/provenance/backing: tests/stage-2/provenance_sets/backing.wove tests/stage-2/provenance_sets/enum_backing.wove tests/stage-2/provenance_sets/owned_results.wove tests/stage-2/provenance_sets/native_owners.wove tests/stage-2/provenance_sets/preparation.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Reuse authoritative binding/path overlap for stable captured loans and reject missing or inconsistent origins.
$(STAGE2)/provenance/loans: tests/stage-2/provenance_sets/loans.wove stage-2/scalar/provenance/loans.wove stage-2/scalar/provenance/values.wove stage-2/scalar/provenance/sets.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Reject raw bytes and unrelated enums at the nominal internal access APIs.
.PHONY: test-native-access-boundary-types
test-stage-2-provenance-sets: test-native-access-boundary-types
test-native-access-boundary-types: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(TEST_COMPILER)" "tests/stage-2/provenance_sets/boundaries/cases.jsonc" --value source_root "$(CURDIR)"

# Exercise captured histories and live heap updates through the existing authoritative loan-query entry point.
$(STAGE2)/provenance/context: tests/stage-2/provenance_sets/context.wove tests/stage-2/provenance_sets/boundaries.wove stage-2/scalar/provenance/context.wove stage-2/scalar/loans.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Keep evaluation snapshots fresh per replay and release nested consumer arguments independently of retained results.
$(STAGE2)/provenance/evaluation: tests/stage-2/provenance_sets/evaluation.wove stage-2/scalar/provenance/evaluation.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Read finalized scalar/view rows without re-planning syntax, fabricating unknown origins or copying exclusive capabilities.
$(STAGE2)/provenance/leaf: tests/stage-2/provenance_sets/leaf.wove stage-2/scalar/provenance/leaf.wove stage-2/scalar/provenance/types.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Preserve certified partial record domains without inventing fields, origins or whole-value completeness.
$(STAGE2)/provenance/partial-record: tests/stage-2/provenance_sets/partial_record.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Assemble checked nominal fields from current operand snapshots and reject incomplete receiver extraction.
$(STAGE2)/provenance/record: tests/stage-2/provenance_sets/record.wove stage-2/scalar/provenance/record.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Distinguish no inline elements from unknown and preserve weak summaries alongside live heap alternatives.
$(STAGE2)/provenance/inline: tests/stage-2/provenance_sets/inline.wove stage-2/scalar/provenance/values.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Read live heap and inline alternatives without laundering unknown, vacant or nominally mismatched elements.
$(STAGE2)/provenance/array: tests/stage-2/provenance_sets/array.wove stage-2/scalar/provenance/array.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Recognize linked subtree completion independently of normalized receiver byte spans.
$(STAGE2)/provenance/order: tests/stage-2/provenance_sets/order.wove stage-2/scalar/provenance/order.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Preserve checked fixed/record operand snapshots and live allocation identities at completion.
$(STAGE2)/provenance/complete: tests/stage-2/provenance_sets/complete.wove tests/stage-2/provenance_sets/enum_values.wove tests/stage-2/provenance_sets/owned_transfers.wove tests/stage-2/provenance_sets/optional_helpers.wove tests/stage-2/provenance_sets/exclusive_options.wove tests/stage-2/provenance_sets/mutable_scalar_addresses.wove tests/stage-2/provenance_sets/named_scalar_aliases.wove tests/stage-2/provenance_sets/owned_inputs.wove tests/stage-2/provenance_sets/native_scalar_formals.wove tests/stage-2/provenance_sets/native_record_formals.wove stage-2/scalar/provenance/complete.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Check actual ordered conflicts, nested consumer release, repeated scratch and disjoint expression branches.
$(STAGE2)/provenance/walk: tests/stage-2/provenance_sets/walk.wove tests/stage-2/provenance_sets/native_owner_walk.wove stage-2/scalar/provenance/walk.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Prove lexical backing containment and reverse cleanup order independently of source offsets.
$(STAGE2)/provenance/lifetime: tests/stage-2/provenance_sets/lifetime.wove stage-2/scalar/provenance/lifetime.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Freeze retired holders and prove current transitive heap destinations before committing stores.
$(STAGE2)/provenance/effects: tests/stage-2/provenance_sets/effects.wove stage-2/scalar/provenance/effects.wove stage-2/scalar/provenance/store.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Converge checked loops beyond two passes and preserve break, continue, range and match edges.
$(STAGE2)/provenance/blocks: tests/stage-2/provenance_sets/blocks.wove stage-2/scalar/provenance/blocks.wove stage-2/scalar/provenance/statement.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Preserve exact indexed reference payloads, receiver leases, nominal identity and occupied-state failures.
$(STAGE2)/provenance/reference: tests/stage-2/provenance_sets/reference.wove stage-2/scalar/provenance/reference.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Build the retained-signature fixture through the public compiler with native sanitizer checks.
$(STAGE2)/generics/callable-keys: tests/stage-2/generics/callable_keys.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Keep complete header cases, runtime outcomes and native macro queries identical across shards.
.PHONY: test-stage-2-header-shards
test-stage-2-header-shards: export WOVE_TEST_MAKE = $(MAKE)
test-stage-2-header-shards:
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/headers/check.py" "$(NATIVE_CLI_FIXTURES)"
	$(PYTHON) tests/support/check_partitions.py
test-stage-2-runtime: test-stage-2-foreign-units test-stage-2-array-copy test-stage-2-array-replace test-stage-2-process test-stage-2-workers test-stage-2-inventory test-stage-2-object-jobs test-stage-2-staged-build \
	test-stage-2-probe-attribution test-stage-2-owned-slot
test-stage-2-self-host: self-host test-stage-2-version

# Exercise real incremental builds in a disposable source archive.
test-stage-2-self-host-incremental: $(BUILD_VERSION) | submodule
	sh "$(SELF_HOST_FIXTURES)/check.sh" "$(MAKE)" "$(abspath $(BUILD_DIR))" "$(BUILD_VERSION)" "$(PYTHON)" $(LIB_COMPILER_INPUTS)

# Structural source kinds reject both numeric tags and unrelated lexical enum values.
.PHONY: test-native-source-node-kinds
test-stage-2-source: test-native-source-node-kinds
test-native-source-node-kinds: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(TEST_COMPILER)" "tests/stage-2/source_node_kind/cases.jsonc" --value source_root "$(CURDIR)"

# Preserve quoting in compiler settings until the runner splits them into arguments.
test-stage-2-source: export WOVE_TEST_CLANG = $(CLANG)
test-stage-2-source: export WOVE_TEST_CFLAGS = $(CFLAGS)
test-stage-2-source: export WOVE_TEST_RUNTIME = $(STAGE1)/runtime.o
test-stage-2-source: export WOVE_TEST_TRACKED_RUNTIME = $(STAGE1)/runtime.tracked.o
test-stage-2-source: $(SOURCE_SCAN) $(NAMING_FACTS) $(CHARACTER_PROGRAM) test-seed-source-abi $(STAGE1)/runtime.tracked.o $(ARRAY_SYNTAX_HEADS) $(ARRAY_SYNTAX_KEYWORDS) $(STAGE2)/source/array-prefix $(STAGE2)/source/shared-prefix $(STAGE2)/source/shared-value $(STAGE2)/source/constructors $(STAGE2)/source/expression-receivers
	"$(SOURCE_SCAN)"
	"$(CHARACTER_PROGRAM)"
	"$(ARRAY_SYNTAX_HEADS)"
	"$(ARRAY_SYNTAX_KEYWORDS)"
	"$(STAGE2)/source/array-prefix"
	"$(STAGE2)/source/shared-prefix"
	"$(STAGE2)/source/shared-value"
	"$(STAGE2)/source/constructors"
	"$(STAGE2)/source/expression-receivers"
	"$(STAGE2)/source/bracket-ranges"
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) tests/support/native/run.py "$(TEST_COMPILER)" tests/support/source_probe/transport.jsonc
	$(PYTHON) tests/stage-2/check_units.py "$(SOURCE_SCAN)" tests/stage-2/numbered_units/cases.jsonc --names "$(NAMING_FACTS)"
	$(PYTHON) tests/stage-2/check_streams.py "$(SOURCE_SCAN)" \
		tests/stage-2/lexer_layouts.tsv tests/stage-2/lexer_errors.tsv tests/stage-2/source_forms.tsv \
		tests/stage-2/source_trees.tsv tests/stage-2/source_metadata.tsv tests/stage-2/source_renderings.tsv \
		tests/stage-2/source_decodings.tsv tests/stage-2/source_modules.tsv tests/stage-2/source_compilations.tsv \
		tests/stage-2/source_callers.tsv \
		$(filter %.wove,$(COMPILER_INPUTS)) \
		"$(SOURCE_PROBE_ROOT)" tests/stage-1/ownership.transfer.wove tests/stage-1/cfg.select.wove

# Keep conditional native consumers from bypassing the complete graph frame.
.PHONY: test-graph-consumer-control
test-graph-consumer-control:
	$(PYTHON) tests/stage-2/check_graphs_control.py

# Give each isolated graph manifest a Make target so checks can run side by side.
$(GRAPH_TESTS): export WOVE_TEST_CLANG = $(CLANG)
$(GRAPH_TESTS): export WOVE_TEST_CFLAGS = $(CFLAGS)
$(GRAPH_TESTS): test-graph/%: tests/stage-2/% $(SOURCE_SCAN)
	$(PYTHON) tests/stage-2/check_graphs.py "$(SOURCE_SCAN)" "$<"

$(GRAPH_LANGUAGE_TESTS) $(GRAPH_INTEROP_TESTS): export WOVE_TEST_RUNTIME = $(STAGE1)/runtime.o
$(GRAPH_LANGUAGE_TESTS) $(GRAPH_INTEROP_TESTS): $(STAGE1)/runtime.o
$(GRAPH_TRACKED_TESTS): export WOVE_TEST_RUNTIME = $(STAGE1)/runtime.tracked.o
$(GRAPH_TRACKED_TESTS): $(STAGE1)/runtime.tracked.o

# Exercise the Base16 and Base62 encoders through both hashing fixture paths.
test-stage-2-hashing: $(HASHING_PROGRAMS) $(HASHING_NATIVE_PROGRAMS)
	sh tests/stage-1/check.sh "$(PYTHON)" "$(STAGE2)/hashing" "$(HASHING_CASES)"
	"$(STAGE2)/hashing/native/base16"
	"$(STAGE2)/hashing/native/base62"

# Reject raw numbers and unrelated scanner kinds at the nominal JSON value interfaces.
.PHONY: test-native-json-kind-types
test-stage-2-json: test-native-json-kind-types
test-native-json-kind-types: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(TEST_COMPILER)" "tests/stage-2/json/kind_refusals/cases.jsonc" --value source_root "$(CURDIR)"

# Run the standalone JSON utilities with the same manifest runner as the seed.
test-stage-2-json: $(JSON_PROGRAMS)
	sh tests/stage-1/check.sh "$(PYTHON)" "$(STAGE2)/json" "$(JSON_CASES)"

# Keep this general Stage 2 helper on the normal final compiler, including its trusted native imports.
test-stage-2-c-ext-vocabulary: $(C_EXT_VOCABULARY_PROGRAM)
	sh tests/stage-1/check.sh "$(PYTHON)" "$(STAGE2)/c_ext_vocabulary" "$(C_EXT_VOCABULARY_FIXTURES)/cases.tsv"

# Exercise full-width byte cursors and native fault coordinates without large allocations.
.PHONY: test-stage-2-byte-spans
# Close raw and cross-domain namespace storage while preserving actual identifiers as numeric data.
.PHONY: test-native-declaration-namespace-types
test-stage-2-byte-spans: test-native-declaration-namespace-types
test-native-declaration-namespace-types: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(TEST_COMPILER)" "tests/stage-2/source_namespaces/cases.jsonc" --value source_root "$(CURDIR)"

test-stage-2-byte-spans: $(BYTE_SPAN_PROGRAMS) $(BYTE_SPAN_RUNTIME) $(BYTE_SPAN_MACROS)
	sh tests/stage-1/check.sh "$(PYTHON)" "$(STAGE2)/byte_spans" "$(BYTE_SPAN_FIXTURES)/cases.tsv"
	$(PYTHON) tests/stage-2/cli/native/check.py --host "$(BYTE_SPAN_RUNTIME)" "$(BYTE_SPAN_FIXTURES)/runtime.tsv"
	$(PYTHON) tests/stage-2/cli/native/check.py --host "$(STAGE2)/byte_spans/comparison_faults" "$(BYTE_SPAN_FIXTURES)/comparison-faults.tsv"

# Call the production runtime directly so its source-span ABI is the test subject.
$(BYTE_SPAN_RUNTIME): $(BYTE_SPAN_FIXTURES)/runtime.c runtime/wove_runtime.c runtime/wove_runtime.h Makefile
	@mkdir -p "$(@D)"
	$(CLANG) -std=c11 $(CFLAGS) -D_XOPEN_SOURCE=700 -D_DARWIN_C_SOURCE -D_GNU_SOURCE -pthread -I runtime "$<" runtime/wove_runtime.c -lm -o "$@"

# Compile native vector macros and runtime definitions in one unit to retain their span ABI.
$(BYTE_SPAN_MACROS): $(BYTE_SPAN_FIXTURES)/runtime_macros.c runtime/wove_runtime.c runtime/wove_runtime.h Makefile
	@mkdir -p "$(@D)"
	$(CLANG) -std=c11 $(CFLAGS) -D_XOPEN_SOURCE=700 -D_DARWIN_C_SOURCE -D_GNU_SOURCE -pthread -I runtime -c "$<" -o "$@"

# Check the standalone diagnostic serializer and JSON reader together.
test-stage-2-diagnostics: $(DIAGNOSTIC_PROGRAM) $(DIAGNOSTIC_ARGV_OPTIONS) $(DIAGNOSTIC_ARGV_READER) $(DIAGNOSTIC_ARGV_PROFILES) $(DIAGNOSTIC_PACKET) $(DIAGNOSTIC_REFERENCE) $(DIAGNOSTIC_CALL_REFERENCE) $(DIAGNOSTIC_ARGUMENT_TYPES) $(DIAGNOSTIC_LEXICAL) $(DIAGNOSTIC_INTEGERS) $(DIAGNOSTIC_BUILTIN_NAMES) $(DIAGNOSTIC_DECLARATIONS) $(DIAGNOSTIC_RETURNS) $(DIAGNOSTIC_INITIALIZER_VALUES) $(DIAGNOSTIC_FIELD_REFERENCE) $(DIAGNOSTIC_INDIRECT_ARITY) $(DIAGNOSTIC_GENERIC_ARITY) $(DIAGNOSTIC_GENERIC_TYPE_ARGUMENTS) $(DIAGNOSTIC_GENERIC_CONSTANT_ARGUMENTS) $(DIAGNOSTIC_RETURN_TYPES) $(DIAGNOSTIC_OPERATOR_TYPES) $(DIAGNOSTIC_UNKNOWN_OPERATIONS) $(DIAGNOSTIC_ARRAY_INDEX_TYPES) $(DIAGNOSTIC_ARRAY_STORE_TYPES) $(DIAGNOSTIC_STRUCT_FIELD_STORE_TYPES) $(DIAGNOSTIC_CONTROL_CONDITION_TYPES) $(DIAGNOSTIC_CONTROL_RANGE_BOUND_TYPES) $(DIAGNOSTIC_CONTROL_RANGE_TYPES) $(DIAGNOSTIC_FUNCTION_SECTIONS) $(DIAGNOSTIC_FUNCTION_SECTION_READER) $(DIAGNOSTIC_CONFIG_READER) $(DIAGNOSTIC_CONFIGURATION) $(DIAGNOSTIC_CONFIG_SYNTAX) $(DIAGNOSTIC_STRUCT_FIELD_INITIALIZER_TYPES) $(DIAGNOSTIC_ASSIGNMENT_OWNERSHIP) $(DIAGNOSTIC_LOCAL_ASSIGNMENT_TYPES) $(DIAGNOSTIC_INDIRECT_ARGUMENT_TYPES) $(DIAGNOSTIC_CONVERSION_WARNINGS) $(DIAGNOSTIC_NON_CALLABLE) $(DIAGNOSTIC_FUNCTION_REFERENCE) $(DIAGNOSTIC_ASSIGNMENT_TARGET) $(DIAGNOSTIC_ARRAY_RANGE_BOUND_TYPES) $(DIAGNOSTIC_ARRAY_ALLOCATION_COUNT_TYPES) $(DIAGNOSTIC_ARRAY_REPEAT_VALUE_TYPES) $(DIAGNOSTIC_ARRAY_LIST_ELEMENT_TYPES) $(DIAGNOSTIC_ARRAY_PUSH_VALUE_TYPES) $(DIAGNOSTIC_ARRAY_RESERVE_CAPACITY_TYPES) $(DIAGNOSTIC_ARRAY_MUTATION_OPERAND_TYPES) $(DIAGNOSTIC_ENUM_PAYLOAD_TYPES) $(DIAGNOSTIC_ENUM_PAYLOAD_ARITY) $(DIAGNOSTIC_ARRAY_INITIALIZER_COUNTS) $(DIAGNOSTIC_REQUIRED_FIELDS) $(DIAGNOSTIC_RECURSIVE_LAYOUTS) $(DIAGNOSTIC_MATCH_FORMS) $(DIAGNOSTIC_MATCH_BINDERS) $(DIAGNOSTIC_ENUM_VARIANTS) $(DIAGNOSTIC_NOMINAL_TYPE_FACTS) $(DIAGNOSTIC_NOMINAL_TYPES) $(DIAGNOSTIC_DUPLICATE_ENUM_CASES) $(DIAGNOSTIC_MISSING_ENUM_CASES) $(DIAGNOSTIC_DUPLICATE_STRUCT_INITIALIZERS) $(DIAGNOSTIC_CAPTURED_FACTS) $(DIAGNOSTIC_OPERATION_SIGNATURES) $(DIAGNOSTIC_MISSING_RETURN) $(DIAGNOSTIC_UNREACHABLE)
	sh tests/stage-1/check.sh "$(PYTHON)" "$(STAGE2)/diagnostics" "$(DIAGNOSTIC_FIXTURES)/cases.tsv"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(TEST_COMPILER)" "$(DIAGNOSTIC_FIXTURES)/function_section_refusals/cases.jsonc" --value source_root "$(CURDIR)"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(TEST_COMPILER)" "$(DIAGNOSTIC_FIXTURES)/builtin_name_refusals/cases.jsonc" --value source_root "$(CURDIR)"

# Exercise target-independent navigation with a trap and conditional graphs with one observed tool context.
.PHONY: test-native-inspect
test-native-inspect: $(TEST_COMPILER)
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" tests/stage-2/cli/native/inspect/aliases/cases.jsonc
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" tests/stage-2/inspect/aliases/native-cases.jsonc
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" tests/stage-2/inspect/expressions/cli.jsonc
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" tests/stage-2/inspect/expressions/native-cases.jsonc
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" tests/stage-2/cli/native/inspect/presentation/cases.jsonc
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" tests/stage-2/cli/native/inspect/coordinates/cases.jsonc
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" tests/stage-2/cli/native/inspect/symbols/cases.jsonc
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" tests/stage-2/cli/native/inspect/type-targets/cases.jsonc
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" tests/stage-2/cli/native/inspect/constants/cases.jsonc
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" tests/stage-2/cli/native/inspect/nominal-uses/cases.jsonc
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" tests/stage-2/cli/native/inspect/wrapped-uses/cases.jsonc
	"$(TEST_COMPILER)" test stage-2/source/type_uses.wove --jobs 1
	"$(TEST_COMPILER)" test stage-2/driver/inspect/types/source.wove --jobs 1
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" tests/stage-2/cli/native/inspect/modules/cases.jsonc
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" tests/stage-2/cli/native/inspect/modules/native-cases.jsonc
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" tests/stage-2/cli/native/inspect/cases.jsonc
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" tests/stage-2/cli/native/inspect/functions/cases.jsonc
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" tests/stage-2/cli/native/inspect/function/cases.jsonc
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" tests/stage-2/cli/native/inspect/function/native-cases.jsonc
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" tests/stage-2/cli/native/inspect/bindings/cases.jsonc
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" tests/stage-2/cli/native/inspect/bindings/partial.jsonc
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" tests/stage-2/cli/native/inspect/counters/cases.jsonc
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" tests/stage-2/cli/native/inspect/items/cases.jsonc
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" tests/stage-2/cli/native/inspect/fields/cases.jsonc
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" tests/stage-2/cli/native/inspect/field-views/cases.jsonc
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" tests/stage-2/cli/native/inspect/metadata/pure-cases.jsonc
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" tests/stage-2/cli/native/inspect/metadata/native-cases.jsonc
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" tests/stage-2/cli/native/inspect/types/pure-cases.jsonc
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" tests/stage-2/cli/native/inspect/native-storage/cases.jsonc
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" tests/stage-2/cli/native/inspect/types/native-cases.jsonc
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" tests/stage-2/cli/native/inspect/target/cases.jsonc
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" tests/stage-2/cli/native/inspect/scalars/cases.jsonc

# Verify selected committed expression facts independently of CLI presentation.
.PHONY: test-inspect-expressions
test-inspect-expressions: $(STAGE2)/inspect/expressions
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(STAGE2)/inspect/expressions" tests/stage-2/inspect/expressions/cases.jsonc

$(STAGE2)/inspect/expressions: tests/stage-2/inspect/expressions/main.wove $(COMPILER_BUILD_INPUTS) $(TEST_COMPILER)
	@mkdir -p "$(@D)"
	$(call build_unit_program)

# Verify module insertion intervals, initialized edge prefixes and shared stale publication without semantic planning.
.PHONY: test-inspect-modules
test-inspect-modules: $(STAGE2)/inspect/modules
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(STAGE2)/inspect/modules" tests/stage-2/inspect/modules/cases.jsonc

$(STAGE2)/inspect/modules: tests/stage-2/inspect/modules/main.wove $(COMPILER_BUILD_INPUTS) $(TEST_COMPILER)
	@mkdir -p "$(@D)"
	"$(TEST_COMPILER)" build "$<" -o "$@"

# Compare indexed source coordinates at every byte, including CRLF and UTF-8 interiors.
.PHONY: test-inspect-context
test-inspect-context: $(STAGE2)/inspect/context
	"$<"

$(STAGE2)/inspect/context: tests/stage-2/inspect/context/main.wove $(COMPILER_BUILD_INPUTS) $(TEST_COMPILER)
	@mkdir -p "$(@D)"
	"$(TEST_COMPILER)" build "$<" --jobs 1 --cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Exercise actual generic workspace exhaustion with one request-owned native batch.
.PHONY: test-inspect-native-retry
test-inspect-native-retry: $(STAGE2)/inspect/native-retry
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(STAGE2)/inspect/native-retry)" tests/stage-2/cli/native/inspect/scalars/retry-cases.jsonc

$(STAGE2)/inspect/native-retry: tests/stage-2/inspect/native_facts/main.wove $(COMPILER_BUILD_INPUTS) $(TEST_COMPILER)
	@mkdir -p "$(@D)"
	"$(TEST_COMPILER)" build "$<" -o "$@"

# Validate declaration allocations independently of any compiler executable or bootstrap path.
.PHONY: test-expression-kinds
test-expression-kinds:
	$(PYTHON) tools/check-expression-kinds.py stage-2/ir/expression/kinds.wove
	$(PYTHON) tests/stage-2/expression-kinds/check.py tools/check-expression-kinds.py stage-2/ir/expression/kinds.wove tests/stage-2/expression-kinds/cases.jsonc

# Preserve encoded operation boundaries and ordinary/deferred lowering through the final compiler.
UTILITY_WORK += test-expression-kinds test-expression-kind-operations

.PHONY: test-expression-kind-operations
test-expression-kind-operations: $(STAGE2)/expression-kinds
	"$(STAGE2)/expression-kinds"
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) "$(NATIVE_CLI_FIXTURES)/check.py" "$(TEST_COMPILER)" tests/stage-2/expression-kinds/runtime.tsv

$(STAGE2)/expression-kinds: tests/stage-2/expression-kinds/main.wove $(COMPILER_BUILD_INPUTS) $(TEST_COMPILER)
	@mkdir -p "$(@D)"
	$(call build_unit_program,)

# Project retained callable-alias identities and import targets through the final compiler.
UTILITY_WORK += test-inspect-aliases

.PHONY: test-inspect-aliases
test-inspect-aliases: $(STAGE2)/inspect/aliases
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(STAGE2)/inspect/aliases" tests/stage-2/inspect/aliases/cases.jsonc

$(STAGE2)/inspect/aliases: tests/stage-2/inspect/aliases/main.wove $(COMPILER_BUILD_INPUTS) $(TEST_COMPILER)
	@mkdir -p "$(@D)"
	$(call build_unit_program,)

# Project exact ordinary field declarations and sites through the final compiler.
.PHONY: test-inspect-fields
test-inspect-fields: $(STAGE2)/inspect/fields
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(STAGE2)/inspect/fields" tests/stage-2/inspect/fields/cases.jsonc

$(STAGE2)/inspect/fields: tests/stage-2/inspect/fields/rows.wove $(COMPILER_BUILD_INPUTS) $(TEST_COMPILER)
	@mkdir -p "$(@D)"
	"$(TEST_COMPILER)" build "$<" -o "$@"

# Exercise shared scalar observations and their normal compatibility wrapper through the final compiler.
.PHONY: test-native-scalar-observation
test-native-scalar-observation: $(STAGE2)/scalar-facts/main $(STAGE2)/scalar-facts/prefix
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(STAGE2)/scalar-facts/main)" tests/stage-2/scalar_facts/cases.jsonc
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(STAGE2)/scalar-facts/prefix)" tests/stage-2/scalar_facts/prefix-cases.jsonc

$(addprefix $(STAGE2)/scalar-facts/,main prefix): $(STAGE2)/scalar-facts/%: tests/stage-2/scalar_facts/%.wove tests/stage-2/scalar_facts/prefix.c $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS)
	@mkdir -p "$(@D)"
	"$(TEST_COMPILER)" build "$<" -o "$@"

# Check the navigation-only planner through the normal final compiler and external data.
.PHONY: test-inspect-plan
test-inspect-plan: $(STAGE2)/inspect/plan
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(STAGE2)/inspect/plan" tests/stage-2/inspect/cases.jsonc

$(STAGE2)/inspect/plan: tests/stage-2/inspect/plan.wove stage-2/driver/inspect/plan.wove $(COMPILER_BUILD_INPUTS) $(TEST_COMPILER)
	@mkdir -p "$(@D)"
	"$(TEST_COMPILER)" build "$<" -o "$@"

# Check exact local/formal identities, callable shapes and signature/body publication boundaries.
.PHONY: test-inspect-bindings
test-inspect-bindings: $(STAGE2)/inspect/bindings
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(STAGE2)/inspect/bindings" tests/stage-2/inspect/bindings/cases.jsonc

$(STAGE2)/inspect/bindings: tests/stage-2/inspect/bindings/rows.wove $(COMPILER_BUILD_INPUTS) $(TEST_COMPILER)
	@mkdir -p "$(@D)"
	"$(TEST_COMPILER)" build "$<" -o "$@"

# Exercise the exact compiler-needed owning Boolean array through both producers and a cleanup ledger.
.PHONY: test-seed-owned-bool test-native-owned-bool
test-seed-owned-bool: $(STAGE1)/owned_bool/claims $(STAGE1)/owned_bool/claims.tracked
	sh tests/stage-1/check.sh "$(PYTHON)" "$(STAGE1)/owned_bool" tests/stage-1/owned_bool/cases.tsv

test-native-owned-bool: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS=$(call shell_quote,$(CFLAGS) -Wall -Wextra -Wpedantic -Werror) \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" tests/stage-1/owned_bool/native.tsv "$(STAGE2)/owned-bool"

# Retain exact unsigned field-type codes through the existing owner and view lowering.
.PHONY: test-seed-owned-u32 test-native-owned-u32
test-seed-owned-u32: $(STAGE1)/owned_u32/facts $(STAGE1)/owned_u32/facts.tracked
	sh tests/stage-1/check.sh "$(PYTHON)" "$(STAGE1)/owned_u32" tests/stage-1/owned_u32/cases.tsv

test-native-owned-u32: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS=$(call shell_quote,$(CFLAGS) -Wall -Wextra -Wpedantic -Werror) \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" tests/stage-1/owned_u32/native.tsv "$(STAGE2)/owned-u32"

# Exercise compiler-needed u64 owners through both producers and the shared cleanup ledger.
.PHONY: test-seed-owned-u64 test-native-owned-u64
test-stage-1: test-seed-owned-u64
UTILITY_WORK += test-native-owned-u64
test-seed-owned-u64: $(STAGE1)/owned_u64/main $(STAGE1)/owned_u64/main.tracked
	sh tests/stage-1/check.sh "$(PYTHON)" "$(STAGE1)/owned_u64" tests/stage-1/owned_u64/cases.tsv

test-native-owned-u64: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS=$(call shell_quote,$(CFLAGS) -Wall -Wextra -Wpedantic -Werror) \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" tests/stage-1/owned_u64/native.tsv "$(STAGE2)/owned-u64"

# Use the same byte-identity and cleanup oracle for seed and final-compiler field transfers.
.PHONY: test-seed-record-field-move test-native-record-field-move
test-seed-record-field-move: $(STAGE1)/field_move/terminal
	@status=0; "$<" || status=$$?; test "$$status" -eq 42

test-native-record-field-move: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS=$(call shell_quote,$(CFLAGS) -Wall -Wextra -Wpedantic -Werror) \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" tests/stage-1/field_move/native.tsv "$(STAGE2)/record-field-move"

# Keep the generic flag/value/positional specification nominal across compiler descriptors and parser rows.
.PHONY: test-native-spec-form-types
test-stage-2-cli: test-native-spec-form-types
test-native-spec-form-types: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(TEST_COMPILER)" "$(CLI_FIXTURES)/spec_form_refusals/cases.jsonc" --value source_root "$(CURDIR)"

# Keep parser outcomes and implicit flag values nominal across their stored APIs.
.PHONY: test-native-argv-outcome-types
test-stage-2-cli: test-native-argv-outcome-types
test-native-argv-outcome-types: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(TEST_COMPILER)" "$(CLI_FIXTURES)/outcome_refusals/cases.jsonc" --value source_root "$(CURDIR)"

# Run general argv fixtures through the final compiler and keep the seed subject explicit.
test-stage-2-cli: $(CLI_PROGRAMS) $(COMMAND_PROGRAM) test-seed-cli-host-entry
	sh tests/stage-1/check.sh "$(PYTHON)" "$(STAGE2)/cli" "$(CLI_CASES)"
	$(PYTHON) "$(COMMAND_FIXTURES)/check.py" "$(COMMAND_PROGRAM)" "$(COMMAND_FIXTURES)/cases.tsv"

# Close numeric and cross-domain calls at the actual option and argument storage types.
.PHONY: test-native-option-form-types
test-stage-2-cli: test-native-option-form-types
test-native-option-form-types: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(TEST_COMPILER)" "$(CLI_FIXTURES)/option_form_refusals/cases.jsonc" --value source_root "$(CURDIR)"

# Retain the original bootstrap-only status independently of the general native argv entry.
.PHONY: test-seed-cli-host-entry
test-seed-cli-host-entry: $(SEED_CLI_ENTRY)
	sh tests/stage-1/check.sh "$(PYTHON)" "$(STAGE1)/cli" "$(CLI_FIXTURES)/seed-cases.tsv"

$(SEED_CLI_ENTRY).c: $(CLI_FIXTURES)/host_entry.wove $(SEED)
	$(call emit_seed_graph,$(SEED_COMPILER))

$(SEED_CLI_ENTRY): $(SEED_CLI_ENTRY).c $(STAGE1)/runtime.o
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) -I runtime "$<" "$(STAGE1)/runtime.o" -o "$@"

# Keep the aggregate entry point for installed-compiler and worker checks.
test-stage-2-native: test-stage-2-native-cli test-stage-2-native-interop test-stage-2-f80 test-stage-2-workers

# CI can distribute the children of these two recipe-free aggregates independently.
NATIVE_CLI_WORK += $(if $(NATIVE_CLI_CI),$(NATIVE_PARALLEL_TARGETS),test-native-parallel) $(NATIVE_CLI_TESTS) \
	test-native-discovery test-native-debug test-native-fmt test-native-dependency-plan \
	$(if $(NATIVE_CLI_CI),$(EMISSION_METADATA_TESTS),test-native-emission-metadata) \
	test-native-generation-plan test-native-place-set-contracts test-native-expression-receiver-contracts

# Keep the pure generation policy's host and original-role oracles independent of actual runner scheduling.
.PHONY: test-native-generation-plan
test-native-generation-plan: test-native-generation-failures test-native-generation-execution $(TEST_COMPILER)
	$(PYTHON) tests/stage-2/generation/check.py "$(TEST_COMPILER)"

# A private staging failure must stay terminal at every live-runner width.
.PHONY: test-native-generation-failures
test-native-generation-failures: $(TEST_COMPILER)
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) tests/support/native/run.py "$(TEST_COMPILER)" tests/stage-2/generation/faults/cases.jsonc
NATIVE_CLI_WORK += test-stage-2-prepared-entry test-stage-2-compile-environment test-native-entries test-native-split

# Exercise caller-owned C under the actual selected target and SDK with separate generated objects.
.PHONY: test-native-split
test-native-split: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/split/recipes.jsonc"

# Check complete prepared command transport and real-child receipts at independent widths.
.PHONY: test-native-generation-execution
test-native-generation-execution: test-native-generation-preparation $(TEST_COMPILER)
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) tests/support/native/run.py "$(TEST_COMPILER)" tests/stage-2/generation/execution/cases.jsonc

# An admitted preparation failure keeps its original diagnostic and canonical retained C without starting native work.
.PHONY: test-native-generation-preparation
test-native-generation-preparation: $(TEST_COMPILER)
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) tests/support/native/run.py "$(TEST_COMPILER)" tests/stage-2/generation/preparation/cases.jsonc

# Check injected accounting, terminal snapshots and owner cleanup in the normal Runtime suite.
.PHONY: test-stage-2-probe-attribution
test-stage-2-probe-attribution: $(TEST_COMPILER)
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) tests/support/native/run.py "$(TEST_COMPILER)" tests/stage-2/probe_attribution/cases.jsonc
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) tests/support/native/run.py "$(TEST_COMPILER)" tests/stage-2/probe_attribution/core-cases.jsonc

# Check that native environment capture owns stable bytes across later libc changes.
.PHONY: test-stage-2-compile-environment
test-stage-2-compile-environment: $(STAGE2)/environment-lookup $(SOURCE_SCAN)
	"$(STAGE2)/environment-lookup"
	WOVE_TEST_CLANG="$(CLANG)" $(PYTHON) tests/stage-2/environment/check.py "$(SOURCE_SCAN)" stage-1/emit.py runtime tests/stage-2/environment/cases.jsonc

$(STAGE2)/environment-lookup: tests/stage-2/environment_lookup.wove $(TEST_COMPILER)
	"$(TEST_COMPILER)" build "$<" -o "$@"
test-stage-2-native-interop: $(NATIVE_INTEROP_CHECKS) $(NATIVE_HEADER_TESTS)

# Give independent numbered-build cases to Make's existing workers.
NATIVE_PARALLEL_SHARDS := 0 1 2 3
NATIVE_PARALLEL_TARGETS := $(addprefix test-native-parallel-,$(NATIVE_PARALLEL_SHARDS))

STAGE_COMPARISON_TESTS := test-native-discovery test-native-emission

NATIVE_TESTS := $(NATIVE_CLI_TESTS) $(NATIVE_INTEROP_TESTS) $(NATIVE_PARALLEL_TARGETS) $(NATIVE_HEADER_TARGETS) \
	$(filter-out test-stage-2-header-shards,$(NATIVE_HEADER_AUX_TARGETS)) \
	test-native-target-scope test-native-discovery test-native-debug test-native-parallel test-native-fmt $(NATIVE_NUMERIC_TESTS) test-native-library \
	test-native-c-ext-library test-native-library-cases test-native-library-units test-native-emission test-native-macro-modes test-native-fcntl-optional test-native-limits $(NATIVE_HEADER_TESTS) test-native-stdlib-termination test-native-entries
.PHONY: $(NATIVE_TESTS) test-native-numeric

$(NATIVE_TESTS): export WOVE_TEST_CLANG = $(CLANG)
$(NATIVE_TESTS): export WOVE_TEST_CFLAGS = $(CFLAGS)
$(NATIVE_TESTS): export WOVE_TEST_RUNTIME = $(STAGE1)/runtime.o
$(NATIVE_TESTS): $(STAGE1)/runtime.o
$(filter-out $(STAGE_COMPARISON_TESTS),$(NATIVE_TESTS)): $(TEST_COMPILER)
# These consumers compare the seed-built and intermediate native driver stages.
$(STAGE_COMPARISON_TESTS): $(BOOTSTRAP_COMPILER) $(NATIVE_COMPILER)

# Each manifest stages the compiler and its inputs in its own temporary directory.
$(NATIVE_CLI_TESTS) $(NATIVE_INTEROP_TESTS): test-native/%: $(NATIVE_CLI_FIXTURES)/%
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/check.py" "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/$*" $(NATIVE_QUERY_VALUES)

# Predicate contract edits must invalidate cached generated consumers and retain the prior executable after rejection.
.PHONY: test-native-init-bit-identity
test-native/init-bit/cases.tsv: test-native-init-bit-identity
test-native-init-bit-identity: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/init-bit/identity-cases.jsonc"

# Project checked emission decisions using the ordinary final compiler and shared CLI runner.
EMISSION_FACTS := $(STAGE2)/emit/facts

EMISSION_FACT_TESTS := test-native/fixed-field-read/cases.tsv test-native/record-options/cases.tsv \
	test-native/callbacks/cases.tsv test-native/retained-callback/cases.tsv \
	test-native/function_values/cases.tsv test-native/callable_aliases/cases.tsv test-native/callable-storage/cases.tsv test-native/string-macros/cases.tsv

$(EMISSION_FACT_TESTS): NATIVE_QUERY_VALUES = --value emission_facts "$(abspath $(EMISSION_FACTS))"
$(EMISSION_FACT_TESTS) test-native-macro-modes: $(EMISSION_FACTS)

test-native/callable_aliases/cases.tsv: NATIVE_QUERY_VALUES = --value emission_facts "$(abspath $(EMISSION_FACTS))" --value native_clang "$(CLANG)" --value runtime_include "$(abspath runtime)"

# Reuse the callable facts and collision proof for native scalar signature leaves.
test-native/native-scalar-callables/cases.tsv: $(EMISSION_FACTS) $(STAGE2)/generics/callable-keys
test-native/native-scalar-callables/cases.tsv: NATIVE_QUERY_VALUES = --value emission_facts "$(abspath $(EMISSION_FACTS))" --value callable_keys "$(abspath $(STAGE2)/generics/callable-keys)"

# Link true external readonly objects so native identity oracles cannot pass through copied temporaries.
RECORD_GLOBAL_OBJECT := $(STAGE2)/record-globals/objects.o

test-native/record-globals/cases.tsv: test-native-record-global-objects

.PHONY: test-native-record-global-objects
test-native-record-global-objects: $(RECORD_GLOBAL_OBJECT) $(TEST_COMPILER)
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/record-globals/native.jsonc" --value record_globals_object "$(abspath $(RECORD_GLOBAL_OBJECT))"

$(RECORD_GLOBAL_OBJECT): $(addprefix $(NATIVE_CLI_FIXTURES)/record-globals/,objects.c objects.h) $(NATIVE_CLI_FIXTURES)/record-values/types.h Makefile
	mkdir -p "$(@D)"
	$(call shell_quote,$(CLANG)) -std=c11 -O3 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -c "$<" -o "$@"

test-native/descriptor-provenance/cases.tsv: NATIVE_QUERY_VALUES = --value emission_facts "$(abspath $(EMISSION_FACTS))" --value native_clang "$(CLANG)" --value runtime_include "$(abspath runtime)"
test-native/descriptor-provenance/cases.tsv: $(EMISSION_FACTS)

WORKER_SCOPE_OBSERVER := $(STAGE2)/workers/scope.o
WORKER_SCOPE_FLAGS := -O3 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer
WORKER_QUERY_VALUES = --value emission_facts "$(abspath $(EMISSION_FACTS))" \
	--value scope_builder "$(abspath $(WORKER_FIXTURES)/scope.py)" \
	--value scope_observer "$(abspath $(WORKER_SCOPE_OBSERVER))" \
	--value native_clang "$(CLANG)" --value runtime_include "$(abspath runtime)"

test-native/workers/cases.tsv: NATIVE_QUERY_VALUES = $(WORKER_QUERY_VALUES)
test-native/workers/cases.tsv test-stage-2-workers: $(EMISSION_FACTS) $(WORKER_SCOPE_OBSERVER)

# Keep the observer on the original allocator and native thread APIs.
$(WORKER_SCOPE_OBSERVER): $(WORKER_FIXTURES)/scope.c $(RUNTIME_HEADER) Makefile
	mkdir -p "$(@D)"
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) $(WORKER_SCOPE_FLAGS) -pthread -I runtime -c "$<" -o "$@"

$(EMISSION_FACTS): tests/stage-2/emit/facts/main.wove $(wildcard tests/stage-2/emit/facts/*.wove) $(COMPILER_BUILD_INPUTS) $(TEST_COMPILER)
	mkdir -p "$(@D)"
	"$(TEST_COMPILER)" build "$<" -o "$@"

# Check complete wait/resource operand order and uniqueness once per provider context.
.PHONY: test-native-wait-header-facts
NATIVE_INTEROP_WORK += test-native-wait-header-facts
test-native-wait-header-facts: $(TEST_COMPILER) $(EMISSION_FACTS)
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/wait_usage/header-facts.jsonc" --value emission_facts "$(abspath $(EMISSION_FACTS))"

# Exercise canonical export admission through its real generated header and C consumer.
.PHONY: test-native-c-ext-library
test-native-c-ext-library:
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/library/check.py" "$(TEST_COMPILER)" tests/stage-2/c_ext_vocabulary/library-cases.jsonc

# Check phase labels and fresh-process isolation alongside the existing phase fixtures.
.PHONY: test-native-phase-controls
test-native/phases.tsv: test-native-phase-controls
test-native-phase-controls:
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/phases/check.py"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/phases/diagnostics.py"
	$(PYTHON) tests/support/native/staging_test.py

# Keep each numbered-build scenario together and distribute independent scenarios.
test-native-parallel: $(NATIVE_PARALLEL_TARGETS)

$(NATIVE_PARALLEL_TARGETS): test-native-parallel-%:
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/parallel/check.py" "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/parallel/cases.jsonc" "$*" "$(words $(NATIVE_PARALLEL_SHARDS))"

# Inspect the checked native dependency inventory through the installed compiler.
.PHONY: test-native-dependency-plan
test-native-dependency-plan: $(TEST_COMPILER)
	$(PYTHON) tests/stage-2/native_plan/check.py "$(TEST_COMPILER)"

# Schedule independent emission manifests together while retaining the complete focused suite.
.PHONY: test-native-emission-metadata
EMISSION_METADATA_TESTS := test-native-emission-catalog test-native-module-ownership test-native-module-interfaces test-native-module-artifacts
test-native-emission-metadata: $(EMISSION_METADATA_TESTS)

# Check only emitter-owned Wove rows and opaque generated byte ranges.
EMISSION_SHARED := tests/stage-2/emit/shared
EMISSION_PRODUCERS := $(STAGE2)/emit/shared
EMISSION_CATALOG := $(EMISSION_PRODUCERS)/catalog/driver
EMISSION_OWNERSHIP := $(EMISSION_PRODUCERS)/ownership/driver
EMISSION_SANITIZED := $(EMISSION_PRODUCERS)/sanitized/driver
EMISSION_FIXTURE_INPUTS := $(EMISSION_SHARED)/catalog.wove $(EMISSION_SHARED)/ownership.wove \
	tests/stage-2/emit/catalog/probe.wove tests/stage-2/emit/naming/writer.wove \
	tests/stage-2/emit/naming/facts.wove tests/stage-2/emit/naming/canonical.wove \
	tests/stage-2/emit/modules/probe.wove tests/stage-2/emit/interfaces/members.wove

# Keep the catalog profile separate from the default owner/member profile.
$(EMISSION_CATALOG): $(EMISSION_FIXTURE_INPUTS) wovec.jsonc $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	@mkdir -p "$(@D)"
	ln -sf "$(abspath wovec.jsonc)" "$(@D)/wovec.jsonc"
	cd "$(@D)" && CLANG=$(call shell_quote,$(CLANG)) "$(abspath $(TEST_COMPILER))" build "$(abspath $(EMISSION_SHARED)/catalog.wove)" --jobs 1 -o "$(abspath $@)"

# Both consumers borrow one immutable normal producer but retain private case workspaces.
$(EMISSION_OWNERSHIP): $(EMISSION_FIXTURE_INPUTS) $(EMISSION_SHARED)/ownership.jsonc $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	@mkdir -p "$(@D)"
	ln -sf "$(abspath $(EMISSION_SHARED)/ownership.jsonc)" "$(@D)/wovec.jsonc"
	cd "$(@D)" && CLANG=$(call shell_quote,$(CLANG)) "$(abspath $(TEST_COMPILER))" build "$(abspath $(EMISSION_SHARED)/ownership.wove)" -o "$(abspath $@)"

# Sanitized assertions use their own producer with the original optimization and sanitizer flags.
$(EMISSION_SANITIZED): $(EMISSION_FIXTURE_INPUTS) $(EMISSION_SHARED)/ownership.jsonc $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	@mkdir -p "$(@D)"
	ln -sf "$(abspath $(EMISSION_SHARED)/ownership.jsonc)" "$(@D)/wovec.jsonc"
	cd "$(@D)" && CLANG=$(call shell_quote,$(CLANG)) "$(abspath $(TEST_COMPILER))" build "$(abspath $(EMISSION_SHARED)/ownership.wove)" --cflag=-O3 --cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$(abspath $@)"

.PHONY: test-native-emission-catalog
test-native-emission-catalog: $(TEST_COMPILER) $(EMISSION_CATALOG)
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) tests/support/native/run.py "$(TEST_COMPILER)" tests/stage-2/emit/catalog/cases.jsonc --value catalog_driver "$(abspath $(EMISSION_CATALOG))" --value name_writer "$(abspath $(EMISSION_CATALOG))"

# Prepare module ownership from checked names and helper facts through standalone Wove controls.
.PHONY: test-native-module-ownership
test-native-module-ownership: $(TEST_COMPILER) $(EMISSION_OWNERSHIP) $(EMISSION_SANITIZED)
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) tests/support/native/run.py "$(TEST_COMPILER)" tests/stage-2/emit/modules/cases.jsonc --value ownership_driver "$(abspath $(EMISSION_OWNERSHIP))" --value ownership_sanitized "$(abspath $(EMISSION_SANITIZED))"

# Schedule independent header and storage manifests without sharing their private workspaces.
.PHONY: test-native-module-interfaces
test-native-module-interfaces: test-native-module-interface-headers test-native-module-interface-storage

# Check prepared rendering facts and selective interfaces through standalone Wove controls.
.PHONY: test-native-module-interface-headers
test-native-module-interface-headers: $(TEST_COMPILER) $(EMISSION_OWNERSHIP) $(EMISSION_SANITIZED)
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) tests/support/native/run.py "$(TEST_COMPILER)" tests/stage-2/emit/interfaces/cases.jsonc --value ownership_driver "$(abspath $(EMISSION_OWNERSHIP))" --value ownership_sanitized "$(abspath $(EMISSION_SANITIZED))"

# Check physical storage owners and sanitized shared-storage behavior independently.
.PHONY: test-native-module-interface-storage
test-native-module-interface-storage: $(TEST_COMPILER)
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) tests/support/native/run.py "$(TEST_COMPILER)" tests/stage-2/emit/interfaces/storage.jsonc

# One declared jobs=1 profile builds the immutable writer; generated fixture grouping is checked separately.
ARTIFACT_WRITER := $(STAGE2)/emit/artifacts/producer/writer
ARTIFACT_WRITER_PROFILE := tests/stage-2/emit/artifacts/writer.jsonc

$(ARTIFACT_WRITER): tests/stage-2/emit/artifacts/write.wove $(ARTIFACT_WRITER_PROFILE) $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	@mkdir -p "$(@D)"
	ln -sf "$(abspath $(ARTIFACT_WRITER_PROFILE))" "$(@D)/wovec.jsonc"
	cd "$(@D)" && CLANG=$(call shell_quote,$(CLANG)) "$(abspath $(TEST_COMPILER))" build \
		"$(abspath tests/stage-2/emit/artifacts/write.wove)" -o "$(abspath $@)"

# Compile explicit per-module C/header artifacts serially, then link their exact object list.
.PHONY: test-native-module-artifacts
test-native-module-artifacts: $(TEST_COMPILER) $(ARTIFACT_WRITER)
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) tests/support/native/run.py "$(TEST_COMPILER)" tests/stage-2/emit/artifacts/cases.jsonc --value writer "$(abspath $(ARTIFACT_WRITER))"
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) tests/support/native/run.py "$(TEST_COMPILER)" tests/stage-2/emit/artifacts/native-includes/cases.jsonc --value writer "$(abspath $(ARTIFACT_WRITER))"

# Check exact include membership, bounded counts and original artifact preservation in Wove.
.PHONY: test-native-aggregation
test-native-aggregation: $(AGGREGATION_CHECK)
	@status=0; "$(AGGREGATION_CHECK)" || status=$$?; test "$$status" -eq 42

# Verify native compile/link failures and transactional module-tree rollback through the public compiler.
.PHONY: test-native-module-compilation
test-native-module-compilation: $(TEST_COMPILER) test-native-aggregation
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) tests/support/native/run.py "$(TEST_COMPILER)" tests/stage-2/cli/native/modules/cases.jsonc
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) tests/support/native/run.py "$(TEST_COMPILER)" tests/stage-2/cli/native/modules/directory.jsonc
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) tests/support/native/run.py "$(TEST_COMPILER)" tests/stage-2/cli/native/modules/context/cases.jsonc
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) tests/support/native/run.py "$(TEST_COMPILER)" tests/stage-2/cli/native/modules/batch/cases.jsonc
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) tests/support/native/run.py "$(TEST_COMPILER)" tests/stage-2/cli/native/modules/isolation/cases.jsonc

# Check command-scoped target queries through public roots and independent mutation fixtures.
test-native-target-scope: $(STAGE2)/target-scope-controls
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" tests/stage-2/target_scope/public.jsonc
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(STAGE2)/target-scope-controls)" tests/stage-2/target_scope/controls.jsonc

# Build the target-scope API fixture with ordinary installed-compiler settings.
$(STAGE2)/target-scope-controls: tests/stage-2/target_scope/main.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS)
	"$(TEST_COMPILER)" build "$<" --jobs 1 -o "$@"

test-native-discovery: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/discovery/check.py" "$(BOOTSTRAP_COMPILER)" "$(NATIVE_COMPILER)" "$(TEST_COMPILER)"

test-native-debug:
	sh "$(NATIVE_CLI_FIXTURES)/debug/check.sh" "$(PYTHON)" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/debug/cases.tsv"

# Project checked names through the existing supplied-graph transport, independently of generated C.
$(NAMING_FACTS): tests/stage-2/emit/naming/supplied.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	@mkdir -p "$(@D)"
	"$(TEST_COMPILER)" build "$<" --jobs 1 -o "$@"

# Check source formatting and filesystem replacement through a relocated compiler.
test-native-fmt: test-native-fmt-imports test-native-fmt-inferred-operations test-native-fmt-git-changed test-native-fmt-doc-spacing test-native-fmt-line-width test-native-fmt-call-layout test-native-fmt-constructor-layout test-native-fmt-function-headers test-native-fmt-condition-headers test-metadata-positions test-native-fmt-doc-strings test-native-fmt-expect-lines test-native-fmt-branch-lines test-native-fmt-compact-types test-native-fmt-defaults test-native-fmt-metadata-lines test-native-fmt-group-uses test-native-fmt-function-lines test-native-fmt-body-lines test-native-fmt-struct-lines
	sh "$(NATIVE_CLI_FIXTURES)/fmt/check.sh" "$(PYTHON)" "$(abspath $(TEST_COMPILER))"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/callers/cases.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/callers/options.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/canonical/cases.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/diagnostics/cases.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/compact/booleans.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/compact/integers.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/compact/fields.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/compact/indexed-fields.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/compact/indexes.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/compact/ranges.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/compact/structs.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/compact/arrays.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/compact/repeated-arrays.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/compact/borrows.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/compact/checked-conversions.jsonc"

# Verify import organization through canonical formatting and production round trips.
.PHONY: test-native-fmt-imports
test-native-fmt-imports: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/imports/merge.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/imports/sort.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/imports/provider-order.jsonc" --value source_root "$(CURDIR)"

# Verify width-driven expression layout, compact single-child arms and bounded rendering.
.PHONY: test-native-fmt-line-width
# Check inferred-head defaults, precedence, typed exclusions and formatter fixed points.
.PHONY: test-native-fmt-inferred-operations
test-native-fmt-inferred-operations: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/compact/inferred-heads.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/boolean-operators/format.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/compact/unary-receivers.jsonc"

# Check the bundled Darwin clock result and native failure.
.PHONY: test-native-clock-nsec
NATIVE_CLI_WORK += test-native-clock-nsec
test-native-clock-nsec: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/clock-nsec/cases.jsonc"

# Resolve private native types only when selected members demand their contracts.
.PHONY: test-native-bridge-type-demand
NATIVE_CLI_WORK += test-native-bridge-type-demand
test-native-bridge-type-demand: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/bridge-type-demand/cases.jsonc"

# Preserve native interior metadata and original-window projections through formatting.
# Preserve explicit integer-pattern type comparisons without reinterpreting their magnitudes.
# Preserve captured statement cfg placement through existing carriers and keep earlier failures intact.
.PHONY: test-native-statement-cfg-transport
NATIVE_CLI_WORK += test-native-statement-cfg-transport
test-native-statement-cfg-transport: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/statement-cfg-transport/cases.jsonc"

# Explain the checked module-root requirement and preserve lexical/name guards and repair execution.
.PHONY: test-native-module-root-diagnostics
NATIVE_CLI_WORK += test-native-module-root-diagnostics
test-native-module-root-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/module-root-diagnostics/cases.jsonc"

# Explain proven return-source mismatches and preserve aliases, local escapes and executable repairs.
.PHONY: test-native-return-source-diagnostics
NATIVE_CLI_WORK += test-native-return-source-diagnostics
test-native-return-source-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/return-source-diagnostics/cases.jsonc"

# Explain current local-owner return loans while retaining historical and availability exclusions.
.PHONY: test-native-return-storage-diagnostics
NATIVE_CLI_WORK += test-native-return-storage-diagnostics
test-native-return-storage-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/return-storage-diagnostics/cases.jsonc"

# Explain unsupported cfg placement and retain observable selected/excluded group repairs.
.PHONY: test-native-cfg-placement-diagnostics
NATIVE_CLI_WORK += test-native-cfg-placement-diagnostics
test-native-cfg-placement-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/cfg-placement-diagnostics/cases.jsonc"

# Explain the existing cfg evaluation cap and retain accepted depth/repair native behavior.
.PHONY: test-native-cfg-depth-diagnostics
NATIVE_CLI_WORK += test-native-cfg-depth-diagnostics
test-native-cfg-depth-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/cfg-depth-diagnostics/cases.jsonc"

.PHONY: test-native-format-graph-diagnostics
NATIVE_CLI_WORK += test-native-format-graph-diagnostics
test-native-format-graph-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/format-graph-diagnostics/cases.jsonc"

.PHONY: test-native-iteration-array-name-diagnostics
NATIVE_CLI_WORK += test-native-iteration-array-name-diagnostics
test-native-iteration-array-name-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/iteration-array-names/cases.jsonc"

.PHONY: test-native-iteration-range-name-diagnostics
NATIVE_CLI_WORK += test-native-iteration-range-name-diagnostics
test-native-iteration-range-name-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/iteration-range-names/cases.jsonc"

.PHONY: test-native-match-case-pattern-diagnostics
NATIVE_CLI_WORK += test-native-match-case-pattern-diagnostics
test-native-match-case-pattern-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/match-case-patterns/cases.jsonc"

.PHONY: test-native-optional-result-type-diagnostics
NATIVE_CLI_WORK += test-native-optional-result-type-diagnostics
test-native-optional-result-type-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/optional-result-types/cases.jsonc"

.PHONY: test-native-conversion-result-type-diagnostics
NATIVE_CLI_WORK += test-native-conversion-result-type-diagnostics
test-native-conversion-result-type-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/conversion-result-types/cases.jsonc"

.PHONY: test-native-immutable-fixed-range-borrow-diagnostics
NATIVE_CLI_WORK += test-native-immutable-fixed-range-borrow-diagnostics
test-native-immutable-fixed-range-borrow-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/immutable-fixed-range-borrows/cases.jsonc"

.PHONY: test-native-immutable-fixed-borrow-diagnostics
NATIVE_CLI_WORK += test-native-immutable-fixed-borrow-diagnostics
test-native-immutable-fixed-borrow-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/immutable-fixed-borrows/cases.jsonc"

.PHONY: test-native-fixed-range-view-diagnostics
NATIVE_CLI_WORK += test-native-fixed-range-view-diagnostics
test-native-fixed-range-view-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fixed-range-views/cases.jsonc"

.PHONY: test-native-borrow-place-diagnostics
NATIVE_CLI_WORK += test-native-borrow-place-diagnostics
test-native-borrow-place-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/borrow-places/cases.jsonc"

.PHONY: test-native-array-initializer-count-diagnostics
NATIVE_CLI_WORK += test-native-array-initializer-count-diagnostics
test-native-array-initializer-count-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/array-initializer-counts/cases.jsonc"

.PHONY: test-native-static-array-element-type-diagnostics
NATIVE_CLI_WORK += test-native-static-array-element-type-diagnostics
test-native-static-array-element-type-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/static-array-element-types/cases.jsonc"

.PHONY: test-native-array-load-type-diagnostics
NATIVE_CLI_WORK += test-native-array-load-type-diagnostics
test-native-array-load-type-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/array-load-types/cases.jsonc"

.PHONY: test-native-array-length-type-diagnostics
NATIVE_CLI_WORK += test-native-array-length-type-diagnostics
test-native-array-length-type-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/array-length-types/cases.jsonc"

.PHONY: test-native-field-read-type-diagnostics
NATIVE_CLI_WORK += test-native-field-read-type-diagnostics
test-native-field-read-type-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/field-read-types/cases.jsonc"

.PHONY: test-native-library-paths
NATIVE_CLI_WORK += test-native-library-paths
test-native-library-paths: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/library-paths/cases.jsonc"

.PHONY: test-native-generic-constant-type-diagnostics
NATIVE_CLI_WORK += test-native-generic-constant-type-diagnostics
test-native-generic-constant-type-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/generic-constant-types/cases.jsonc"

.PHONY: test-native-array-borrow-element-type-diagnostics
NATIVE_CLI_WORK += test-native-array-borrow-element-type-diagnostics
test-native-array-borrow-element-type-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/array-borrow-elements/cases.jsonc"

.PHONY: test-native-immutable-array-binding-diagnostics
NATIVE_CLI_WORK += test-native-immutable-array-binding-diagnostics
test-native-immutable-array-binding-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/immutable-array-bindings/cases.jsonc"

.PHONY: test-native-owner-value-form-diagnostics
NATIVE_CLI_WORK += test-native-owner-value-form-diagnostics
test-native-owner-value-form-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/owner-value-forms/cases.jsonc"

.PHONY: test-native-owner-copy-diagnostics
NATIVE_CLI_WORK += test-native-owner-copy-diagnostics
test-native-owner-copy-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/owner-copies/cases.jsonc"

.PHONY: test-native-binding-name-syntax-diagnostics
NATIVE_CLI_WORK += test-native-binding-name-syntax-diagnostics
test-native-binding-name-syntax-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/binding-name-syntax/cases.jsonc"

.PHONY: test-native-match-payload-binding-name-diagnostics
NATIVE_CLI_WORK += test-native-match-payload-binding-name-diagnostics
test-native-match-payload-binding-name-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/payload-binding-names/cases.jsonc"

.PHONY: test-native-match-case-result-count-diagnostics
NATIVE_CLI_WORK += test-native-match-case-result-count-diagnostics
test-native-match-case-result-count-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/match-case-result-counts/cases.jsonc"

.PHONY: test-native-match-case-result-diagnostics
NATIVE_CLI_WORK += test-native-match-case-result-diagnostics
test-native-match-case-result-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/match-case-results/cases.jsonc"

.PHONY: test-native-match-case-form-diagnostics
NATIVE_CLI_WORK += test-native-match-case-form-diagnostics
test-native-match-case-form-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/match-case-forms/cases.jsonc"

.PHONY: test-native-loop-trailing-operand-diagnostics
NATIVE_CLI_WORK += test-native-loop-trailing-operand-diagnostics
test-native-loop-trailing-operand-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/loop-trailing-operands/cases.jsonc"

.PHONY: test-native-if-arm-form-diagnostics
NATIVE_CLI_WORK += test-native-if-arm-form-diagnostics
test-native-if-arm-form-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/if-arm-forms/cases.jsonc"

.PHONY: test-native-control-first-operand-diagnostics
NATIVE_CLI_WORK += test-native-control-first-operand-diagnostics
test-native-control-first-operand-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/control-first-operands/cases.jsonc"

.PHONY: test-native-assignment-shape-diagnostics
NATIVE_CLI_WORK += test-native-assignment-shape-diagnostics
test-native-assignment-shape-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/assignment-shapes/cases.jsonc"

.PHONY: test-native-assignment-value-required-diagnostics
NATIVE_CLI_WORK += test-native-assignment-value-required-diagnostics
test-native-assignment-value-required-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/assignment-value-required/cases.jsonc"

.PHONY: test-native-local-initializer-value-count-diagnostics
NATIVE_CLI_WORK += test-native-local-initializer-value-count-diagnostics
test-native-local-initializer-value-count-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/local-initializer-counts/cases.jsonc"

.PHONY: test-native-local-initializer-required-diagnostics
NATIVE_CLI_WORK += test-native-local-initializer-required-diagnostics
test-native-local-initializer-required-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/local-initializer-required/cases.jsonc"

.PHONY: test-native-binding-name-required-diagnostics
NATIVE_CLI_WORK += test-native-binding-name-required-diagnostics
test-native-binding-name-required-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/binding-name-required/cases.jsonc"

.PHONY: test-native-iteration-binding-diagnostics
NATIVE_CLI_WORK += test-native-iteration-binding-diagnostics
test-native-iteration-binding-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/iteration-bindings/cases.jsonc"

.PHONY: test-native-loop-body-diagnostics
NATIVE_CLI_WORK += test-native-loop-body-diagnostics
test-native-loop-body-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/loop-bodies/cases.jsonc"

.PHONY: test-native-loop-exit-arity-diagnostics
NATIVE_CLI_WORK += test-native-loop-exit-arity-diagnostics
test-native-loop-exit-arity-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/loop-exit-operands/cases.jsonc"

.PHONY: test-native-loop-exit-diagnostics
NATIVE_CLI_WORK += test-native-loop-exit-diagnostics
test-native-loop-exit-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/loop-exits/cases.jsonc"

.PHONY: test-native-value-if-arm-diagnostics
NATIVE_CLI_WORK += test-native-value-if-arm-diagnostics
test-native-value-if-arm-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/value-if-arms/cases.jsonc"

.PHONY: test-native-value-if-else-diagnostics
NATIVE_CLI_WORK += test-native-value-if-else-diagnostics
test-native-value-if-else-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/value-if-else/cases.jsonc"

.PHONY: test-native-module-declaration-diagnostics
NATIVE_CLI_WORK += test-native-module-declaration-diagnostics
test-native-module-declaration-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/module-declarations/cases.jsonc"

.PHONY: test-native-metadata-owner-diagnostics
NATIVE_CLI_WORK += test-native-metadata-owner-diagnostics
test-native-metadata-owner-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/metadata-owners/cases.jsonc"

.PHONY: test-native-metadata-name-diagnostics
NATIVE_CLI_WORK += test-native-metadata-name-diagnostics
test-native-metadata-name-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/metadata-names/cases.jsonc"

.PHONY: test-native-character-byte-spelling-diagnostics
NATIVE_CLI_WORK += test-native-character-byte-spelling-diagnostics
test-native-character-byte-spelling-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/character-byte-spellings/cases.jsonc"

.PHONY: test-native-floating-literal-spelling-diagnostics
NATIVE_CLI_WORK += test-native-floating-literal-spelling-diagnostics
test-native-floating-literal-spelling-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/floating-literal-spellings/cases.jsonc"

.PHONY: test-native-numeric-literal-value-diagnostics
NATIVE_CLI_WORK += test-native-numeric-literal-value-diagnostics
test-native-numeric-literal-value-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/numeric-literal-values/cases.jsonc"

.PHONY: test-native-boolean-literal-value-diagnostics
NATIVE_CLI_WORK += test-native-boolean-literal-value-diagnostics
test-native-boolean-literal-value-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/boolean-literal-values/cases.jsonc"

.PHONY: test-native-literal-value-arity-diagnostics
NATIVE_CLI_WORK += test-native-literal-value-arity-diagnostics
test-native-literal-value-arity-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/literal-values/cases.jsonc"

.PHONY: test-native-local-string-initializer-diagnostics
NATIVE_CLI_WORK += test-native-local-string-initializer-diagnostics
test-native-local-string-initializer-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/local-strings/cases.jsonc"

.PHONY: test-native-continue-value-diagnostics
NATIVE_CLI_WORK += test-native-continue-value-diagnostics
test-native-continue-value-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/continue-values/cases.jsonc"

.PHONY: test-native-integer-pattern-type-diagnostics
NATIVE_CLI_WORK += test-native-integer-pattern-type-diagnostics
test-native-integer-pattern-type-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/integer-pattern-types/cases.jsonc"

# Preserve the original Character-pattern rejection through both public diagnostic renderers.
.PHONY: test-native-character-pattern-diagnostics
NATIVE_CLI_WORK += test-native-character-pattern-diagnostics
test-native-character-pattern-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/character-patterns/cases.jsonc"

# Retain the explicit iteration source-form cause through check and format without changing iteration rules.
.PHONY: test-native-iteration-source-diagnostics
NATIVE_CLI_WORK += test-native-iteration-source-diagnostics
test-native-iteration-source-diagnostics: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/iteration-source/diagnostics.jsonc"

.PHONY: test-native-position-format
NATIVE_CLI_WORK += test-native-position-format
test-native-position-format: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/native-position/format.jsonc"

# Preserve native-pointer null syntax through complete semantic formatting and rechecking.
.PHONY: test-native-scoped-pointer-format
NATIVE_CLI_WORK += test-native-scoped-pointer-format
test-native-scoped-pointer-format: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/scoped-native-pointer/format.jsonc"

test-native-fmt-line-width: $(TEST_COMPILER) $(SOURCE_SCAN)
	$(PYTHON) tests/stage-2/check_streams.py --render-fixtures --render-width "$(SOURCE_SCAN)" "$(NATIVE_CLI_FIXTURES)/fmt/layout/line-width.tsv"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/line-width.jsonc"

# Preserve default call layout and evaluation while keeping metadata opaque.
.PHONY: test-native-fmt-call-layout
test-native-fmt-call-layout: $(TEST_COMPILER) $(SOURCE_SCAN)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/calls.jsonc"

# Preserve default constructor layout and execution.
.PHONY: test-native-fmt-constructor-layout
test-native-fmt-constructor-layout: $(TEST_COMPILER) $(SOURCE_SCAN)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/constructors.jsonc"

# Verify compact type spelling and parsed type identity independently of other layout rules.
.PHONY: test-native-fmt-compact-types
test-native-fmt-compact-types: $(TEST_COMPILER) $(SOURCE_SCAN)
	$(PYTHON) tests/stage-2/check_streams.py --render-rewrites --render-compact-types "$(SOURCE_SCAN)" "$(NATIVE_CLI_FIXTURES)/fmt/layout/compact-types.tsv"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/compact-types.jsonc"

# Verify the default baseline and explicit rule/profile precedence through the installed command.
.PHONY: test-native-fmt-defaults
test-native-fmt-defaults: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/defaults.jsonc"

# Exercise independently selected metadata layout without changing the established formatter fixtures.
.PHONY: test-native-fmt-metadata-lines
test-native-fmt-metadata-lines: $(TEST_COMPILER) $(SOURCE_SCAN)
	$(PYTHON) tests/stage-2/check_streams.py --render-fixtures --render-metadata-lines "$(SOURCE_SCAN)" "$(NATIVE_CLI_FIXTURES)/fmt/layout/metadata.tsv"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/metadata.jsonc"

# Keep import grouping and its interaction with metadata layout independently observable.
.PHONY: test-native-fmt-group-uses
test-native-fmt-group-uses: $(TEST_COMPILER) $(SOURCE_SCAN)
	$(PYTHON) tests/stage-2/check_streams.py --render-fixtures --render-group-uses "$(SOURCE_SCAN)" "$(NATIVE_CLI_FIXTURES)/fmt/layout/uses.tsv"
	$(PYTHON) tests/stage-2/check_streams.py --render-fixtures --render-layout "$(SOURCE_SCAN)" "$(NATIVE_CLI_FIXTURES)/fmt/layout/combined.tsv"
	$(PYTHON) tests/stage-2/check_streams.py --render-fixtures --render-metadata-lines "$(SOURCE_SCAN)" "$(NATIVE_CLI_FIXTURES)/fmt/layout/metadata-uses.tsv"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/uses.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/bridge-uses.jsonc"

# Exercise function fields without changing nested body or parameter layout.
.PHONY: test-native-fmt-function-lines
test-native-fmt-function-lines: $(TEST_COMPILER) $(SOURCE_SCAN)
	$(PYTHON) tests/stage-2/check_streams.py --render-fixtures --render-function-lines "$(SOURCE_SCAN)" "$(NATIVE_CLI_FIXTURES)/fmt/layout/functions.tsv"
	$(PYTHON) tests/stage-2/check_streams.py --render-fixtures --render-function-layout "$(SOURCE_SCAN)" "$(NATIVE_CLI_FIXTURES)/fmt/layout/function-combined.tsv"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/functions.jsonc"

# Exercise function and loop body contents independently of their containing forms.
.PHONY: test-native-fmt-body-lines
test-native-fmt-body-lines: $(TEST_COMPILER) $(SOURCE_SCAN)
	$(PYTHON) tests/stage-2/check_streams.py --render-fixtures --render-body-lines "$(SOURCE_SCAN)" "$(NATIVE_CLI_FIXTURES)/fmt/layout/bodies.tsv"
	$(PYTHON) tests/stage-2/check_streams.py --render-fixtures --render-body-layout "$(SOURCE_SCAN)" "$(NATIVE_CLI_FIXTURES)/fmt/layout/body-combined.tsv"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/bodies.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/body-followers.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/module-body.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/bridge-body.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/branch-bodies.jsonc"

# Exercise struct sections and individual fields without changing their order or type spelling.
.PHONY: test-native-fmt-struct-lines
test-native-fmt-struct-lines: $(TEST_COMPILER) $(SOURCE_SCAN)
	$(PYTHON) tests/stage-2/check_streams.py --render-fixtures --render-struct-lines "$(SOURCE_SCAN)" "$(NATIVE_CLI_FIXTURES)/fmt/layout/structs.tsv"
	$(PYTHON) tests/stage-2/check_streams.py --render-fixtures --render-struct-layout "$(SOURCE_SCAN)" "$(NATIVE_CLI_FIXTURES)/fmt/layout/struct-combined.tsv"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/structs.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/struct-boundaries.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/enums.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/traits.jsonc"

# Let Make schedule the complete numeric families through its existing jobserver.
test-native-numeric: $(NATIVE_NUMERIC_TESTS)

test-native-numeric-sites: $(NUMERIC_SITE_CHECK)
	"$(NUMERIC_SITE_CHECK)"

test-native-half:
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/half/check.py" "$(TEST_COMPILER)"

test-native-quad:
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/quad/check.py" "$(TEST_COMPILER)"

test-native-int128:
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/int128/check.py" "$(TEST_COMPILER)"

test-native-int256:
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/int256/check.py" "$(TEST_COMPILER)" runtime/probes/wide_integer.c stage-2/driver/bundled.wove

# Exercise per-entry maps, profile selection and protected multi-entry publication.
test-native-entries: $(EMISSION_FACTS)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/library/check.py" "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/entries/cases.jsonc" "$(EMISSION_FACTS)"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/library/check.py" "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/entries/environment.jsonc" "$(EMISSION_FACTS)"

# Schedule installed-library cases independently from the numbered checks that need the source scanner.
test-native-library: test-native-library-cases test-native-library-units

test-native-library-cases: $(EMISSION_FACTS)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/library/check.py" "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/library/cases.jsonc" "$(EMISSION_FACTS)"

test-native-library-units: $(SOURCE_SCAN) $(NAMING_FACTS)
	$(PYTHON) tests/stage-2/check_library_units.py "$(SOURCE_SCAN)" "$(TEST_COMPILER)" "$(NAMING_FACTS)" tests/stage-2/numbered_units/library.jsonc

test-native-emission:
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/emission/check.py" "$(BOOTSTRAP_COMPILER)" "$(NATIVE_COMPILER)" "$(NATIVE_CLI_FIXTURES)/emission/cases.tsv"

# Verify place assignment cleanup, authored reference spans and formatter stability.
.PHONY: test-native-place-set-contracts
test-native-place-set-contracts: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS=$(call shell_quote,$(CFLAGS)) \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/place-set/tracked.tsv" "$(STAGE2)/place-set-ledgers"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/inspect/check.py" "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/place-set/inspect.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/place-set/fmt.jsonc"

# Verify direct owned-field stores retain original storage, cleanup and checked identities.
.PHONY: test-native-owned-field-store-contracts
test-native-owned-field-store-contracts: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS=$(call shell_quote,$(CFLAGS)) \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/owned-array-field-stores/tracked.tsv" "$(STAGE2)/owned-field-store-ledgers"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/inspect/check.py" "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/owned-array-field-stores/inspect.jsonc"

# Verify computed receivers retain exactly-once calls, ownership transfer and normal or early cleanup.
.PHONY: test-native-expression-receiver-contracts
test-native-expression-receiver-contracts: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS=$(call shell_quote,$(CFLAGS)) \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/expression-receiver/tracked.tsv" "$(STAGE2)/expression-receiver-ledgers"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/inspect/check.py" "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/expression-receiver/inspect.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/expression-receiver/fmt.jsonc"

# Check unary result-head normalization, canonical IR and exact malformed-suffix boundaries.
.PHONY: test-native-head-chains
NATIVE_CLI_WORK += test-native-head-chains
test-native-head-chains: $(TEST_COMPILER) $(STAGE2)/source/expression-receivers
	"$(STAGE2)/source/expression-receivers"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/head-chains/cases.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/head-chains/format.jsonc"

# Verify flat scalar normalization, exact capacity and production runtime behavior.
.PHONY: test-native-variadic-operations
NATIVE_CLI_WORK += test-native-variadic-operations
test-native-variadic-operations: $(TEST_COMPILER) $(STAGE2)/source/expression-receivers
	"$(STAGE2)/source/expression-receivers"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/variadic/cases.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/variadic/format.jsonc"

# Verify inferred operation typing, ordered evaluation, diagnostics and exact formatter IR output.
.PHONY: test-native-inferred-operations
NATIVE_CLI_WORK += test-native-inferred-operations
# Check marked predicates, rejected legacy spellings and canonical serialization through the ordinary compiler.
.PHONY: test-native-boolean-operators
NATIVE_CLI_WORK += test-native-boolean-operators
test-native-boolean-operators: $(TEST_COMPILER) $(STAGE2)/boolean-operators/heads
	"$(STAGE2)/boolean-operators/heads"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/boolean-operators/cases.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/boolean-operators/retired.jsonc"

$(STAGE2)/boolean-operators/heads: tests/stage-2/boolean_operators.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	$(call shell_quote,$(TEST_COMPILER)) build "$<" --jobs 1 --clear-cflags --cflag=-std=c11 --cflag=-O2 -o "$@"

test-native-inferred-operations: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/inferred-operations/cases.jsonc"

# Verify optional field cleanup through public C emission and independent allocation ledgers.
.PHONY: test-native-optional-array-fields-ledgers
test-native-optional-array-fields-ledgers: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS=$(call shell_quote,$(CFLAGS)) \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/optional-array-fields/tracked.tsv" "$(STAGE2)/optional-fields-ledgers"

# Verify by-value record option cleanup through the existing public C emission and allocator transport.
.PHONY: test-native-record-options-ledgers
test-native-record-options-ledgers: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS=$(call shell_quote,$(CFLAGS)) \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/record-options/tracked.tsv" "$(STAGE2)/record-option-ledgers"

# Compare binding and mutable-field appends through the same independent growth and cleanup ledgers.
.PHONY: test-native-record-push-ledgers
test-native-record-push-ledgers: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS=$(call shell_quote,$(CFLAGS)) \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(OWNERSHIP_TESTS)/record_push/native.tsv" "$(STAGE2)/record-push-ledgers"

# Verify ordinary byte-owner parameters transfer original storage and drop remaining callee owners once.
.PHONY: test-native-byte-parameter-ledgers
test-native-byte-parameter-ledgers: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS=$(call shell_quote,$(CFLAGS)) \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(OWNERSHIP_TESTS)/byte_parameter/native.tsv" "$(STAGE2)/byte-parameter-ledgers"

# Verify bracket spellings preserve nested owner transfer and reverse cleanup order.
.PHONY: test-native-array-syntax-ledgers
test-native-array-syntax-ledgers: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS=$(call shell_quote,$(CFLAGS)) \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/array-syntax/tracked.tsv" "$(STAGE2)/array-syntax-ledgers"

# Check scalar and nested enum array payload cleanup through the existing ownership transport.
.PHONY: test-native-enum-array-payloads-ledgers
test-native-enum-array-payloads-ledgers: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS=$(call shell_quote,$(CFLAGS)) \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"tests/stage-2/owning_enums/tracked.tsv" "$(STAGE2)/enum-array-payload-ledgers"

# Check owning enum storage against exact allocator ledgers through the existing public emission transport.
.PHONY: test-native-owning-enum-storage-ledgers
NATIVE_INTEROP_WORK += test-native-owning-enum-storage-ledgers
test-native-owning-enum-storage-ledgers: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS='-O3 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer' \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/owning-enum-storage/tracked.tsv" "$(STAGE2)/owning-enum-storage-ledgers"

# Check transparent group selection, scope, source spans, formatter spacing and exact owner cleanup.
.PHONY: test-native-groups test-native-group-ledgers
NATIVE_CLI_WORK += test-native-groups test-native-group-ledgers
test-native-groups: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/groups/cases.jsonc"

test-native-group-ledgers: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS='-O3 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer' \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"tests/stage-1/groups/native.tsv" "$(STAGE2)/group-ledgers"
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS='-O3 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer' \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/groups/tracked.tsv" "$(STAGE2)/group-control-ledgers"

# Check current owning-enum construction and containment through the existing exact allocation ledger.
.PHONY: test-native-owning-enum-provenance-ledgers
NATIVE_INTEROP_WORK += test-native-owning-enum-provenance-ledgers
test-native-owning-enum-provenance-ledgers: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS='-O3 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer' \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/owning-enum-provenance/tracked.tsv" "$(STAGE2)/owning-enum-provenance-ledgers"

# Check exact recursive cleanup of concretely substituted generic owner fields.
.PHONY: test-native-generic-owned-fields-ledgers
NATIVE_CLI_WORK += test-native-generic-owned-fields-ledgers
test-native-generic-owned-fields-ledgers: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS='-O3 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer' \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/generic-owned-fields/tracked.tsv" "$(STAGE2)/generic-owned-fields-ledgers"

# Preserve independent borrowed backing and exact cleanup after whole readonly-capture owner moves.
.PHONY: test-native-shared-capture-owner-ledgers
NATIVE_CLI_WORK += test-native-shared-capture-owner-ledgers
test-native-shared-capture-owner-ledgers: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS='-O3 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer' \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/shared-capture-owner-moves/tracked.tsv" "$(STAGE2)/shared-capture-owner-ledgers"

# Check selected readonly field/whole-value results against their original backing and exact cleanup.
.PHONY: test-native-readonly-element-result-ledgers
NATIVE_CLI_WORK += test-native-readonly-element-result-ledgers
test-native-readonly-element-result-ledgers: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS='-O3 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer' \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/readonly-element-results/tracked.tsv" "$(STAGE2)/readonly-element-result-ledgers"

# Check retained-content closure separately from runtime storage and exact allocator cleanup.
.PHONY: test-native-retained-array-fields
NATIVE_CLI_WORK += test-native-retained-array-fields
test-native-retained-array-fields: $(TEST_COMPILER) $(STAGE2)/retention/closure
	@status=0; "$(STAGE2)/retention/closure" || status=$$?; test "$$status" -eq 42
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS='-O3 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer' \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/retained-array-fields/tracked.tsv" "$(STAGE2)/retained-array-fields-ledgers"

$(STAGE2)/retention/closure: tests/stage-2/retention/closure.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-std=c11 --cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Keep exact partial-field transfer cleanup separate from representation-domain controls.
.PHONY: test-native-partial-owner-fields
test-native-partial-owner-fields: $(TEST_COMPILER) $(STAGE2)/provenance/partial-record
	@status=0; "$(STAGE2)/provenance/partial-record" || status=$$?; test "$$status" -eq 42
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS='-O3 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer' \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/partial-owner-fields/tracked.tsv" "$(STAGE2)/partial-owner-fields-ledgers"
NATIVE_CLI_WORK += test-native-partial-owner-fields

# Verify whole readonly cleanup-owner replacement transfers and original backing destruction rules.
.PHONY: test-native-readonly-owner-replacement
NATIVE_CLI_WORK += test-native-readonly-owner-replacement
test-native-readonly-owner-replacement: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS='-O3 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer' \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/readonly-owner-replacement/tracked.tsv" "$(STAGE2)/readonly-owner-replacement-ledgers"

# Check dependent generic field cleanup and authored field/type identity with the normal final compiler.
.PHONY: test-native-dependent-generic-fields
NATIVE_CLI_WORK += test-native-dependent-generic-fields
test-native-dependent-generic-fields: $(TEST_COMPILER) $(STAGE2)/generics/field-frontier
	@status=0; "$(STAGE2)/generics/field-frontier" || status=$$?; test "$$status" -eq 42
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS='-O3 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer' \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/dependent-generic-fields/tracked.tsv" "$(STAGE2)/dependent-generic-fields-ledgers"
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/dependent-generic-fields/inspect.jsonc"

$(STAGE2)/generics/field-frontier: tests/stage-2/generics/field_frontier.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) $(FIELD_FRONTIER_INPUTS) Makefile
	$(call build_unit_program)

# Check colon type constructors through the shared semantic tree and public inspection contract.
.PHONY: test-native-type-receiver-colon
NATIVE_CLI_WORK += test-native-type-receiver-colon
test-native-type-receiver-colon: $(TEST_COMPILER) $(STAGE2)/source/type-receivers
	@status=0; "$(STAGE2)/source/type-receivers" || status=$$?; test "$$status" -eq 42
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/type-receiver-colon/inspect.jsonc"

$(STAGE2)/source/type-receivers: tests/stage-2/type_receivers/structure.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) $(TYPE_RECEIVER_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Check that generic shared descriptors preserve their backing without taking ownership of it.
.PHONY: test-native-generic-shared-fields-ledgers
NATIVE_CLI_WORK += test-native-generic-shared-fields-ledgers
test-native-generic-shared-fields-ledgers: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS='-O3 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer' \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/generic-shared-fields/tracked.tsv" "$(STAGE2)/generic-shared-fields-ledgers"

# Check that copied scoped call results retain their original backing without acquiring ownership.
.PHONY: test-native-scoped-result-storage-ledgers
NATIVE_CLI_WORK += test-native-scoped-result-storage-ledgers
test-native-scoped-result-storage-ledgers: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS='-O3 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer' \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/scoped-result-storage/tracked.tsv" "$(STAGE2)/scoped-result-storage-ledgers"

# Check scoped copy returns through public native, inspection, backing and complete-shape boundaries.
.PHONY: test-native-scoped-copy-returns
NATIVE_CLI_WORK += test-native-scoped-copy-returns
test-native-scoped-copy-returns: $(TEST_COMPILER) $(STAGE2)/provenance/returns
	@status=0; "$(STAGE2)/provenance/returns" || status=$$?; test "$$status" -eq 42
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS='-O3 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer' \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/scoped-copy-returns/tracked.tsv" "$(STAGE2)/scoped-copy-returns-ledgers"
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/scoped-copy-returns/inspect.jsonc"

$(STAGE2)/provenance/returns: tests/stage-2/provenance_sets/returns.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) $(RETURN_PROVENANCE_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Check that inline scoped call elements preserve ordered captures and exact backing cleanup.
.PHONY: test-native-inline-scoped-elements-ledgers
NATIVE_CLI_WORK += test-native-inline-scoped-elements-ledgers
test-native-inline-scoped-elements-ledgers: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS='-O3 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer' \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/inline-scoped-elements/tracked.tsv" "$(STAGE2)/inline-scoped-elements-ledgers"

# None options and consuming direct helpers allocate no payload or placeholder storage.
.PHONY: test-native-optional-exclusive-ledgers
NATIVE_CLI_WORK += test-native-optional-exclusive-ledgers
test-native-optional-exclusive-ledgers: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS='-O3 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer' \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/optional-views/tracked.tsv" "$(STAGE2)/optional-exclusive-ledgers"

# Check optional aggregate storage against exact allocation identities and destruction order.
.PHONY: test-native-optional-storage-ledgers
test-native-optional-storage-ledgers: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS='-O3 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer' \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/optional-storage/tracked.tsv" "$(STAGE2)/optional-storage-ledgers"

# Verify copyable enum rows preserve their enclosing owner through removal and return.
.PHONY: test-native-enum-fixed-ledgers
test-native-enum-fixed-ledgers: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS=$(call shell_quote,$(CFLAGS)) \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/enum-fixed/tracked.tsv" "$(STAGE2)/enum-fixed-ledgers"

# Verify shared indexed record references keep the original backing and consuming cleanup.
.PHONY: test-native-shared-index-ledgers
test-native-shared-index-ledgers: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS=$(call shell_quote,$(CFLAGS)) \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/shared-index-references/tracked.tsv" "$(STAGE2)/shared-index-ledgers"

# Verify indexed field loans preserve original byte backing and recursive parent/child cleanup.
.PHONY: test-native-indexed-field-ledgers
test-native-indexed-field-ledgers: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS=$(call shell_quote,$(CFLAGS)) \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/indexed-field-loans/tracked.tsv" "$(STAGE2)/indexed-field-ledgers"

# Verify named shared record references preserve their owner's backing and exact cleanup.
.PHONY: test-native-named-record-ledgers
test-native-named-record-ledgers: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS=$(call shell_quote,$(CFLAGS)) \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/named-record-loans/tracked.tsv" "$(STAGE2)/named-record-ledgers"

# Verify nonowning nested payloads preserve their backing and reverse owner cleanup.
.PHONY: test-native-aggregate-provenance-ledgers
test-native-aggregate-provenance-ledgers: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS='-O3 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer' \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/aggregate-provenance/tracked.tsv" "$(STAGE2)/aggregate-provenance-ledgers"

test-native-macro-modes:
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/check_macro_modes.py" "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/macro-modes.tsv" --value emission_facts "$(abspath $(EMISSION_FACTS))"

test-native-fcntl-optional:
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/fcntl/check_optional.py" "$(TEST_COMPILER)"

# Real loader-owned images expose lexical cleanup without replacing native loader calls.
test-native-loader-paths:
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/dlfcn/cleanup.jsonc"

test-native-limits:
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/limits/check.py" "$(TEST_COMPILER)" runtime

# Keep the public header targets while Make schedules their complete context groups.
define native_header_prerequisites
test-native-$(1): $(addprefix test-native-header/$(1)/,$(NATIVE_HEADER_SHARDS)) $(NATIVE_HEADER_EXTRA_$(1))
$(addprefix test-native-header/$(1)/,$(NATIVE_HEADER_SHARDS)): $(wildcard $(NATIVE_CLI_FIXTURES)/$(1)/ldlibs.tsv)
endef
$(foreach group,$(NATIVE_HEADER_GROUPS),$(eval $(call native_header_prerequisites,$(group))))

# Native temporary creators run only inside this checkout's private build staging.
test-native-temporary-paths $(addprefix test-native-header/temporary-paths/,$(NATIVE_HEADER_SHARDS)): export TMPDIR := $(abspath $(BUILD_DIR))

# Read the fixture directory from a header/shard target stem.
native_header_group = $(word 1,$(subst /, ,$(1)))
# Read the selected shard index from the same stem.
native_header_index = $(word 2,$(subst /, ,$(1)))
# Preserve the registered IR-only or executable validation mode.
native_header_mode = $(if $(filter $(1),$(NATIVE_HEADER_IR_GROUPS)),ir,run)

$(NATIVE_HEADER_TARGETS): test-native-header/%:
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/check_native_header.py" "$(TEST_COMPILER)" runtime "$(NATIVE_CLI_FIXTURES)/$(call native_header_group,$*)" \
		$(call native_header_mode,$(call native_header_group,$*)) $(call native_header_index,$*) $(NATIVE_HEADER_SHARD_COUNT)

# Check the nullable timestamp allowance without depending on wall-clock scheduling.
.PHONY: test-native-utime-oracle

# Preserve actual SDK deployment diagnostics for the ordinary spawn extension spellings.
.PHONY: test-native-spawn-deployment
test-native-spawn-deployment: $(TEST_COMPILER)
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) "$(NATIVE_CLI_FIXTURES)/spawn/deployment.py" "$(TEST_COMPILER)" runtime "$(NATIVE_CLI_FIXTURES)/spawn"
test-native-utime-oracle: $(STAGE2)/utime/oracle
	"$<" "$<.target"

$(STAGE2)/utime/oracle: $(NATIVE_CLI_FIXTURES)/utime/oracle.c $(NATIVE_CLI_FIXTURES)/utime/oracle.h
	mkdir -p "$(@D)"
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) -Wall -Wextra -Wpedantic -Werror "$<" -o "$@"

# Use the host catalog format when its standard generator is installed.
.PHONY: test-native-catalog
test-native-catalog: $(TEST_COMPILER)
	@if command -v gencat >/dev/null 2>&1; then \
		set -e; mkdir -p "$(STAGE2)/catalog"; \
		CLANG='$(CLANG)' "$(TEST_COMPILER)" build "$(NATIVE_CLI_FIXTURES)/nl_types/messages.wove" -o "$(STAGE2)/catalog/messages" --cflag=-D_XOPEN_SOURCE=700; \
		cd "$(STAGE2)/catalog"; \
		printf '%s\n' '$$set 1' '1 A' > messages.msg; gencat messages.cat messages.msg; \
		status=0; ./messages || status=$$?; test "$$status" -eq 42; \
	else echo 'gencat unavailable, skipping catalog message lookup'; fi

# Exercise the original nonterminated, maximum-count NOSUB call without ASan's regexec interceptor.
.PHONY: test-native-regex-startend-oracle
test-native-regex-startend-oracle: $(STAGE2)/regex/native-startend
	@status=0; "$<" || status=$$?; case $$status in \
		42) echo 'regex native STARTEND/NOSUB maximum-count control passed' ;; \
		77) echo 'regex native REG_STARTEND unavailable; control not executed' ;; \
		*) echo "regex native STARTEND control failed: $$status" >&2; exit 1 ;; \
	esac

$(STAGE2)/regex/native-startend: $(NATIVE_CLI_FIXTURES)/regex/native-startend.c
	mkdir -p "$(@D)"
	$(call shell_quote,$(CLANG)) -std=c17 -O3 -Wall -Wextra -Wpedantic -Werror -fsanitize=undefined -fno-sanitize-recover=all -fno-omit-frame-pointer "$<" -o "$@"

# Compare stdlib termination and callback traces in installed subprocesses.
test-native-stdlib-termination:
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/stdlib/termination/verify.py" "$(TEST_COMPILER)"

# Check f80 admission and run the native cases when the selected tool supports extended precision.
test-stage-2-f80: export WOVE_TEST_CLANG = $(CLANG)
test-stage-2-f80: export WOVE_TEST_CFLAGS = $(CFLAGS)
test-stage-2-f80: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/extended/check.py" "$(TEST_COMPILER)"

# Run the Wove transfer fixtures and the host probe for thread API failures.
test-stage-2-workers: export WOVE_TEST_CLANG = $(CLANG)
test-stage-2-workers: export WOVE_TEST_CFLAGS = $(CFLAGS)
test-stage-2-workers: export WOVE_TEST_RUNTIME = $(STAGE1)/runtime.o
test-stage-2-workers: export WOVE_TEST_WORKER_RUNTIME = $(WORKER_RUNTIME)
test-stage-2-workers: $(TEST_COMPILER) $(SOURCE_SCAN) $(NAMING_FACTS) $(STAGE1)/runtime.o $(WORKER_PROBE) $(WORKER_QUEUE_PROBE) $(WORKER_POOL_PROBE) $(WORKER_UNSUPPORTED_PROBE)
	$(PYTHON) tests/stage-2/check_graphs.py "$(SOURCE_SCAN)" tests/stage-2/worker_records/cases.tsv
	WOVE_TEST_RUNTIME="$(WORKER_RUNTIME)" $(PYTHON) tests/stage-2/check_graphs.py "$(SOURCE_SCAN)" tests/stage-2/worker_records/ledger.tsv
	$(PYTHON) tests/stage-2/check_units.py "$(SOURCE_SCAN)" tests/stage-2/numbered_units/workers.jsonc --names "$(NAMING_FACTS)"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/check.py" "$(TEST_COMPILER)" "$(WORKER_FIXTURES)/cases.tsv" $(WORKER_QUERY_VALUES)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/check.py" --host "$(WORKER_PROBE)" "$(WORKER_FIXTURES)/failure.tsv"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/check.py" --host "$(WORKER_QUEUE_PROBE)" "$(WORKER_FIXTURES)/queue-failure.tsv"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/check.py" --host "$(WORKER_POOL_PROBE)" "$(WORKER_FIXTURES)/pool.tsv"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/check.py" --host "$(WORKER_UNSUPPORTED_PROBE)" "$(WORKER_FIXTURES)/unsupported.tsv"

# Exercise the blocking context path through the final public compiler and exact runtime ABI.
.PHONY: test-stage-2-worker-context
test-stage-2-workers: test-stage-2-worker-context
test-stage-2-worker-context: $(TEST_COMPILER) $(STAGE2)/workers/context $(STAGE2)/workers/context-failures $(STAGE2)/workers/context-cancel
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/check.py" "$(TEST_COMPILER)" tests/stage-2/worker_context/cases.tsv
	"$(STAGE2)/workers/context"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/check.py" --host "$(STAGE2)/workers/context-cancel" tests/stage-2/worker_context/cancel.tsv
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/check.py" --host "$(STAGE2)/workers/context-failures" tests/stage-2/worker_context/failures.tsv

# Exercise the library dispatcher alongside the runtime until the built-in map is retired.
test-stage-2-worker-context: test-worker-dispatch
.PHONY: test-worker-dispatch
test-worker-dispatch: $(STAGE2)/workers/dispatch-cancel $(STAGE2)/workers/dispatch-failures
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/check.py" --host "$(STAGE2)/workers/dispatch-cancel" tests/stage-2/worker_context/cancel.tsv
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/check.py" --host "$(STAGE2)/workers/dispatch-failures" tests/stage-2/worker_context/dispatch-failures.tsv

$(STAGE2)/workers/dispatch-cancel $(STAGE2)/workers/dispatch-failures: $(STAGE2)/workers/dispatch-%: tests/stage-2/worker_context/dispatch-%.c worker/pool/wove_pool.h worker/pool/scheduler.h $(RUNTIME_HEADER) Makefile
	mkdir -p "$(@D)"
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) -pthread -I runtime -I worker/pool "$<" -o "$@"

# Observe direct runtime identity, ordering, empty work and actual one-worker reuse.
$(STAGE2)/workers/context-cancel: tests/stage-2/worker_context/cancel.c $(RUNTIME) $(RUNTIME_HEADER) Makefile
	mkdir -p "$(@D)"
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) -pthread -I runtime $(filter-out %.h Makefile,$^) -o "$@"

# Exercise ordinary completion independently of cancellation.
$(STAGE2)/workers/context: tests/stage-2/worker_context/runtime.c $(RUNTIME) $(RUNTIME_HEADER) Makefile
	mkdir -p "$(@D)"
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) -pthread -I runtime $(filter-out %.h Makefile,$^) -o "$@"

# Intercept only runtime allocation and scheduler calls, retaining real worker execution.
$(STAGE2)/workers/context-failures: tests/stage-2/worker_context/failures.c $(WORKER_RUNTIME) $(RUNTIME_HEADER) Makefile
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) -pthread -I runtime $(filter-out %.h Makefile,$^) -o "$@"

# Intercept thread creation and join in the runtime object used by the worker probe.
$(WORKER_RUNTIME): $(RUNTIME) $(RUNTIME_HEADER)
	mkdir -p "$(@D)"
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) -pthread -Dpthread_create=fixture_worker_create \
		-Dpthread_join=fixture_worker_join -Dmalloc=fixture_worker_malloc -Dfree=fixture_worker_free \
		-Dcalloc=fixture_worker_calloc -c "$<" -o "$@"

# The probe can still call the original thread APIs when a case allows them.
$(WORKER_POOL_PROBE): $(WORKER_FIXTURES)/ready.h
$(WORKER_PROBE) $(WORKER_QUEUE_PROBE) $(WORKER_POOL_PROBE): $(STAGE2)/workers/%: $(WORKER_FIXTURES)/%.c $(WORKER_RUNTIME) $(RUNTIME_HEADER)
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) -pthread -I runtime $(filter-out %.h,$^) -o "$@"

# Force only the platform gate off to execute the real non-POSIX pool implementation on the host.
$(WORKER_UNSUPPORTED_PROBE): $(WORKER_FIXTURES)/unsupported.c $(RUNTIME) $(RUNTIME_HEADER) Makefile
	mkdir -p "$(@D)"
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) -pthread -U__unix__ -U__APPLE__ -I runtime $(filter-out %.h Makefile,$^) -o "$@"

.PHONY: test-native-byte-snapshot-failures
test-native-byte-snapshot-failures: $(BYTE_SNAPSHOT_PROBE)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/check.py" --host "$(BYTE_SNAPSHOT_PROBE)" "$(BYTE_SNAPSHOT_FIXTURES)/failure.tsv"

# Fail descriptor or backing allocation after the native call has supplied its stable bytes.
$(SNAPSHOT_PROBE_RUNTIME): $(RUNTIME) $(RUNTIME_HEADER)
	mkdir -p "$(@D)"
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) -Dmalloc=fixture_snapshot_malloc \
		-Dcalloc=fixture_snapshot_calloc -Dfree=fixture_snapshot_free -c "$<" -o "$@"

# Preserve the independent byte allocation oracle through the existing internal emitter fixture.
$(BYTE_SNAPSHOT_PROBE).c: $(BYTE_SNAPSHOT_FIXTURES)/failure.wove $(NATIVE_FIXTURE_TOOLS)
	$(call emit_seed_graph,$(EMIT_NATIVE_FIXTURE) --private-helpers)

$(BYTE_SNAPSHOT_PROBE): $(BYTE_SNAPSHOT_PROBE).c $(SNAPSHOT_PROBE_RUNTIME) $(BYTE_SNAPSHOT_FIXTURES)/failure.c $(BYTE_SNAPSHOT_FIXTURES)/failure.h $(SNAPSHOT_PROBE_SUPPORT)/allocation.c $(SNAPSHOT_PROBE_SUPPORT)/allocation.h
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) -I runtime -I "$(BYTE_SNAPSHOT_FIXTURES)" -I "$(SNAPSHOT_PROBE_SUPPORT)" $(filter-out %.h,$^) -o "$@"

.PHONY: test-native-packed-snapshot-failures
test-native-packed-snapshot-failures: $(PACKED_SNAPSHOT_PROBE)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/check.py" --host "$(PACKED_SNAPSHOT_PROBE)" "$(PACKED_SNAPSHOT_FIXTURES)/failure.tsv"

# Preserve the independent packed allocation oracle through the existing internal emitter fixture.
$(PACKED_SNAPSHOT_PROBE).c: $(PACKED_SNAPSHOT_FIXTURES)/failure.wove $(NATIVE_FIXTURE_TOOLS)
	$(call emit_seed_graph,$(EMIT_NATIVE_FIXTURE) --private-helpers)

$(PACKED_SNAPSHOT_PROBE): $(PACKED_SNAPSHOT_PROBE).c $(SNAPSHOT_PROBE_RUNTIME) $(PACKED_SNAPSHOT_FIXTURES)/failure.c $(PACKED_SNAPSHOT_FIXTURES)/failure.h $(SNAPSHOT_PROBE_SUPPORT)/allocation.c $(SNAPSHOT_PROBE_SUPPORT)/allocation.h
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) -I runtime -I "$(PACKED_SNAPSHOT_FIXTURES)" -I "$(SNAPSHOT_PROBE_SUPPORT)" $(filter-out %.h,$^) -o "$@"

# Check generated metadata and version invalidation in an isolated build.
test-stage-2-version: $(BOOTSTRAP_COMPILER) $(NATIVE_COMPILER) $(FINAL_COMPILER) $(BUILD_VERSION)
	+sh "$(VERSION_FIXTURES)/check.sh" "$(MAKE)" "$(abspath $(BUILD_DIR))" "$(NATIVE_COMPILER)" "$(BUILD_VERSION)" \
		"$(VERSION_FIXTURES)/cases.tsv" "$(PYTHON)" "$(BOOTSTRAP_COMPILER)" "$(FINAL_COMPILER)"

# Retain shared JSON syntax authority in reader and diagnostic storage, closing raw and foreign tags.
.PHONY: test-native-json-syntax-types
test-stage-2-json: test-native-json-syntax-types
test-native-json-syntax-types: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(TEST_COMPILER)" "$(JSON_FIXTURES)/syntax_refusals/cases.jsonc" --value source_root "$(CURDIR)"

# Reject raw or foreign kinds at the compiler descriptor and its real consumer boundaries.
.PHONY: test-native-compiler-kind-types
test-stage-2-config: test-native-compiler-kind-types
test-native-compiler-kind-types: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(TEST_COMPILER)" "$(CONFIG_FIXTURES)/compiler_kind_refusals/cases.jsonc" --value source_root "$(CURDIR)"

# Reject raw or foreign failure causes at both real configuration storage boundaries.
.PHONY: test-native-config-cause-types
test-stage-2-config: test-native-config-cause-types
test-native-config-cause-types: $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(TEST_COMPILER)" "$(CONFIG_FIXTURES)/cause_refusals/cases.jsonc" --value source_root "$(CURDIR)"

# Exercise the project loader with the checked-in config and standalone cases.
test-stage-2-config: $(CONFIG_PROGRAM) $(STAGE2)/config/paths $(STAGE2)/config/compiler_kind $(STAGE2)/config/causes $(STAGE2)/config/library_paths
	$(PYTHON) "$(CONFIG_FIXTURES)/check.py" "$(CONFIG_PROGRAM)" "$(CONFIG_FIXTURES)/cases.tsv"
	"$(STAGE2)/config/paths"
	"$(STAGE2)/config/compiler_kind"
	"$(STAGE2)/config/causes"
	"$(STAGE2)/config/library_paths"

# Preserve neutral and non-authoritative failures through the actual cause carriers.
$(STAGE2)/config/causes: $(CONFIG_FIXTURES)/causes.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) $(CONFIG_FIXTURE_INPUTS) Makefile
	$(call build_unit_program)

# Verify shared requirement storage through all compiler, argv, project and diagnostic consumers.
$(STAGE2)/config/compiler_kind: $(CONFIG_FIXTURES)/compiler_kind.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) $(CONFIG_FIXTURE_INPUTS) Makefile
	$(call build_unit_program)

# Preserve one immutable alias arena and typed lookup outcomes without parsing config per import.
$(STAGE2)/config/library_paths: $(CONFIG_FIXTURES)/library_paths.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) $(CONFIG_FIXTURE_INPUTS) Makefile
	$(call build_unit_program)

# Exercise configured-path expansion against supplied environment snapshots.
$(STAGE2)/config/paths: $(CONFIG_FIXTURES)/paths.wove stage-2/config/paths.wove $(TEST_COMPILER)
	"$(TEST_COMPILER)" build "$<" -o "$@"

# Exercise the shared generated child contract with the ordinary runtime.
test-stage-2-inventory: export WOVE_TEST_CLANG = $(CLANG)
test-stage-2-inventory: export WOVE_TEST_CFLAGS = $(CFLAGS)
test-stage-2-inventory: export WOVE_TEST_RUNTIME = $(STAGE1)/runtime.o
test-stage-2-inventory: $(SOURCE_SCAN) $(STAGE1)/runtime.o $(NAMING_FACTS)
	$(PYTHON) tests/stage-2/check_graphs.py "$(SOURCE_SCAN)" tests/stage-2/test_execution.tsv
	$(PYTHON) tests/stage-2/check_units.py "$(SOURCE_SCAN)" tests/stage-2/numbered_units/test_dispatch.jsonc --names "$(NAMING_FACTS)"

# Check runtime array copy directly with a C fixture.
test-stage-2-array-copy: $(STAGE2)/array-copy-runtime
	"$(STAGE2)/array-copy-runtime"

# Verify stable-slot runtime transfer, captured-input cleanup and nested Wove-owner ledgers.
.PHONY: test-stage-2-array-replace
test-stage-2-array-replace: $(STAGE2)/array-replace-runtime $(TEST_COMPILER)
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(STAGE2)/array-replace-runtime" tests/stage-2/array_replace/cases.jsonc
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS=$(call shell_quote,$(CFLAGS)) \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" \
		"$(NATIVE_CLI_FIXTURES)/array-replace/tracked.tsv" "$(STAGE2)/array-replace-ledgers"

# Run the Wove launcher and interleave unrelated launches during descriptor creation.
test-stage-2-process: export WOVE_TEST_CLANG = $(CLANG)
test-stage-2-process: export WOVE_TEST_CFLAGS = $(CFLAGS)
test-stage-2-process: export WOVE_TEST_RUNTIME = $(STAGE1)/runtime.o
test-stage-2-process: $(SOURCE_SCAN) $(STAGE1)/runtime.o
	$(PYTHON) tests/stage-2/check_graphs.py "$(SOURCE_SCAN)" "$(PROCESS_CASES)" "$(PROCESS_DESCRIPTOR_CASES)" "$(PROCESS_INHERITANCE_CASES)" "$(PROCESS_OUTCOME_CASES)"

# Exercise prepared native jobs without connecting the runner to compiler CLI scheduling.
.PHONY: test-stage-2-object-jobs
test-stage-2-object-jobs: $(STAGE2)/object-jobs
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/check.py" --host "$<" "$(OBJECT_JOB_FIXTURES)/cases.tsv"

$(STAGE2)/object-jobs: $(addprefix $(OBJECT_JOB_FIXTURES)/,main.wove tool.py scenarios.jsonc observe.h inject.h) $(STAGE2)/object-jobs-observe.o $(TEST_COMPILER)
	"$(TEST_COMPILER)" build "$<" $(foreach flag,$(CFLAGS),--cflag=$(call shell_quote,$(flag))) --cflag=-Iworker/pool --cflag=$(call shell_quote,-include$(abspath $(OBJECT_JOB_FIXTURES)/inject.h)) --cflag=$(call shell_quote,-I$(abspath $(OBJECT_JOB_FIXTURES))) --link "$(STAGE2)/object-jobs-observe.o" -o "$@"

# Compile the observer without the pool fault hook so its allocator calls the system malloc.
$(STAGE2)/object-jobs-observe.o: $(OBJECT_JOB_FIXTURES)/observe.c $(OBJECT_JOB_FIXTURES)/observe.h Makefile
	mkdir -p "$(@D)"
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) -pthread -I runtime -c "$<" -o "$@"

# Emit a private scalar foreign unit and build it through the staged object runner.
.PHONY: test-stage-2-foreign-units
test-stage-2-foreign-units: $(SOURCE_SCAN) $(STAGE2)/staged-build
	$(PYTHON) tests/stage-2/check_foreign_units.py "$(abspath $(SOURCE_SCAN))" "$(abspath $(STAGE2)/staged-build)" tests/stage-2/numbered_units/foreign/cases.jsonc

# Exercise object compilation and linking from an already prepared private directory.
.PHONY: test-stage-2-staged-build
test-stage-2-staged-build: $(STAGE2)/staged-build
	$(PYTHON) "$(STAGED_BUILD_FIXTURES)/check.py" "$<" $(call shell_quote,$(CLANG)) "$(STAGED_BUILD_FIXTURES)/cases.jsonc"

$(STAGE2)/staged-build: $(STAGED_BUILD_FIXTURES)/main.wove $(TEST_COMPILER)
	"$(TEST_COMPILER)" build "$<" -o "$@"

# Exercise entry preparation, input inspection, publication and discard through the shared driver.
.PHONY: test-stage-2-prepared-entry
test-stage-2-prepared-entry: export WOVE_TEST_CLANG = $(CLANG)
test-stage-2-prepared-entry: $(STAGE2)/prepared-entry
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/check.py" "$<" "$(PREPARED_ENTRY_FIXTURES)/cases.tsv"

$(STAGE2)/prepared-entry: $(PREPARED_ENTRY_FIXTURES)/main.wove stage-2/driver/prepared/entry.wove $(TEST_COMPILER)
	"$(TEST_COMPILER)" build "$<" --jobs 1 -o "$@"

# Check generated C, archived JSON, and live tool invocation.
test-stage-2-clang: test-stage-2-ast $(AST_LIVE) $(SCALAR_KIND_CHECK)
	"$(SCALAR_KIND_CHECK)"
	sh "$(CLANG_FIXTURES)/check-live.sh" "$(AST_LIVE)" "$(CLANG_FIXTURES)/live.tsv" $(call shell_quote,$(CLANG))

# Keep structured Clang facts and template encoding separate from retired bridge audits.
.PHONY: test-stage-2-ast
test-stage-2-ast: $(AST_PROBE) $(CLANG_TEMPLATE) $(TEST_COMPILER)
	sh "$(AST_FIXTURES)/check.sh" "$(AST_PROBE)" "$(CLANG_TEMPLATE)" "$(CLANG_FIXTURES)/cases.tsv" $(call shell_quote,$(CLANG))
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) tests/support/native/run.py "$(TEST_COMPILER)" "$(AST_FIXTURES)/transport.jsonc"

# Check borrowed descriptor admission and canonical owner identity without constructing a descriptor value.
.PHONY: test-stage-2-borrowed
test-stage-2-borrowed: $(BORROWED_TYPE_CHECK) $(DESCRIPTOR_PROVENANCE_CHECK) $(DESCRIPTOR_FORMAL_CHECK)
	"$(BORROWED_TYPE_CHECK)"
	"$(DESCRIPTOR_PROVENANCE_CHECK)"
	"$(DESCRIPTOR_FORMAL_CHECK)"

# Build the live Clang fixture with its declared probe template embed.
$(AST_LIVE): $(AST_FIXTURES)/live.wove $(TEST_COMPILER) Makefile
	$(call build_unit_program,--cflag=-D_XOPEN_SOURCE=700 --cflag=-D_DARWIN_C_SOURCE --cflag=-D_GNU_SOURCE)

# Check incremental hashes and field framing against independent digest vectors.
.PHONY: test-stage-2-sha
test-stage-2-sha: $(SHA_PROBE)
	$(PYTHON) "$(SHA_FIXTURES)/check.py" "$(SHA_PROBE)" "$(SHA_FIXTURES)"

test-stage-2-blake2b: $(BLAKE2B_PROBE)
	sh "$(BLAKE2B_FIXTURES)/check.sh" "$(BLAKE2B_PROBE)" "$(BLAKE2B_FIXTURES)/cases.tsv"
	CLANG=$(call shell_quote,$(CLANG)) $(PYTHON) tests/support/native/run.py "$(TEST_COMPILER)" "$(BLAKE2B_FIXTURES)/driver.jsonc"

# Exercise the seed's programs, diagnostics, and emitted headers independently.
test-stage-1: stage-1 $(STAGE1)/runtime.cstr_cleanup $(addprefix $(STAGE1)/,$(TEST_PROGRAMS)) test-stage-1-environment test-stage-1-blake2b test-seed-workers
	"$(STAGE1)/runtime.cstr_cleanup"
	sh "$(OWNERSHIP_TESTS)/check.sh" "$(PYTHON)" "$(STAGE1)" "$(OWNERSHIP_CASES)"
	$(PYTHON) "$(OWNERSHIP_TESTS)/check_strings.py" "$(OWNERSHIP_TESTS)/strings.tsv"
	$(PYTHON) "$(OWNERSHIP_TESTS)/check_strings.py" "$(OWNERSHIP_TESTS)/array_syntax/strings.tsv"
	$(PYTHON) "$(OWNERSHIP_TESTS)/check_strings.py" "$(OWNERSHIP_TESTS)/bracket_ranges/trees.tsv"
	$(PYTHON) "$(OWNERSHIP_TESTS)/check_strings.py" "$(OWNERSHIP_TESTS)/array_prefix/trees.tsv"
	$(PYTHON) "$(OWNERSHIP_TESTS)/check_strings.py" "$(OWNERSHIP_TESTS)/shared_prefix/trees.tsv"
	$(PYTHON) "$(OWNERSHIP_TESTS)/check_strings.py" "$(OWNERSHIP_TESTS)/shared_borrow/trees.tsv"
	$(PYTHON) "$(OWNERSHIP_TESTS)/check_strings.py" "$(OWNERSHIP_TESTS)/shared_syntax/strings.tsv"
	sh "$(OWNERSHIP_TESTS)/check_includes.sh" "$(STAGE1)/imports.c_headers.c" "$(OWNERSHIP_TESTS)/imports/c_headers/includes.txt"

# Verify compiler-used unsigned scalar optional presence and full-range transport.
.PHONY: test-seed-optional-u32
test-seed-optional-u32: $(addprefix $(STAGE1)/optional_u32/,main body_only absent signed_payload)
	sh tests/stage-1/check.sh "$(PYTHON)" "$(STAGE1)/optional_u32" "$(OWNERSHIP_TESTS)/optional_u32/cases.tsv"

# Exercise original mutable backing, borrowed native pointer/null results and termination in the seed.
.PHONY: test-seed-original-cstr
test-stage-1: test-seed-original-cstr
test-seed-original-cstr: $(addprefix $(STAGE1)/bridge_types/original_cstr/,main unterminated)
	sh tests/stage-1/check.sh "$(PYTHON)" "$(STAGE1)/bridge_types/original_cstr" "$(OWNERSHIP_TESTS)/bridge_types/original_cstr/cases.tsv"

$(addprefix $(STAGE1)/bridge_types/original_cstr/,main.c unterminated.c): $(OWNERSHIP_TESTS)/bridge_types/original_cstr/fixture.h

# Verify the trusted seed's retained-worker ABI and cleanup independently of the final compiler.
.PHONY: test-seed-workers
test-seed-workers:
	sh tests/stage-1/workers/build.sh "$(CURDIR)" "$(PYTHON)" "$(CLANG)" "$(STAGE1)/workers"

# Check compile-time environment values and selected static asset paths with standalone seed projects.
.PHONY: test-stage-1-environment
test-stage-1-environment:
	WOVE_TEST_CLANG="$(CLANG)" $(PYTHON) "$(OWNERSHIP_TESTS)/environment/check.py" stage-1/wovec.py runtime "$(OWNERSHIP_TESTS)/environment/cases.jsonc"

# Lower the ordinary compiler entry directly with the Python seed.
$(STAGE1)/wovec.c: $(COMPILER_ROOT) $(COMPILER_BUILD_INPUTS) $(SEED) $(BUILD_COMMAND) $(BUILD_VERSION) force-build-info
	$(call build_versioned,mkdir -p "$(@D)"; \
		$(PYTHON) "$(BUILD_COMMAND)" --stdout "$@" -- \
		env $(SEED_COMPILER) "$(COMPILER_ROOT)")

# Publish the generated pair after the seed has resolved and emitted its graph.
define emit_seed_graph
mkdir -p "$(@D)"
set -eu; \
c_output="$@.tmp.$$$$"; deps="$@.d.tmp.$$$$"; \
trap 'rm -f "$$c_output" "$$deps"' 0; \
$(1) --make-deps "$$deps" "$<" > "$$c_output"; \
mv "$$deps" "$@.d"; \
mv "$$c_output" "$@"
endef

# Keep seed-owned declaration identities confined to the actual Python-seed ABI subject.
$(SEED_SOURCE_ABI).c: $(SEED_SOURCE_ABI_ROOT) $(SEED_SOURCE_ABI_EMITTER) $(SEED)
	$(call emit_seed_graph,$(SEED_FRONTEND) $(PYTHON) "$(SEED_SOURCE_ABI_EMITTER)")



# Include the resolved inputs. A missing sidecar forces regeneration, and its timestamp is irrelevant.
.PHONY: force-seed-deps
define seed_graph_dependencies
$(1): $(if $(wildcard $(1).d),,force-seed-deps)
wove_seed_target := $(1)
-include $(wildcard $(1).d)
endef
$(foreach unit,$(SEED_GRAPH_C),$(eval $(call seed_graph_dependencies,$(unit))))

# Link the first compiler with the ordinary runtime.
$(BOOTSTRAP_COMPILER): $(STAGE1)/wovec.c $(RUNTIME) $(RUNTIME_HEADER) $(BUILD_COMMAND)
	@printf 'Building %s\n' "$@"
	@$(PYTHON) "$(BUILD_COMMAND)" $(call shell_quote,$(CLANG)) $(CFLAGS) -D_XOPEN_SOURCE=700 -D_DARWIN_C_SOURCE -D_GNU_SOURCE -I runtime \
		-include "$(RUNTIME)" "$<" -o "$@"

# General source and supplied-graph protocols use the final compiler with the original feature context.
.PHONY: test-native-depfile
NATIVE_CLI_WORK += test-native-depfile
test-native-depfile: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS=$(call shell_quote,$(CFLAGS)) \
		$(PYTHON) tests/stage-2/cli/native/host_recipe.py "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/depfile/cases.jsonc"

$(SOURCE_SCAN): $(SOURCE_PROBE_ROOT) $(TEST_COMPILER) $(SOURCE_PROBE_INPUTS) Makefile
	$(call build_unit_program,--cflag=-D_GNU_SOURCE --cflag=-D_DARWIN_C_SOURCE)

# The C consumer checks only seed ABI types and raw record storage, including padding.
$(SEED_SOURCE_ABI): tests/stage-2/source_scan.probe.c $(SEED_SOURCE_ABI).c $(STAGE1)/runtime.o Makefile
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) -I runtime -I "$(@D)" "$<" "$(STAGE1)/runtime.o" -o "$@"

.PHONY: test-seed-source-abi
test-seed-source-abi: $(SEED_SOURCE_ABI) tests/stage-2/source_abi_input.wove
	"$(SEED_SOURCE_ABI)" tests/stage-2/source_abi_input.wove

# Check expression suffix tree shape, capacity failure, and delimiter-adjacent rendering.
$(STAGE2)/source/expression-receivers: tests/stage-2/expression_receivers/structure.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	$(call build_unit_program,)

# Retain array type constructor structure, guarded capacity, raw formatting and checked source identity.
.PHONY: test-native-array-type-constructors
NATIVE_CLI_WORK += test-native-array-type-constructors
test-native-array-type-constructors: $(TEST_COMPILER) $(STAGE2)/source/array-type-constructors test-native-array-syntax-ledgers
	@status=0; "$(STAGE2)/source/array-type-constructors" || status=$$?; test "$$status" -eq 42
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/array-type-constructors/inspect.jsonc"
	$(PYTHON) tests/stage-1/check_strings.py tests/stage-1/array_type_constructors/trees.tsv

$(STAGE2)/source/array-type-constructors: tests/stage-2/array_type_constructors/structure.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Check recursive array prefixes against canonical semantic trees and raw formatter idempotence.
$(STAGE2)/source/array-prefix: tests/stage-2/array_prefix/structure.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	$(call build_unit_program,)

# Retain compact fixed-array contracts and authored spans in checked declaration inspection.
.PHONY: test-native-compact-fixed-arrays-inspect
NATIVE_CLI_WORK += test-native-compact-fixed-arrays-inspect
test-native-compact-fixed-arrays-inspect: $(TEST_COMPILER)
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/compact-fixed-arrays/inspect.jsonc"

# Check recursive shared type prefixes against canonical type trees.
$(STAGE2)/source/shared-prefix: tests/stage-2/shared_prefix/structure.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	$(call build_unit_program,)

# Check complete compact shared places, their spans and opaque raw formatter payloads.
$(STAGE2)/source/shared-value: tests/stage-2/shared_value/structure.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	$(call build_unit_program,)

# Check constructor normalization, exact storage preflight and raw formatter preservation.
$(STAGE2)/source/constructors: tests/stage-2/constructors/structure.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	$(call build_unit_program,)

# Check range normalization, endpoint order, exact preflight and raw formatter preservation.
test-stage-2-source: $(STAGE2)/source/bracket-ranges
$(STAGE2)/source/bracket-ranges: tests/stage-2/bracket_ranges/structure.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	$(call build_unit_program,)

# Retain direct literal u32 types and authored byte spans without native observation.
.PHONY: test-native-contextual-array-u32-inspect
NATIVE_CLI_WORK += test-native-contextual-array-u32-inspect
test-native-contextual-array-u32-inspect: $(TEST_COMPILER)
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/contextual-array-u32/inspect.jsonc"

# Retain checked range, borrow and endpoint facts without invoking a native frontend.
.PHONY: test-native-bracket-ranges-inspect
NATIVE_CLI_WORK += test-native-bracket-ranges-inspect
test-native-bracket-ranges-inspect: $(TEST_COMPILER)
	$(PYTHON) tests/stage-2/cli/native/inspect/check.py "$(TEST_COMPILER)" "$(NATIVE_CLI_FIXTURES)/bracket-ranges/inspect.jsonc"

# Exercise bracket heads, source trees and existing operation IDs through the public compiler.
$(ARRAY_SYNTAX_HEADS) $(ARRAY_SYNTAX_KEYWORDS): $(STAGE2)/source/array-%: tests/stage-2/array_syntax/%.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS)
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		$(foreach flag,$(CFLAGS),--cflag=$(call shell_quote,$(flag))) -o "$@"

# Check the current Git commit or explicit override on each native build.
force-build-info:

$(BUILD_VERSION): $(VERSION_GENERATOR) force-build-info
	@sh "$(VERSION_GENERATOR)" "$@"

# Compare version bytes because older Make releases ignore subsecond mtime changes.
define build_versioned
	@set -eu; \
	if [ ! -f "$@" ] || [ -n "$(filter-out force-build-info $(BUILD_VERSION),$?)" ] || \
		! cmp -s "$(BUILD_VERSION)" "$@.version"; then \
		$(1); \
		cp "$(BUILD_VERSION)" "$@.version"; \
	fi
endef

# Report public phase timing while native compiler builds resolve their selected profile.
define build_with_wovec
	$(call build_versioned,printf 'Building %s\n' "$@"; \
		$(PYTHON) "$(BUILD_COMMAND)" \
		"$<" build --time $(1) $(2))
endef

$(NATIVE_COMPILER): $(BOOTSTRAP_COMPILER) $(COMPILER_BUILD_INPUTS) $(BUILD_COMMAND) wovec.jsonc $(BUILD_VERSION) force-build-info
	$(call build_with_wovec,,-o "$@")

$(FINAL_COMPILER): $(NATIVE_COMPILER) $(COMPILER_BUILD_INPUTS) $(BUILD_COMMAND) wovec.jsonc $(BUILD_VERSION) force-build-info
	$(call build_with_wovec,--release)

# Use the public final compiler while retaining each unit program's original C mode and flags.
define build_unit_program
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags --cflag=-std=c11 \
		$(foreach flag,$(CFLAGS),--cflag=$(call shell_quote,$(flag))) $(1) -o "$@" $(if $(filter $@,$(NATIVE_DEPENDENCY_PROGRAMS)),--depfile "$@.d")
endef

$(SCALAR_KIND_CHECK): tests/stage-2/clang/scalars.wove $(TEST_COMPILER) Makefile
	$(call build_unit_program)

$(JSON_PROGRAMS): $(STAGE2)/json/%: $(JSON_FIXTURES)/%.wove $(TEST_COMPILER) $(JSON_UNIT_INPUTS) Makefile
	$(call build_unit_program)

$(HASHING_PROGRAMS): $(STAGE2)/hashing/%: $(HASHING_FIXTURES)/%.wove $(TEST_COMPILER) $(HASHING_FIXTURE_INPUTS) Makefile
	$(call build_unit_program)

$(AGGREGATION_CHECK): tests/stage-2/emit/aggregation/plan.wove $(TEST_COMPILER) $(AGGREGATION_INPUTS) Makefile
	$(call build_unit_program)

$(DESCRIPTOR_UNIT_PROGRAMS): $(STAGE2)/%: tests/stage-2/%.wove $(TEST_COMPILER) $(DESCRIPTOR_UNIT_INPUTS) Makefile
	$(call build_unit_program)

$(BYTE_SPAN_PROGRAMS): $(STAGE2)/byte_spans/%: $(BYTE_SPAN_FIXTURES)/%.wove $(TEST_COMPILER) $(BYTE_SPAN_FIXTURE_INPUTS) Makefile
	$(call build_unit_program)

$(CHARACTER_PROGRAM): $(CHARACTER_FIXTURES)/character.wove $(TEST_COMPILER) $(CHARACTER_INPUTS) Makefile
	$(call build_unit_program)

$(C_EXT_VOCABULARY_PROGRAM): $(C_EXT_VOCABULARY_FIXTURES)/helpers.wove $(TEST_COMPILER) $(C_EXT_VOCABULARY_INPUTS) Makefile
	$(call build_unit_program)

$(CLI_PROGRAMS): $(STAGE2)/cli/%: $(CLI_FIXTURES)/%.wove $(TEST_COMPILER) $(CLI_UNIT_INPUTS) Makefile
	$(call build_unit_program)

$(DIAGNOSTIC_PROGRAMS): $(STAGE2)/diagnostics/%: $(DIAGNOSTIC_FIXTURES)/%.wove $(TEST_COMPILER) $(DIAGNOSTIC_FIXTURE_INPUTS) Makefile
	$(call build_unit_program)

$(HASHING_NATIVE_PROGRAMS): $(STAGE2)/hashing/native/%: $(HASHING_FIXTURES)/%.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) $(HASHING_FIXTURE_INPUTS) Makefile
	$(call build_unit_program)

$(SHA_PROBE): $(SHA_FIXTURES)/probe.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) $(SHA_INPUTS) Makefile
	$(call build_unit_program)

$(BLAKE2B_PROBE): $(BLAKE2B_FIXTURES)/probe.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) $(HASHING_FIXTURE_INPUTS) $(BLAKE2B_SHARED_INPUTS) Makefile
	$(call build_unit_program)

# Run the same unchanged hash vectors through direct Python-seed lowering.
.PHONY: test-stage-1-blake2b
test-stage-1-blake2b: $(SEED_BLAKE2B_PROBE)
	sh "$(BLAKE2B_FIXTURES)/check.sh" "$(SEED_BLAKE2B_PROBE)" "$(BLAKE2B_FIXTURES)/cases.tsv"

$(SEED_BLAKE2B_PROBE).c: $(BLAKE2B_FIXTURES)/probe.wove $(SEED) $(LIB_COMPILER_INPUTS)
	$(call emit_seed_graph,$(SEED_COMPILER))

# Keep the Python seed as the explicit subject while using the same ordinary Wove entry.
$(SEED_BLAKE2B_PROBE): $(SEED_BLAKE2B_PROBE).c $(STAGE1)/runtime.o Makefile
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) -I runtime "$<" "$(STAGE1)/runtime.o" -o "$@"

# The ordinary Wove entry loads each manifest file and retains the original target flags.
$(CONFIG_PROGRAM): $(CONFIG_FIXTURES)/project.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) $(CONFIG_FIXTURE_INPUTS) Makefile
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags --cflag=-std=c11 \
		$(foreach flag,$(CFLAGS),--cflag=$(call shell_quote,$(flag))) -o "$@"

# The Wove driver preserves argument boundaries and all original resolver assertions.
$(COMMAND_PROGRAM): $(CLI_FIXTURES)/command.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) $(COMMAND_FIXTURE_INPUTS) Makefile
	$(call build_unit_program)

# Build the ordinary entry through the shared final compiler with the original C11 flags.
$(AST_PROBE): $(AST_FIXTURES)/probe.wove $(TEST_COMPILER) Makefile
	$(call build_unit_program)

# Append scoped inputs after the source rules so each recipe retains its original $< entry.
$(CLANG_UNIT_PROGRAMS): $(CLANG_UNIT_INPUTS)

# Append after source rules to preserve every recipe's original $< entry.
# Missing metadata forces one ordinary rebuild; its timestamp is not an input.
.PHONY: force-native-deps
define native_program_dependencies
$(1): $(if $(wildcard $(1).d),,force-native-deps)
wove_dep_target := $(1)
-include $(wildcard $(1).d)
wove_dep_target :=
endef
$(foreach program,$(NATIVE_DEPENDENCY_PROGRAMS),$(eval $(call native_program_dependencies,$(program))))

# The imported collection must be available before first-time seed fixture discovery.
$(STAGE1)/instances/map.c: | submodule

# Manifest-driven Stage 1 fixtures use the same successful-build sidecar rule.
$(STAGE1_FIXTURE_C): $(STAGE1)/%.c: $(OWNERSHIP_TESTS)/%.wove $(SEED)
	$(call emit_seed_graph,$(SEED_COMPILER))

$(STAGE1)/%.c: $(OWNERSHIP_TESTS)/%.wove $(SEED)
	mkdir -p "$(@D)"
	$(SEED_COMPILER) "$<" > "$@"

# The seed reports Wove imports. Keep the project C include inputs explicit.
$(addprefix $(STAGE1)/indexed_field/,own-identity.c copy-identity.c): $(OWNERSHIP_TESTS)/indexed_field/fixture.h
$(addprefix $(STAGE1)/byte_parameter/,transfer.c empty.c cleanup.c): $(OWNERSHIP_TESTS)/byte_parameter/identity.h
$(STAGE1)/bridge_types/use.c: $(OWNERSHIP_TESTS)/bridge_types/local.h
$(STAGE1)/bridge_types/snapshot.c: $(OWNERSHIP_TESTS)/bridge_types/snapshot.h
$(STAGE1)/bridge_types/storage.c: $(OWNERSHIP_TESTS)/bridge_types/storage.h
$(STAGE1)/bridge_types/vectors.c: $(OWNERSHIP_TESTS)/bridge_types/vectors.h

# Native layout fixture changes must rebuild the generated unit and its header checks.
$(STAGE1)/native_imports/selected.c: $(addprefix $(OWNERSHIP_TESTS)/native_imports/,point.h envelope.h route.h other.h)
$(STAGE1)/native_imports/same_header.c: $(addprefix $(OWNERSHIP_TESTS)/native_imports/,point.h envelope.h)
# This extension fixture needs the same explicit feature settings during emission and compilation.
$(addprefix $(STAGE1)/native_imports/spawn_directory,.c .fixture.o): override CFLAGS := $(CFLAGS) -D_GNU_SOURCE -D_DARWIN_C_SOURCE
$(STAGE1)/native_integer/predicates.c: $(OWNERSHIP_TESTS)/native_integer/fixture.h
$(STAGE1)/native_callback/main.c: $(OWNERSHIP_TESTS)/native_callback/resource.h
C_HEADER_PROJECT_HEADERS := $(addprefix $(OWNERSHIP_TESTS)/imports/c_headers/,project.h link lookup.h tree/lookup.h tree/leaf/value.h)
$(STAGE1)/imports.c_headers.c: $(C_HEADER_PROJECT_HEADERS)

# Let the compiler report missing declared inputs through its normal diagnostics.
REQUIRED_BUILD_SOURCES := $(COMPILER_ROOT) $(SOURCE_PROBE_ROOT) $(SOURCE_PROBE_SHARED_INPUTS) $(SEED_SOURCE_ABI_ROOT) $(BLAKE2B_SHARED_INPUTS) $(BYTE_SPAN_SHARED_INPUTS) \
	$(NATIVE_INCLUDE_ROOT) $(NATIVE_INCLUDE_SHARED_INPUTS) \
	tests/stage-2/generics/field_frontier.wove tests/stage-2/type_receivers/structure.wove \
	tests/stage-2/provenance_sets/returns.wove $(FIELD_FRONTIER_EMBED) $(TYPE_RECEIVER_SUPPORT) \
	$(DESCRIPTOR_SHARED_INPUTS) \
	$(CLI_UNIT_SHARED_INPUTS) \
	$(CONFIG_FIXTURES)/project.wove $(CLI_FIXTURES)/command.wove $(CONFIG_COMMAND_SHARED_INPUTS) \
	$(AST_FIXTURES)/live.wove $(AST_FIXTURES)/probe.wove $(BLAKE2B_FIXTURES)/probe.wove $(SHA_FIXTURES)/probe.wove \
	$(patsubst $(STAGE2)/hashing/native/%,$(HASHING_FIXTURES)/%.wove,$(HASHING_NATIVE_PROGRAMS)) \
	$(patsubst $(STAGE2)/%,tests/stage-2/%.wove,$(UNIT_PROGRAMS)) \
	$(patsubst $(STAGE1)/%.c,$(OWNERSHIP_TESTS)/%.wove,$(STAGE1_FIXTURE_C)) $(C_HEADER_PROJECT_HEADERS)
.PHONY: $(filter-out $(wildcard $(REQUIRED_BUILD_SOURCES)),$(REQUIRED_BUILD_SOURCES))

$(STAGE1)/runtime.o: $(RUNTIME) $(RUNTIME_HEADER)
	mkdir -p "$(@D)"
	$(call shell_quote,$(CLANG)) $(CFLAGS) -c "$<" -o "$@"

$(STAGE1)/%.fixture.o: $(STAGE1)/%.c $(RUNTIME_HEADER)
	$(call shell_quote,$(CLANG)) $(CFLAGS) -I runtime -c "$<" -o "$@"

$(STAGE1)/%: $(STAGE1)/%.fixture.o $(STAGE1)/runtime.o
	$(call shell_quote,$(CLANG)) $(CFLAGS) $^ -o "$@"

# Inspect full scalar results and static storage in the generated translation unit.
$(addprefix $(STAGE1)/,scalar.round_trip scalar.convert scalar.wrapping scalar.compare module.bindings): $(STAGE1)/%: \
	$(OWNERSHIP_TESTS)/%.probe.c $(STAGE1)/%.c $(STAGE1)/runtime.o
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) -I runtime -I "$(STAGE1)" "$<" "$(STAGE1)/runtime.o" -o "$@"

$(STAGE1)/runtime.tracked.o: $(RUNTIME) $(RUNTIME_HEADER)
	mkdir -p "$(@D)"
	$(call shell_quote,$(CLANG)) $(CFLAGS) -Dmalloc=tracked_malloc -Dcalloc=tracked_calloc \
		-Dfree=tracked_free -c "$<" -o "$@"

# Exercise rejected descriptor contracts directly at the copy ABI.
$(STAGE2)/array-copy-runtime: tests/stage-2/array_copy/runtime.c $(STAGE1)/runtime.o $(RUNTIME_HEADER)
	mkdir -p "$(@D)"
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) -I runtime "$<" "$(STAGE1)/runtime.o" -o "$@"

# Exercise replacement's public runtime ABI with exact status/stream observations.
$(STAGE2)/array-replace-runtime: tests/stage-2/array_replace/runtime.c $(STAGE1)/runtime.o $(RUNTIME_HEADER) Makefile
	mkdir -p "$(@D)"
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) -I runtime "$<" "$(STAGE1)/runtime.o" -o "$@"

# Check one callback identity across separately compiled slot consumers in strict C modes.
.PHONY: test-stage-2-owned-slot
test-stage-2-owned-slot: test-owned-slot-c11 test-owned-slot-c17 test-owned-slot-c23

OWNED_SLOT_FLAGS := -O3 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer

# Compile every consumer independently, then link one external callback definition in each C mode.
define owned_slot_mode
OWNED_SLOT_OBJECTS_$(1) := $$(addprefix $$(STAGE2)/owned-slot/$(1)/,definition.o consumer_a.o consumer_b.o main.o runtime.o)

$$(STAGE2)/owned-slot/$(1)/%.o: tests/stage-2/owned_slot/%.c tests/stage-2/owned_slot/slot.h $$(RUNTIME_HEADER) Makefile
	mkdir -p "$$(@D)"
	$$(call shell_quote,$$(CLANG)) -std=$(1) $$(CFLAGS) $$(OWNED_SLOT_FLAGS) -I runtime -c "$$<" -o "$$@"

$$(STAGE2)/owned-slot/$(1)/runtime.o: $$(RUNTIME) $$(RUNTIME_HEADER) Makefile
	mkdir -p "$$(@D)"
	$$(call shell_quote,$$(CLANG)) -std=$(1) $$(CFLAGS) $$(OWNED_SLOT_FLAGS) -I runtime -c "$$<" -o "$$@"

$$(STAGE2)/owned-slot/$(1)/program: $$(OWNED_SLOT_OBJECTS_$(1)) Makefile
	$$(call shell_quote,$$(CLANG)) $$(CFLAGS) $$(OWNED_SLOT_FLAGS) $$(filter %.o,$$^) -o "$$@"

.PHONY: test-owned-slot-$(1)
test-owned-slot-$(1): $$(STAGE2)/owned-slot/$(1)/program
	$$(PYTHON) "$$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$$<" tests/stage-2/owned_slot/cases.jsonc
endef

$(foreach mode,c11 c17 c23,$(eval $(call owned_slot_mode,$(mode))))

# Simulate an allocator that clobbers errno when native call scratch is released.
$(STAGE1)/runtime.cstr_cleanup: tests/support/cstr_cleanup.c $(STAGE1)/runtime.tracked.o $(RUNTIME_HEADER)
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) -I runtime $(filter-out %.h,$^) -o "$@"

$(STAGE1)/%.tracked.o: $(STAGE1)/%.c $(RUNTIME_HEADER)
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) -I runtime -Dmain=wove_test_main -c "$<" -o "$@"

# Relink tracked fixtures when the shared allocator probe changes.
$(STAGE1)/%.tracked: $(OWNERSHIP_TESTS)/allocations.c $(STAGE1)/%.tracked.o $(STAGE1)/runtime.tracked.o tests/support/array_tracking.h
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) $(filter-out %.h,$^) -o "$@"

# Compare the seed's copyable optional contract with the shared final compiler and the same no-allocation ledger.
.PHONY: test-native-optional-enums
UTILITY_WORK += test-native-optional-enums
test-native-optional-enums: $(TEST_COMPILER)
	WOVE_TEST_CLANG=$(call shell_quote,$(CLANG)) WOVE_TEST_CFLAGS=$(call shell_quote,$(CFLAGS) -Wall -Wextra -Wpedantic -Werror) \
		$(PYTHON) tests/support/ownership/check.py "$(TEST_COMPILER)" "$(OWNERSHIP_TESTS)/optional_enums/native.tsv" "$(STAGE2)/optional-enums"

# Copyable enum optionals use no allocation for absence, payload storage or ordinary transport.
$(STAGE1)/optional_enums/main.tracked: $(OWNERSHIP_TESTS)/optional_enums/no_allocations.c \
	$(STAGE1)/optional_enums/main.tracked.o $(STAGE1)/runtime.tracked.o tests/support/array_tracking.h
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) $(filter-out %.h,$^) -o "$@"

# Transparent groups preserve the original owner through transfer and the caller's guard until real scope exit.
$(STAGE1)/groups/owners.tracked: $(OWNERSHIP_TESTS)/groups/owners.tracking.c \
	$(STAGE1)/groups/owners.tracked.o $(STAGE1)/runtime.tracked.o tests/support/array_order_tracking.h
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) $(filter-out %.h,$^) -o "$@"

# Borrowed optional callees preserve both backing allocations until the caller's reverse cleanup.
$(STAGE1)/optional.mutable_view.tracked: $(OWNERSHIP_TESTS)/optional.mutable_view.tracking.c \
	$(STAGE1)/optional.mutable_view.tracked.o $(STAGE1)/runtime.tracked.o tests/support/array_order_tracking.h
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) $(filter-out %.h,$^) -o "$@"

# Retain the native oracle declaration as an ordinary C compilation dependency.
$(STAGE1)/field_move/terminal.c: $(OWNERSHIP_TESTS)/field_move/fixture.h

# Observe terminal child-record transfer with original sibling and child allocation identities.
$(STAGE1)/field_move/terminal: $(OWNERSHIP_TESTS)/field_move/terminal.tracking.c \
	$(STAGE1)/field_move/terminal.tracked.o $(STAGE1)/runtime.tracked.o \
	$(OWNERSHIP_TESTS)/field_move/fixture.h tests/support/array_order_tracking.h
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) $(filter-out %.h,$^) -o "$@"

# Verify nested fact-array replacement preserves detached members and sibling cleanup.
$(STAGE1)/value_push/field-replacement.tracked: $(OWNERSHIP_TESTS)/value_push/field-replacement.tracking.c \
	$(STAGE1)/value_push/field-replacement.tracked.o $(STAGE1)/runtime.tracked.o tests/support/array_order_tracking.h
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) $(filter-out %.h,$^) -o "$@"

# Check Boolean field cleanup through the existing allocation ledger.
$(STAGE1)/owned_bool/claims.tracked: $(OWNERSHIP_TESTS)/owned_bool/claims.tracking.c \
	$(STAGE1)/owned_bool/claims.tracked.o $(STAGE1)/runtime.tracked.o tests/support/array_tracking.h
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) $(filter-out %.h,$^) -o "$@"

# Match original unsigned type-code backing, flags and reverse field cleanup on both exit paths.
$(STAGE1)/owned_u32/facts.tracked: $(OWNERSHIP_TESTS)/owned_u32/facts.tracking.c \
	$(STAGE1)/owned_u32/facts.tracked.o $(STAGE1)/runtime.tracked.o tests/support/array_order_tracking.h
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) $(filter-out %.h,$^) -o "$@"

# Match 64-bit backing representation and exactly-once cleanup after returned-owner moves.
$(STAGE1)/owned_u64/main.tracked: $(OWNERSHIP_TESTS)/owned_u64/main.tracking.c \
	$(STAGE1)/owned_u64/main.tracked.o $(STAGE1)/runtime.tracked.o tests/support/array_order_tracking.h
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) $(filter-out %.h,$^) -o "$@"

# Check case-scope owners and early return cleanup against the shared allocation ledger.
$(STAGE1)/integer_match/cleanup.tracked: $(OWNERSHIP_TESTS)/integer_match/cleanup.tracking.c \
	$(STAGE1)/integer_match/cleanup.tracked.o $(STAGE1)/runtime.tracked.o tests/support/array_order_tracking.h
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) $(filter-out %.h,$^) -o "$@"

# Inject reserve failure through the existing tracked allocator, preserving normal and early cleanup.
$(addprefix $(STAGE1)/reserve/,normal early): $(STAGE1)/reserve/%: \
	$(OWNERSHIP_TESTS)/reserve/%.probe.c $(STAGE1)/reserve/%.tracked.o $(STAGE1)/runtime.tracked.o \
	$(OWNERSHIP_TESTS)/reserve/probe.h $(OWNERSHIP_TESTS)/reserve/faults.h tests/support/array_order_tracking.h
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) $(filter-out %.h,$^) -o "$@"

# Keep local mutable field views out of the byte and nested-key ownership ledgers.
$(addprefix $(STAGE1)/local_mut/,bytes.tracked keys.tracked): $(STAGE1)/local_mut/%.tracked: \
	$(OWNERSHIP_TESTS)/local_mut/%.tracking.c $(STAGE1)/local_mut/%.tracked.o \
	$(STAGE1)/runtime.tracked.o tests/support/array_order_tracking.h
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) $(filter-out %.h,$^) -o "$@"

# Retain the scalar byte builder's old backing and descriptor identities through one growth and both return paths.
$(addprefix $(STAGE1)/byte_push/,cleanup-normal.tracked cleanup-early.tracked): $(STAGE1)/byte_push/%.tracked: \
	$(OWNERSHIP_TESTS)/byte_push/%.tracking.c $(STAGE1)/byte_push/%.tracked.o \
	$(STAGE1)/runtime.tracked.o tests/support/array_order_tracking.h
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) $(filter-out %.h,$^) -o "$@"

# Check the nested workspace's three simultaneously live owners and their exact cleanup order.
$(STAGE1)/reborrow.disjoint_fields.tracked: $(OWNERSHIP_TESTS)/reborrow.disjoint_fields.tracking.c \
	$(STAGE1)/reborrow.disjoint_fields.tracked.o $(STAGE1)/runtime.tracked.o tests/support/array_order_tracking.h
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) $(filter-out %.h,$^) -o "$@"

# Check original indexed byte storage and exact cleanup through the existing seed allocator ledger.
$(addprefix $(STAGE1)/indexed_field/,own-identity copy-identity): $(STAGE1)/indexed_field/%: \
	$(OWNERSHIP_TESTS)/indexed_field/%.tracking.c $(STAGE1)/indexed_field/%.tracked.o \
	$(STAGE1)/runtime.tracked.o tests/support/array_order_tracking.h
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) $(filter-out %.h,$^) -o "$@"

# Verify owning-record appends retain payloads across growth and release every live slot once.
$(addprefix $(STAGE1)/record_push/,normal.tracked early.tracked empty.tracked): $(STAGE1)/record_push/%.tracked: \
	$(OWNERSHIP_TESTS)/record_push/%.tracking.c $(STAGE1)/record_push/%.tracked.o \
	$(STAGE1)/runtime.tracked.o tests/support/array_order_tracking.h
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) $(filter-out %.h,$^) -o "$@"

# Field appends retain the exact existing binding-growth and recursive cleanup expectations.
$(addprefix $(STAGE1)/record_push/field-,normal.tracked early.tracked empty.tracked): $(STAGE1)/record_push/field-%.tracked: \
	$(OWNERSHIP_TESTS)/record_push/%.tracking.c $(STAGE1)/record_push/field-%.tracked.o \
	$(STAGE1)/runtime.tracked.o tests/support/array_order_tracking.h
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) $(filter-out %.h,$^) -o "$@"

# Track original byte-parameter descriptors through normal, selected-result and early cleanup.
$(addprefix $(STAGE1)/byte_parameter/,transfer.tracked empty.tracked cleanup.tracked): $(STAGE1)/byte_parameter/%.tracked: \
	$(OWNERSHIP_TESTS)/byte_parameter/%.tracking.c $(STAGE1)/byte_parameter/%.tracked.o \
	$(STAGE1)/runtime.tracked.o tests/support/array_order_tracking.h
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) $(filter-out %.h,$^) -o "$@"

# Match each whole-record replacement and its later lexical cleanup against the allocation ledger.
$(addprefix $(STAGE1)/record_reassignment/,control.tracked owners.tracked): $(STAGE1)/record_reassignment/%.tracked: \
	$(OWNERSHIP_TESTS)/record_reassignment/%.tracking.c $(STAGE1)/record_reassignment/%.tracked.o \
	$(STAGE1)/runtime.tracked.o tests/support/array_order_tracking.h
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) $(filter-out %.h,$^) -o "$@"

# Preserve original payload storage and exact cleanup across consuming enum arms and field restoration.
$(addprefix $(STAGE1)/owning_enums/,roundtrip.tracked cleanup.tracked): $(STAGE1)/owning_enums/%.tracked: \
	$(OWNERSHIP_TESTS)/owning_enums/%.tracking.c $(STAGE1)/owning_enums/%.tracked.o \
	$(STAGE1)/runtime.tracked.o tests/support/array_order_tracking.h
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) $(filter-out %.h,$^) -o "$@"

$(STAGE1)/owning_enums/roundtrip.c: $(OWNERSHIP_TESTS)/owning_enums/identity.h

# Check selected owning-record results and recursive cleanup through the existing allocator ledger.
$(addprefix $(STAGE1)/owned_if/,control.tracked cleanup.tracked): $(STAGE1)/owned_if/%.tracked: \
	$(OWNERSHIP_TESTS)/owned_if/%.tracking.c $(STAGE1)/owned_if/%.tracked.o \
	$(STAGE1)/runtime.tracked.o tests/support/array_order_tracking.h
	$(call shell_quote,$(CLANG)) -std=c11 $(CFLAGS) $(filter-out %.h,$^) -o "$@"

# Verify exact branch-lines output and independent command/profile selection.
.PHONY: test-native-fmt-branch-lines
test-native-fmt-branch-lines: $(TEST_COMPILER) $(SOURCE_SCAN)
	$(PYTHON) tests/stage-2/check_streams.py --render-fixtures --render-branch-lines "$(SOURCE_SCAN)" "$(NATIVE_CLI_FIXTURES)/fmt/layout/branch-lines.tsv"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/branch-lines.jsonc"

# Verify exact expect-lines output and independent command/profile selection.
.PHONY: test-native-fmt-expect-lines
test-native-fmt-expect-lines: $(TEST_COMPILER) $(SOURCE_SCAN)
	$(PYTHON) tests/stage-2/check_streams.py --render-fixtures --render-expect-lines "$(SOURCE_SCAN)" "$(NATIVE_CLI_FIXTURES)/fmt/layout/expect-lines.tsv"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/expect-lines.jsonc"

# Verify exact doc-strings output and independent command/profile selection.
.PHONY: test-native-fmt-doc-strings
test-native-fmt-doc-strings: $(TEST_COMPILER) $(SOURCE_SCAN)
	$(PYTHON) tests/stage-2/check_streams.py --render-rewrites --render-doc-strings "$(SOURCE_SCAN)" "$(NATIVE_CLI_FIXTURES)/fmt/layout/doc-strings.tsv"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/doc-strings.jsonc"

# Compare the owner-level metadata placement rule in the seed and normal final compiler.
.PHONY: test-metadata-positions
test-metadata-positions: $(TEST_COMPILER) $(STAGE1)/metadata_positions/main $(STAGE2)/byte_spans/preparation
	@status=0; "$(STAGE2)/byte_spans/preparation" || status=$$?; test "$$status" -eq 42
	$(PYTHON) tests/stage-1/check_strings.py tests/stage-1/metadata_positions/trees.tsv
	sh tests/stage-1/check.sh "$(PYTHON)" "$(STAGE1)/metadata_positions" tests/stage-1/metadata_positions/cases.tsv
	$(PYTHON) tests/stage-2/cli/native/check.py "$(TEST_COMPILER)" tests/stage-2/cli/native/metadata-positions/cases.tsv

# Verify exact condition-headers output and independent command/profile selection.
.PHONY: test-native-fmt-condition-headers
test-native-fmt-condition-headers: $(TEST_COMPILER) $(SOURCE_SCAN)
	$(PYTHON) tests/stage-2/check_streams.py --render-rewrites --render-condition-headers "$(SOURCE_SCAN)" "$(NATIVE_CLI_FIXTURES)/fmt/layout/condition-headers.tsv"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/condition-headers.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/cases.jsonc"

# Verify exact function-headers output and independent command/profile selection.
.PHONY: test-native-fmt-function-headers
test-native-fmt-function-headers: $(TEST_COMPILER) $(SOURCE_SCAN)
	$(PYTHON) tests/stage-2/check_streams.py --render-rewrites --render-function-headers "$(SOURCE_SCAN)" "$(NATIVE_CLI_FIXTURES)/fmt/layout/function-headers.tsv"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/function-headers.jsonc"

# Protect canonical source serialization, explicit literal bytes, idempotence and semantic-gap boundaries.
.PHONY: test-stage-2-format-canonical
UTILITY_WORK += test-stage-2-format-canonical
test-stage-2-format-canonical: $(STAGE2)/format/canonical
	"$(STAGE2)/format/canonical" tests/stage-2/format/expanded.wove > "$(STAGE2)/format/expanded.wove"
	cmp tests/stage-2/format/expanded.canonical.wove "$(STAGE2)/format/expanded.wove"
	"$(STAGE2)/format/canonical" "$(STAGE2)/format/expanded.wove" > "$(STAGE2)/format/second.wove"
	cmp "$(STAGE2)/format/expanded.wove" "$(STAGE2)/format/second.wove"
	"$(STAGE2)/format/canonical" tests/stage-2/format/allocations.wove > "$(STAGE2)/format/allocations.wove"
	cmp tests/stage-2/format/allocations.canonical.wove "$(STAGE2)/format/allocations.wove"
	"$(STAGE2)/format/canonical" "$(STAGE2)/format/allocations.wove" > "$(STAGE2)/format/allocations-second.wove"
	cmp "$(STAGE2)/format/allocations.wove" "$(STAGE2)/format/allocations-second.wove"
	"$(STAGE2)/format/canonical" tests/stage-2/format/native.wove > "$(STAGE2)/format/native.wove"
	cmp tests/stage-2/format/native.canonical.wove "$(STAGE2)/format/native.wove"
	"$(STAGE2)/format/canonical" "$(STAGE2)/format/native.wove" > "$(STAGE2)/format/native-second.wove"
	cmp "$(STAGE2)/format/native.wove" "$(STAGE2)/format/native-second.wove"
	cp tests/stage-2/format/literal.h "$(STAGE2)/format/literal.h"
	"$(STAGE2)/format/canonical" tests/stage-2/format/macro.wove > "$(STAGE2)/format/macro.wove"
	cmp tests/stage-2/format/macro.canonical.wove "$(STAGE2)/format/macro.wove"
	"$(STAGE2)/format/canonical" "$(STAGE2)/format/macro.wove" > "$(STAGE2)/format/macro-second.wove"
	cmp "$(STAGE2)/format/macro.wove" "$(STAGE2)/format/macro-second.wove"
	"$(STAGE2)/format/canonical" tests/stage-2/format/boolean-names.wove > "$(STAGE2)/format/boolean-names.wove"
	cmp tests/stage-2/format/boolean-names.canonical.wove "$(STAGE2)/format/boolean-names.wove"
	"$(STAGE2)/format/canonical" "$(STAGE2)/format/boolean-names.wove" > "$(STAGE2)/format/boolean-names-second.wove"
	cmp "$(STAGE2)/format/boolean-names.wove" "$(STAGE2)/format/boolean-names-second.wove"
	@status=0; "$(STAGE2)/format/canonical" tests/stage-2/format/generic.wove > "$(STAGE2)/format/gap-output" 2> "$(STAGE2)/format/gap-diagnostic" || status=$$?; test "$$status" -eq 24
	test ! -s "$(STAGE2)/format/gap-output"
	test "$$(cat "$(STAGE2)/format/gap-diagnostic")" = 'value.gt?'
	"$(STAGE2)/format/canonical" tests/stage-2/cli/native/fmt/canonical/parsed.wove --parsed > "$(STAGE2)/format/parsed.wove"
	"$(STAGE2)/format/canonical" tests/stage-2/cli/native/fmt/canonical/bounds.wove > "$(STAGE2)/format/bounds.wove"

# Compile the semantic serialization contract through the shared final compiler with native bounds sanitizers.
$(STAGE2)/format/canonical: tests/stage-2/format/canonical.wove $(TEST_COMPILER) $(COMPILER_BUILD_INPUTS) Makefile
	mkdir -p "$(@D)"
	CLANG=$(call shell_quote,$(CLANG)) "$(TEST_COMPILER)" build "$<" --jobs 1 --clear-cflags \
		--cflag=-O3 --cflag=-Wall --cflag=-Wextra --cflag=-Wpedantic --cflag=-Werror \
		--cflag=-fsanitize=address,undefined --cflag=-fno-omit-frame-pointer -o "$@"

# Verify documentation-owned peer spacing, independent flags and bounded rendering.
.PHONY: test-native-fmt-doc-spacing
test-native-fmt-doc-spacing: $(TEST_COMPILER) $(SOURCE_SCAN)
	$(PYTHON) tests/stage-2/check_streams.py --render-fixtures --render-doc-spacing "$(SOURCE_SCAN)" "$(NATIVE_CLI_FIXTURES)/fmt/layout/doc-spacing.tsv"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/doc-spacing.jsonc"
	$(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/layout/declaration-prefixes.jsonc"

# Verify Git-scoped selection, inherited exclusions, index preservation and failed-query input preservation.
.PHONY: test-native-fmt-git-changed
test-native-fmt-git-changed: $(TEST_COMPILER)
	TMPDIR="$(abspath $(BUILD_DIR))" $(PYTHON) "$(NATIVE_CLI_FIXTURES)/host_recipe.py" "$(abspath $(TEST_COMPILER))" "$(NATIVE_CLI_FIXTURES)/fmt/git-changed/cases.jsonc"

# Add future Utilities/CLI/native work to these inventories, including declarations above or after this block.
# Secondary expansion keeps the complete local aggregates aligned with late additions.
UTILITY_PARTITION ?=
UTILITY_PARTITIONS ?= 2
NATIVE_CLI_PARTITION ?=
NATIVE_CLI_PARTITIONS ?= 5
NATIVE_INTEROP_PARTITION ?=
NATIVE_INTEROP_PARTITIONS ?= 3
CI_PARTITION_TOOL := tests/support/work_partitions.py
# Share the sanitized callable-keys build with the CLI scalar callable manifest.
UTILITY_CI_WORK = $(filter-out test-stage-2-callable-storage-keys,$(UTILITY_WORK))
NATIVE_CLI_CI_WORK = $(NATIVE_CLI_WORK) $(filter test-stage-2-callable-storage-keys,$(UTILITY_WORK))
# The CLI constructor parent already owns this same ledger check with identical native settings.
NATIVE_INTEROP_CI_WORK = $(filter-out test-native-array-syntax-ledgers,$(NATIVE_INTEROP_WORK))
UTILITY_SELECTED = $(if $(UTILITY_CI),$(or $(shell $(PYTHON) "$(CI_PARTITION_TOOL)" "$(UTILITY_PARTITION)" "$(UTILITY_PARTITIONS)" $(UTILITY_CI_WORK)),$(error Invalid or empty Utilities CI partition)),$(UTILITY_WORK))
NATIVE_CLI_SELECTED = $(if $(NATIVE_CLI_CI),$(or $(shell $(PYTHON) "$(CI_PARTITION_TOOL)" "$(NATIVE_CLI_PARTITION)" "$(NATIVE_CLI_PARTITIONS)" $(NATIVE_CLI_CI_WORK)),$(error Invalid or empty CLI CI partition)),$(NATIVE_CLI_WORK))
NATIVE_INTEROP_SELECTED = $(if $(NATIVE_INTEROP_CI),$(or $(shell $(PYTHON) "$(CI_PARTITION_TOOL)" "$(NATIVE_INTEROP_PARTITION)" "$(NATIVE_INTEROP_PARTITIONS)" $(NATIVE_INTEROP_CI_WORK)),$(error Invalid or empty native CI partition)),$(NATIVE_INTEROP_WORK))

.SECONDEXPANSION:
test-stage-2-utilities: $$(UTILITY_SELECTED)
test-stage-2-native-cli: $$(NATIVE_CLI_SELECTED)
test-stage-2-interop-native: $$(NATIVE_INTEROP_SELECTED)

# Reaching these wrappers indirectly still loads the real goal's tagged manifests in the child Make.
.PHONY: test-stage-2-utilities-ci test-stage-2-native-cli-ci test-stage-2-interop-native-ci
test-stage-2-utilities-ci:
	+$(MAKE) UTILITY_CI=1 test-stage-2-utilities

test-stage-2-native-cli-ci:
	+$(MAKE) NATIVE_CLI_CI=1 test-stage-2-native-cli

test-stage-2-interop-native-ci:
	+$(MAKE) NATIVE_INTEROP_CI=1 test-stage-2-interop-native
