// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

@integer-result@int @integer-result-end@
@integer-call@(arg);
}
@integer-call-end@
@opaque-result@void *@opaque-result-end@
@opaque-input@(void *arg) {
    @opaque-input-end@
@opaque-call@(arg);
    return NULL;
}
@opaque-call-end@
@index@, uint32_t wvrt_index@index-end@
@shared@*(const wvrt_slice *)@shared-end@
@view@(*(const wvrt_mut_slice *)@view-end@
@position@), wvrt_index@position-end@
@definition@static __attribute__((unused)) @definition-end@
@body@{
@body-end@
@guard@wvrt_check_c_handle(@guard-end@
@return@return @return-end@
@end@);
}
@end-end@

@exchange-start@/* Bind the concrete receiver and the layout of its owned arrays together. */
static bool @exchange-start-end@
@exchange-type@(wvrt_exchange *owner, void *peer, wvrt_exchange_action action) {
	typedef @exchange-type-end@
@exchange-id@ wvrt_payload;
	const uint32_t identity = @exchange-id-end@
@exchange-fields@;
	static const size_t fields[] = {@exchange-fields-end@
@exchange-field@offsetof(wvrt_payload, @exchange-field-end@
@exchange-body@};
	const size_t count = sizeof fields / sizeof fields[0];
	/* Bind the operation only after all replacement arrays are ready. */
	if (action == WVRT_EXCHANGE_PREPARE) {
		if (!peer || owner->storage || !wvrt_exchange_prepare(owner, peer, sizeof(wvrt_payload), fields, count)) return false;
		owner->identity = identity;
		owner->adapter = @exchange-body-end@
@exchange-check@;
		return true;
	}
	if (!owner->storage || owner->identity != identity) return false;
	wvrt_payload *stored = owner->storage;
	/* Collection can use a different call site with the same concrete type. */
	if (action == WVRT_EXCHANGE_SWAP) {
		if (!peer) return false;
		wvrt_payload *outside = peer;
		wvrt_payload temporary = *outside;
		*outside = *stored;
		*stored = temporary;
		return true;
	}
	if (owner->adapter != @exchange-check-end@
@exchange-run@) return false;
	/* Only the original producer may invoke or retire the retained value. */
	if (action == WVRT_EXCHANGE_INVOKE) {
		@exchange-run-end@
@exchange-close@(stored);
		return true;
	}
	if (action != WVRT_EXCHANGE_DROP) return false;
	wvrt_exchange_drop(owner, fields, count);
	return true;
}
@exchange-close-end@
