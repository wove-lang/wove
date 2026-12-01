// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "oracle.h"
#include <limits.h>

// Print the actual native state only when acquisition established readable settings.
static void observe_status(const char *event, int status, int saved_errno, const struct termios *settings) {
	printf("{\"event\":\"%s\",\"status\":%d,\"errno\":%d", event, status, saved_errno);
	if (settings) {
		printf(",\"input\":%llu,\"output\":%llu,\"iflag\":%llu,\"oflag\":%llu,\"cflag\":%llu,\"lflag\":%llu,\"cc\":\"",
			(unsigned long long)cfgetispeed(settings), (unsigned long long)cfgetospeed(settings),
			(unsigned long long)settings->c_iflag, (unsigned long long)settings->c_oflag,
			(unsigned long long)settings->c_cflag, (unsigned long long)settings->c_lflag);
		for (size_t index = 0; index < sizeof settings->c_cc; ++index) printf("%02x", (unsigned)settings->c_cc[index]);
		printf("\"");
	}
	puts("}");
}

// Keep native logical speed results and errno separate from settings serialization.
static void observe_speed(const char *event, speed_t value, int saved_errno) {
	printf("{\"event\":\"%s\",\"value\":%llu,\"errno\":%d}\n", event, (unsigned long long)value, saved_errno);
}

// Report actual private allocation/restoration/descriptor outcomes without prescribing platform errno values.
static void observe_cleanup(const char *event, bool present) {
	printf("{\"event\":\"%s\",\"present\":%d,\"live\":%d,\"drops\":%d,\"restores\":%d,\"bad_cleanup\":%d}\n",
		event, present, fixture_live_count, fixture_drop_count, fixture_restore_count, fixture_bad_cleanup_count);
}

// Observe one local mutation from the same acquired snapshot, including native failure and deferred validation.
static void observe_setter(const struct termios *original, int which, speed_t speed, const char *event) {
	struct termios settings = *original;
	errno = ERANGE;
	int status;
	switch (which) {
	case 0: status = cfsetispeed(&settings, speed); break;
	case 1: status = cfsetospeed(&settings, speed); break;
#if FIXTURE_TERMIOS_EXTENSIONS
	case 2: status = cfsetspeed(&settings, speed); break;
#endif
	default: return;
	}
	int saved_errno = errno;
	observe_status(event, status, saved_errno, &settings);
}

// Exercise only newly acquired private PTYs; no process adopts a controlling terminal.
int main(void) {
	fixture_settings_context *partial = fixture_new(1, false);
	observe_cleanup("partial-setup", partial != NULL);
	fixture_drop(partial);
	fixture_settings_context *context = fixture_new(0, true);
	observe_cleanup("setup", context != NULL);
	if (!context) return 1;
	int fd = fixture_fd(context, 0);
	struct termios settings = {0};
	errno = ERANGE;
	int status = tcgetattr(fd, &settings);
	int saved_errno = errno;
	observe_status("tcgetattr", status, saved_errno, status == 0 ? &settings : NULL);
	if (status != 0) {
		fixture_drop(context);
		observe_cleanup("failed-acquisition", false);
		return 2;
	}
	struct termios original = settings;
	errno = ERANGE;
	speed_t input = cfgetispeed(&settings);
	saved_errno = errno;
	observe_speed("cfgetispeed", input, saved_errno);
	errno = ERANGE;
	speed_t output = cfgetospeed(&settings);
	saved_errno = errno;
	observe_speed("cfgetospeed", output, saved_errno);
	for (int which = 0; which < 3; ++which) {
		const char *name = which == 0 ? "cfsetispeed" : which == 1 ? "cfsetospeed" : "cfsetspeed";
		char event[64];
		snprintf(event, sizeof event, "%s-valid", name);
		observe_setter(&original, which, B9600, event);
		snprintf(event, sizeof event, "%s-zero", name);
		observe_setter(&original, which, B0, event);
		snprintf(event, sizeof event, "%s-invalid", name);
		observe_setter(&original, which, fixture_bad_speed(), event);
	}
#if FIXTURE_TERMIOS_EXTENSIONS
	observe_setter(&original, 2, (speed_t)9600, "cfsetspeed-numeric");
	errno = ERANGE;
	cfmakeraw(&settings);
	saved_errno = errno;
	observe_status("cfmakeraw", 0, saved_errno, &settings);
#else
	puts("{\"event\":\"extensions\",\"available\":false}");
#endif
	const int actions[] = { TCSANOW, TCSADRAIN, TCSAFLUSH };
	for (size_t index = 0; index < sizeof actions / sizeof actions[0]; ++index) {
		int action = actions[index];
		errno = ERANGE;
		status = tcsetattr(fd, action, &settings);
		saved_errno = errno;
		char event[64];
		snprintf(event, sizeof event, "tcsetattr-action-%d", action);
		observe_status(event, status, saved_errno, NULL);
	}
	errno = ERANGE;
	status = tcgetattr(fd, &settings);
	saved_errno = errno;
	observe_status("readback", status, saved_errno, status == 0 ? &settings : NULL);
	for (int kind = -1; kind < 2; kind += 2) {
		int selected = fixture_fd(context, kind);
		struct termios failed = {0};
		errno = ERANGE;
		status = tcgetattr(selected, &failed);
		saved_errno = errno;
		observe_status(kind < 0 ? "get-invalid-fd" : "get-nonterminal", status, saved_errno, NULL);
		errno = ERANGE;
		status = tcsetattr(selected, TCSANOW, &original);
		saved_errno = errno;
		observe_status(kind < 0 ? "set-invalid-fd" : "set-nonterminal", status, saved_errno, NULL);
	}
	errno = ERANGE;
	status = tcsetattr(fd, INT_MAX, &original);
	saved_errno = errno;
	observe_status("set-invalid-action", status, saved_errno, NULL);
	errno = ERANGE;
	status = tcsetattr(fd, TCSAFLUSH, &original);
	saved_errno = errno;
	observe_status("restore", status, saved_errno, NULL);
	fixture_drop(context);
	observe_cleanup("cleanup", false);
	return fixture_clean(2, 3) ? 0 : 3;
}
