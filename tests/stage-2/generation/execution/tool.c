/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <sys/stat.h>
#include <unistd.h>

/* Record a complete NUL-terminated field without interpreting its bytes. */
static void field(FILE *stream, const char *text) {
	fwrite(text, 1, strlen(text) + 1, stream);
}

/* Observe the command's actual transport, identity, arguments and side effects. */
int main(int argc, char **argv) {
	if (argc < 6) return 90;
	FILE *receipt = fopen(argv[1], "wb");
	if (!receipt) return 91;
	/* Argument boundaries, including configured argv[0], remain exact. */
	for (int i = 0; i < argc; ++i) field(receipt, argv[i]);
	fclose(receipt);
	char path[4096], cwd[4096];
	snprintf(path, sizeof(path), "%s.environment", argv[1]);
	FILE *environment = fopen(path, "wb");
	if (!environment || !getcwd(cwd, sizeof(cwd))) return 92;
	field(environment, cwd);
	field(environment, getenv("WOVE_EXECUTION_CONTROL"));
	field(environment, getenv("CC_PRINT_OPTIONS"));
	field(environment, getenv("CC_PRINT_OPTIONS_FILE"));
	struct stat errors;
	if (fstat(2, &errors)) return 93;
	snprintf(path, sizeof(path), "%llu %llu %ld", (unsigned long long)errors.st_dev,
		(unsigned long long)errors.st_ino, (long)getpid());
	field(environment, path);
	fclose(environment);
	FILE *jobs = fopen(getenv("CC_PRINT_OPTIONS_FILE"), "wb");
	if (!jobs) return 94;
	fclose(jobs);
	FILE *output = fopen(argv[2], "wb");
	if (!output) return 95;
	fputs("native stage side effect", output);
	fclose(output);
	int status = (int)strtol(argv[3], NULL, 10);
	int compile = strstr(argv[2], "/object-0.o") != NULL;
	int verbose = !compile || status != 0 || getenv("WOVE_EXECUTION_WAIT_FAILURE");
	if (verbose) fputs("child stderr\n", stderr);
	fflush(stderr);
	unsigned long count = strtoul(argv[4], NULL, 10);
	/* Ordinary output crosses the public relay limit without losing private bytes. */
	for (unsigned long i = 0; verbose && i < count; ++i) fputc('x', stdout);
	if (verbose) fputc('\n', stdout);
	if (compile) fputs("digraph \"dependencies\" {\n}\n", stdout);
	fflush(stdout);
	if (status < 0) raise(-status);
	return status;
}
