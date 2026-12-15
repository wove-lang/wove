// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// This fixture intentionally tests the Python seed's C ABI and raw record storage.
// General scanner, source and graph assertions use the final Wove transport.
#define _GNU_SOURCE 1
#define _DARWIN_C_SOURCE 1
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define main wove_fixture_main
#include "source-abi.c"
#undef main

_Static_assert(_Generic(&wove_fixture_main, int (*)(int, char **): 1, default: 0), "source probe entry type");
_Static_assert(_Generic(&source_offset, uint32_t (*)(wvrt_slice): 1, default: 0), "source offset type");
_Static_assert(_Generic(&source_kind, uint32_t (*)(wvrt_slice): 1, default: 0), "source kind type");
_Static_assert(_Generic(&scan_token, Token (*)(wvrt_slice, uint32_t): 1, default: 0), "scan token type");
_Static_assert(_Generic(&admit_source, BytePosition (*)(wvrt_slice): 1, default: 0), "source admission type");
_Static_assert(_Generic(&decode_string, DecodeResult (*)(wvrt_slice, Token, wvrt_mut_slice): 1,
	default: 0), "source decoder type");
_Static_assert(_Generic(&source_module_count, int32_t (*)(ModuleRead): 1, default: 0),
	"module declaration count type");
_Static_assert(_Generic(&source_module_error, uint32_t (*)(ModuleRead): 1, default: 0),
	"module error code type");
_Static_assert(_Generic(((Token){0}).wv_field_1, uint32_t: 1, default: 0), "token start type");
_Static_assert(_Generic(((Token){0}).wv_field_2, uint32_t: 1, default: 0), "token end type");
_Static_assert(_Generic(((Token){0}).wv_field_3, uint32_t: 1, default: 0), "token error code type");


// Inspect object representations only here, where the generated seed C ABI is the subject.
static int guarded(const void *storage, size_t width) {
	const unsigned char *bytes = storage;
	for (size_t index = 0; index < width; ++index) {
		if (bytes[index] != 0xa5) return 0;
	}
	return 1;
}

// Keep padding canaries for unused source rows and selected-declaration rows.
static int record_representations(wvrt_slice input) {
	const FormCheck checked = check_source_form(input);
	const uint32_t rows = checked.wv_field_0;
	const uint32_t semantic_rows = semantic_tree_rows(checked);
	if (checked.wv_field_3 != 0 || rows < 1 || semantic_rows < rows || semantic_rows >= INT32_MAX) return 0;
	const int32_t capacity = (int32_t)semantic_rows + 1;
	const size_t width = (size_t)capacity * sizeof(SourceNode);
	SourceNode *nodes = malloc(width);
	SelectedDeclaration *declarations = malloc(3 * sizeof(*declarations));
	int valid = 0;
	if (nodes == NULL || declarations == NULL) goto done;
	const wvrt_mut_slice output = {nodes, capacity, sizeof(*nodes)};
	memset(nodes, 0xa5, width);
	FormCheck built = build_source_tree(input, checked, output);
	if (built.wv_field_3 != 0 || built.wv_field_0 != rows ||
			!guarded(nodes + rows, width - (size_t)rows * sizeof(*nodes))) goto done;
	memset(nodes, 0xa5, width);
	built = build_source_tree(input, checked, (wvrt_mut_slice){nodes, (int32_t)rows - 1, sizeof(*nodes)});
	if (built.wv_field_3 != 11 || !guarded(nodes, width)) goto done;
	memset(nodes, 0xa5, width);
	built = build_semantic_tree(input, checked, output);
	if (built.wv_field_3 != 0 || built.wv_field_0 != semantic_rows ||
			!guarded(nodes + semantic_rows, width - (size_t)semantic_rows * sizeof(*nodes))) goto done;
	memset(nodes, 0xa5, width);
	built = build_semantic_tree(input, checked,
		(wvrt_mut_slice){nodes, (int32_t)semantic_rows - 1, sizeof(*nodes)});
	if (built.wv_field_3 != 11 || !guarded(nodes, width)) goto done;
	memset(nodes, 0xa5, width);
	built = build_source_tree(input, checked, output);
	if (built.wv_field_3 != 0) goto done;
	const wvrt_slice tree = {nodes, (int32_t)built.wv_field_0, sizeof(*nodes)};
	built = check_source_metadata(input, built, tree);
	if (built.wv_field_3 != 0) goto done;
	const SelectionContext context = default_selection(0);
	const wvrt_slice flags = {0};
	memset(declarations, 0xa5, 3 * sizeof(*declarations));
	// Named Wove selectors keep these semantic checks independent of private record ordinals.
	ModuleRead selected = read_module_for_target(input, tree, built, context,
		(wvrt_mut_slice){declarations, 0, sizeof(*declarations)}, flags);
	if (source_module_error(selected) != 16 || source_module_count(selected) != 0 ||
			!guarded(declarations, 3 * sizeof(*declarations))) goto done;
	memset(declarations, 0xa5, 3 * sizeof(*declarations));
	selected = read_module_for_target(input, tree, built, context,
		(wvrt_mut_slice){declarations, 1, sizeof(*declarations)}, flags);
	if (source_module_error(selected) != 16 || source_module_count(selected) != 1 ||
			!guarded(declarations + 1, 2 * sizeof(*declarations))) goto done;
	memset(declarations, 0xa5, 3 * sizeof(*declarations));
	selected = read_module_for_target(input, tree, built, context,
		(wvrt_mut_slice){declarations, 3, sizeof(*declarations)}, flags);
	valid = source_module_error(selected) == 0 && source_module_count(selected) == 2 &&
		guarded(declarations + 2, sizeof(*declarations));
done:
	free(declarations);
	free(nodes);
	return valid;
}

// Read the checked-in ABI input rather than embedding a second Wove program in C.
static unsigned char *read_input(const char *path, uint32_t *length) {
	FILE *file = fopen(path, "rb");
	if (file == NULL) return NULL;
	long size = fseek(file, 0, SEEK_END) == 0 ? ftell(file) : -1;
	if (size < 0 || (uintmax_t)size > UINT32_MAX || fseek(file, 0, SEEK_SET) != 0) {
		fclose(file);
		return NULL;
	}
	unsigned char *bytes = malloc(size == 0 ? 1 : (size_t)size);
	if (bytes != NULL && fread(bytes, 1, (size_t)size, file) != (size_t)size) {
		free(bytes);
		bytes = NULL;
	}
	fclose(file);
	*length = (uint32_t)size;
	return bytes;
}

// Retain the seed entry ABI and raw storage checks as an explicitly named stage test.
int main(int argc, char **argv) {
	if (argc != 2 || wove_fixture_main(argc, argv) != 0) return EXIT_FAILURE;
	uint32_t length;
	unsigned char *bytes = read_input(argv[1], &length);
	if (bytes == NULL) return EXIT_FAILURE;
	const int valid = record_representations((wvrt_slice){bytes, length, sizeof(*bytes)});
	free(bytes);
	if (!valid) fputs("seed source record ABI canary failed\n", stderr);
	return valid ? EXIT_SUCCESS : EXIT_FAILURE;
}
