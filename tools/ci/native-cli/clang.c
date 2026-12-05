/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#define _POSIX_C_SOURCE 200809L
/* Darwin keeps advisory-lock declarations in its full native feature namespace. */
#if defined(__APPLE__)
#define _DARWIN_C_SOURCE 1
#endif

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

/* Read monotonic seconds independently of the frontend's process CPU. */
static double now(void) {
    struct timespec stamp;
    if (clock_gettime(CLOCK_MONOTONIC, &stamp)) exit(126);
    return (double)stamp.tv_sec + (double)stamp.tv_nsec / 1000000000.0;
}

/* Quote raw argv bytes without interpreting shell metacharacters. */
static void json_string(FILE *output, const char *value) {
    fputc('"', output);
    /* JSON escapes retain the exact argument boundaries in the observation. */
    for (const unsigned char *cursor = (const unsigned char *)value; *cursor; cursor++) {
        /* Control bytes and JSON delimiters need an escaped spelling. */
        if (*cursor < 32 || *cursor == '"' || *cursor == '\\') {
            fprintf(output, "\\u%04x", *cursor);
        } else {
            fputc(*cursor, output);
        }
    }
    fputc('"', output);
}

/* Separate emitted observations, preprocessing, validation and native compilation. */
static const char *category(int count, char **arguments) {
    const char *selected = "query";
    /* Specific observation flags take precedence over generic syntax-only flags. */
    for (int index = 1; index < count; index++) {
        const char *arg = arguments[index];
        if (strstr(arg, "-ast-dump-filter=wvpr_native_scalar_types_")) return "scalar-ast";
    }
    /* Preserve every remaining frontend invocation without guessing its source purpose. */
    for (int index = 1; index < count; index++) {
        const char *arg = arguments[index];
        if (!strcmp(arg, "-###")) return "target-query";
        if (!strcmp(arg, "-emit-llvm")) return "constant-oracle";
        if (strstr(arg, "-ast-dump=json")) return "declaration-ast";
        if (!strcmp(arg, "-ast-dump")) return "prototype-text";
        if (!strcmp(arg, "-dM")) return "macros";
        if (!strcmp(arg, "-M") || !strcmp(arg, "-MM")) return "dependencies";
        if (!strcmp(arg, "-E")) selected = "preprocess";
        if (!strcmp(arg, "-fsyntax-only")) return "syntax";
        if (!strcmp(arg, "-o") || !strcmp(arg, "-c")) selected = "native-build";
    }
    return selected;
}

/* Copy local C headers and sources needed by a frozen unit or its project include paths. */
static void capture_files(const char *source, const char *destination) {
    DIR *directory = opendir(source);
    if (!directory) exit(126);
    struct dirent *entry;
    /* The native staging unit keeps its generated C and runtime assets together. */
    while ((entry = readdir(directory))) {
        const char *extension = strrchr(entry->d_name, '.');
        if (!extension || (strcmp(extension, ".c") && strcmp(extension, ".h"))) continue;
        char *from = malloc(strlen(source) + strlen(entry->d_name) + 2);
        char *to = malloc(strlen(destination) + strlen(entry->d_name) + 2);
        if (!from || !to) exit(126);
        sprintf(from, "%s/%s", source, entry->d_name);
        sprintf(to, "%s/%s", destination, entry->d_name);
        FILE *input = fopen(from, "rb"), *output = fopen(to, "wb");
        if (!input || !output) exit(126);
        char buffer[16384];
        size_t bytes;
        /* Copy exact bytes without adding commands or flags to the measured child. */
        while ((bytes = fread(buffer, 1, sizeof(buffer), input))) {
        if (fwrite(buffer, 1, bytes, output) != bytes) exit(126);
        }
        if (ferror(input) || fclose(input) || fclose(output)) exit(126);
        free(from);
        free(to);
    }
    closedir(directory);
}

/* Preserve transient generated units before the compiler removes its staging directory. */
static char *capture_unit(int count, char **arguments, const char *kind) {
    const char *root = getenv("WOVE_PROFILE_CAPTURES");
    if (!root || strcmp(kind, "native-build")) return NULL;
    /* Only private main units need capture; ordinary repository inputs remain available. */
    for (int index = 1; index < count; index++) {
        const char *slash = strrchr(arguments[index], '/');
        if (!slash || strcmp(slash + 1, "main.c")) continue;
        size_t width = (size_t)(slash - arguments[index]);
        char *source = strndup(arguments[index], width);
        char *destination = malloc(strlen(root) + 64);
        if (!source || !destination) exit(126);
        sprintf(destination, "%s/%ld", root, (long)getpid());
        if (mkdir(destination, 0700)) exit(126);
        capture_files(source, destination);
        char *project = malloc(strlen(destination) + 9);
        char *working_directory = getcwd(NULL, 0);
        if (!project || !working_directory) exit(126);
        sprintf(project, "%s/project", destination);
        if (mkdir(project, 0700)) exit(126);
        capture_files(working_directory, project);
        free(project);
        free(working_directory);
        free(source);
        return destination;
    }
    return NULL;
}

/* Run the real frontend with inherited streams, then append one small locked record. */
int main(int count, char **arguments) {
    const char *program = getenv("WOVE_PROFILE_REAL_CLANG");
    const char *path = getenv("WOVE_FRONTEND_EVENTS");
    const char *context = getenv("WOVE_PROFILE_CONTEXT");
    if (!program || !path) return 126;
    const char *kind = category(count, arguments);
    char *capture = capture_unit(count, arguments, kind);
    char *working_directory = getcwd(NULL, 0);
    if (!working_directory) return 126;
    double start = now();
    pid_t child = fork();
    if (child < 0) return 126;
    /* The frontend receives the original operands and descriptors unchanged. */
    if (child == 0) {
        arguments[0] = (char *)program;
        execvp(program, arguments);
        _exit(127);
    }
    int status;
    /* Signals must not turn a successful child into a missing observation. */
    while (waitpid(child, &status, 0) < 0) {
        if (errno != EINTR) return 126;
    }
    double wall = now() - start;
    struct rusage usage;
    if (getrusage(RUSAGE_CHILDREN, &usage)) return 126;
    struct stat output_stamp;
    long long output_bytes = fstat(STDOUT_FILENO, &output_stamp) == 0 && S_ISREG(output_stamp.st_mode)
        ? (long long)output_stamp.st_size : -1;
    int result = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
    int descriptor = open(path, O_WRONLY | O_CREAT | O_APPEND, 0600);
    if (descriptor < 0 || flock(descriptor, LOCK_EX)) return 126;
    FILE *output = fdopen(descriptor, "a");
    if (!output) return 126;
    fprintf(output, "{\"kind\":\"frontend\",\"context\":%s,\"category\":", context ? context : "null");
    json_string(output, kind);
    fprintf(output, ",\"pid\":%ld,\"ppid\":%ld,\"target\":", (long)getpid(), (long)getppid());
    json_string(output, getenv("WOVE_OBS_TARGET") ? getenv("WOVE_OBS_TARGET") : "");
    fputs(",\"cwd\":", output);
    json_string(output, working_directory);
    fputs(",\"capture\":", output);
    if (capture) json_string(output, capture); else fputs("null", output);
    fputs(",\"argv\":[", output);
    /* Retain actual frontend operands, including private capture and generated-C paths. */
    for (int index = 1; index < count; index++) {
        if (index > 1) fputc(',', output);
        json_string(output, arguments[index]);
    }
    struct rusage own_usage;
    if (getrusage(RUSAGE_SELF, &own_usage)) return 126;
    double observer_cpu = own_usage.ru_utime.tv_sec + own_usage.ru_utime.tv_usec / 1000000.0
        + own_usage.ru_stime.tv_sec + own_usage.ru_stime.tv_usec / 1000000.0;
    fprintf(output, "],\"observer_cpu_seconds\":%.6f,\"start_monotonic\":%.9f,\"end_monotonic\":%.9f,\"wall_seconds\":%.9f,\"cpu_seconds\":%.6f,\"max_rss_kib\":%ld,\"stdout_file_bytes\":%lld,\"exit\":%d}\n",
        observer_cpu, start, start + wall, wall, usage.ru_utime.tv_sec + usage.ru_utime.tv_usec / 1000000.0
            + usage.ru_stime.tv_sec + usage.ru_stime.tv_usec / 1000000.0, usage.ru_maxrss, output_bytes, result);
    if (fflush(output) || flock(descriptor, LOCK_UN) || fclose(output)) return 126;
    return result;
}
