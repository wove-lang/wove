// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "wove_runtime.h"

#include <inttypes.h>
#include <stdio.h>

#undef main

int wove_emitted_main(int argc, char **argv);
uint32_t wgf_MvM0rHueJ5t2fadVThlJG3Z7GONSY2WWuxvhhkAYk9tbDfN00000002666e00000003616464E(uint32_t, uint32_t);
uint32_t wgf_MvM0rHueJ5t2fadVThlJG3Z7GONSY2WWuxvhhkAYk9tbDfN00000002666e000000087375627472616374E(uint32_t, uint32_t);
uint32_t wgf_MvM0rHueJ5t2fadVThlJG3Z7GONSY2WWuxvhhkAYk9tbDfN00000002666e0000000b6f7264657265645f616464E(wvrt_mut_slice);
uint32_t wgf_MvM0rHueJ5t2fadVThlJG3Z7GONSY2WWuxvhhkAYk9tbDfN00000002666e000000106f7264657265645f7375627472616374E(wvrt_mut_slice);

// Report the full-width wrap results and count the effects of each operand.
int main(int argc, char **argv) {
	uint8_t add_state = 0;
	uint8_t sub_state = 0;
	const wvrt_mut_slice addition = {&add_state, 1, sizeof add_state};
	const wvrt_mut_slice subtraction = {&sub_state, 1, sizeof sub_state};
	const uint32_t ordered_add = wgf_MvM0rHueJ5t2fadVThlJG3Z7GONSY2WWuxvhhkAYk9tbDfN00000002666e0000000b6f7264657265645f616464E(addition);
	const uint32_t ordered_subtract = wgf_MvM0rHueJ5t2fadVThlJG3Z7GONSY2WWuxvhhkAYk9tbDfN00000002666e000000106f7264657265645f7375627472616374E(subtraction);
	return printf("%d %" PRIu32 " %" PRIu32 " %" PRIu32 " %" PRIu32 " %" PRIu32 " %" PRIu32 " %u %u\n",
		wove_emitted_main(argc, argv), wgf_MvM0rHueJ5t2fadVThlJG3Z7GONSY2WWuxvhhkAYk9tbDfN00000002666e00000003616464E(UINT32_MAX, 1), wgf_MvM0rHueJ5t2fadVThlJG3Z7GONSY2WWuxvhhkAYk9tbDfN00000002666e000000087375627472616374E(0, 1),
		wgf_MvM0rHueJ5t2fadVThlJG3Z7GONSY2WWuxvhhkAYk9tbDfN00000002666e00000003616464E(INT32_MAX, 1), wgf_MvM0rHueJ5t2fadVThlJG3Z7GONSY2WWuxvhhkAYk9tbDfN00000002666e000000087375627472616374E(UINT32_MAX, INT32_MAX),
		ordered_add, ordered_subtract, (unsigned)add_state, (unsigned)sub_state) < 0;
}
