# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Lower the trusted loader's retained-worker forms through the runtime ABI."""

from dataclasses import dataclass

from syntax import SourceError, form, identifier


@dataclass(frozen=True)
class WorkerType:
	family: str
	result: object = None


POOL = WorkerType("pool")
SUBMISSION = WorkerType("submission")
PERMIT = WorkerType("permit")

C_TYPES = {
	"pool": "WvrtWorkerPool *",
	"submission": "WvrtWorkerPool *const *",
	"permit": "WvrtWorkerPermit *",
	"receipt": "wvrt_worker_receipt *",
	"queue": "wvrt_array *",
}

DROPS = {
	"pool": "wvrt_worker_pool_drop",
	"permit": "wvrt_worker_permit_drop",
	"receipt": "wvrt_worker_receipt_drop",
	"queue": "wvrt_worker_queue_drop",
}


# Forward the original owner's slot, including through another shared formal.
def borrow_submission(emitter, node):
	from compiler import shared_borrow_form

	node = shared_borrow_form(node)
	target, = form(node, "&", 1).operands
	value = emitter.binding(target).value
	# A forwarded capability already points at the original owner slot.
	if value.kind == SUBMISSION:
		address = value.c
	elif value.kind == POOL:
		address = f"&({value.c})"
	else:
		raise SourceError(target.line)
	return emitter.temporary(SUBMISSION, address)


# Retain a selected nominal handler and its existing recursive record drops.
def select_handler(emitter, node):
	from compiler import Function, Record, owns
	handler = emitter.functions.get(identifier(node))
	# The loader's trusted endpoints are ordinary records passed and returned by value.
	if not isinstance(handler, Function) or len(handler.params) != 1:
		raise SourceError(node.line)
	job = handler.params[0][1]
	# Other worker endpoint shapes are outside this bootstrap slice.
	if (not isinstance(job, Record) or job.native
		or not isinstance(handler.result, Record) or handler.result.native):
		raise SourceError(node.line)
	emitter.workers[handler.c_name] = handler
	# Box cleanup uses the same destructor as an owning record array slot.
	for record in (job, handler.result):
		# Copyable records need no generated recursive drop helper.
		if owns(record):
			emitter.owned_slots.add(record)
	return handler


# Select only the runtime operations used by the retained loader executor.
def expression(emitter, node):
	from compiler import BOOL, I32, U32, VOID, c_type

	tag = node.tag
	site = f"-1, {node.line}, {node.line}"
	# Both lazy limits retain their complete unsigned range and source order.
	if tag == "worker:open-lazy-pool":
		threads, capacity = form(node, arity=2).operands
		threads = emitter.typed(threads, U32)
		capacity = emitter.typed(capacity, U32)
		return emitter.temporary(POOL, f"wvrt_worker_pool_open_lazy({threads.c}, {capacity.c})")
	# Admission borrows the actual pool; closing keeps the lexical owner for cleanup.
	if tag in ("worker:reserve-wait", "worker:try-close"):
		target, = form(node, arity=1).operands
		pool = emitter.binding(target).value
		closing = tag == "worker:try-close"
		allowed = (POOL,) if closing else (POOL, SUBMISSION)
		# A submission formal is a pointer to the original owner, never a copied owner.
		if pool.kind not in allowed:
			raise SourceError(target.line)
		value = f"*({pool.c})" if pool.kind == SUBMISSION else pool.c
		operation = "close" if closing else "reserve_wait"
		return emitter.temporary(BOOL if closing else PERMIT, f"wvrt_worker_pool_{operation}({value})")
	# The queue's known handler supplies its nominal result without another lookup at join.
	if tag == "worker:receipt-queue":
		target, = form(node, arity=1).operands
		handler = select_handler(emitter, target)
		return emitter.temporary(WorkerType("queue", handler.result), f"wvrt_worker_queue_at_span({site})")
	# Validate and transfer the permit before evaluating the owned job.
	if tag == "worker:spawn-on":
		target, permit, job = form(node, arity=3).operands
		handler = select_handler(emitter, target)
		permit = emitter.typed(permit, PERMIT)
		job = emitter.typed(job, handler.params[0][1])
		kind = c_type(job.kind)
		call = (f"wvrt_worker_spawn_on_record_at_span(wv_seed_worker_{handler.c_name}, {permit.c}, "
			f"&{job.c}, sizeof({kind}), _Alignof({kind}), {drop_argument(job.kind)}, {site})")
		return emitter.temporary(WorkerType("receipt", handler.result), call)
	# Fallible pooled admission uses the ordinary empty-or-original-job enum contract.
	if tag == "worker:try-spawn-on":
		from compiler import Record, copyable

		target, queue_node, outcome_node, permit_node, job_node = form(node, arity=5).operands
		handler = select_handler(emitter, target)
		queue = emitter.binding(queue_node)
		outcome = emitter.records.get(identifier(outcome_node))
		job_type = handler.params[0][1]
		# The seed needs only the copyable PID record; owning outcomes stay outside this slice.
		if (not queue.writable or queue.value.kind != WorkerType("queue", handler.result)
			or not isinstance(outcome, Record) or outcome.worker_variants is None
			or len(outcome.worker_variants) != 2 or "payload" not in outcome.fields
			or outcome.fields["payload"].kind is not job_type or not copyable(job_type)):
			raise SourceError(node.line)
		permit = emitter.typed(permit_node, PERMIT)
		job = emitter.typed(job_node, job_type)
		kind = c_type(job.kind)
		accepted = emitter.temporary(BOOL,
			f"wvrt_worker_try_spawn_on_at_span({queue.value.c}, {permit.c}, NULL, wv_seed_worker_{handler.c_name}, "
			f"&{job.c}, sizeof({kind}), _Alignof({kind}), {site})")
		rejected = next(index for index, (_, payload) in enumerate(outcome.worker_variants) if payload)
		return emitter.temporary(outcome,
			f"({c_type(outcome)}){{.wv_tag = {accepted.c} ? {1-rejected} : {rejected}, .wv_job = {job.c}}}")
	# Ready access borrows the same pool owner or forwarded capability used for admission.
	if tag in ("worker:has-ready", "worker:pop-ready"):
		pool_node, queue_node = form(node, arity=2).operands
		pool = emitter.binding(pool_node).value
		queue = emitter.binding(queue_node)
		if (pool.kind not in (POOL, SUBMISSION) or not isinstance(queue.value.kind, WorkerType)
			or queue.value.kind.family != "queue" or (tag == "worker:pop-ready" and not queue.writable)):
			raise SourceError(node.line)
		pool_c = f"*({pool.c})" if pool.kind == SUBMISSION else pool.c
		operation = "has_ready" if tag == "worker:has-ready" else "pop_ready"
		kind = BOOL if tag == "worker:has-ready" else WorkerType("receipt", queue.value.kind.result)
		return emitter.temporary(kind, f"wvrt_worker_queue_{operation}_at_span({pool_c}, {queue.value.c}, {site})")

	# Queue mutation operates on the original owning slot and consumes a moved receipt.
	if tag == "worker:push":
		target, receipt = form(node, arity=2).operands
		queue = emitter.binding(target).value
		# The seed needs only the loader's named mutable receipt queue.
		if not isinstance(queue.kind, WorkerType) or queue.kind.family != "queue":
			raise SourceError(target.line)
		receipt = emitter.typed(receipt, WorkerType("receipt", queue.kind.result))
		return emitter.call_result(VOID, f"wvrt_worker_queue_push_at_span(&{queue.c}, {receipt.c}, {site})")
	# Joining takes the receipt slot; popping transfers the oldest queue-owned receipt.
	if tag in ("worker:len", "worker:pop-front", "worker:join"):
		target, = form(node, arity=1).operands
		value = emitter.binding(target).value
		family = "receipt" if tag == "worker:join" else "queue"
		# Result identity is carried by the receipt or queue selected at admission.
		if not isinstance(value.kind, WorkerType) or value.kind.family != family:
			raise SourceError(target.line)
		# Queue lengths use the same signed count representation as native Stage 2 emission.
		if tag == "worker:len":
			return emitter.temporary(I32, f"{value.c}->wvrt_length")
		# Popping transfers a receipt but leaves the queue owner live.
		if tag == "worker:pop-front":
			return emitter.temporary(WorkerType("receipt", value.kind.result),
				f"wvrt_worker_queue_pop_front_at_span({value.c}, {site})")
		result = value.kind.result
		return emitter.temporary(result,
			f"WVRT_WORKER_UNPACK({c_type(result)}, wvrt_worker_join_at_span(&{value.c}, {site}))")
	raise SourceError(node.line)


# Reuse the nominal seed record destructor when a boxed value is abandoned.
def drop_argument(record):
	from compiler import owns
	return f"wv_seed_worker_drop_{record.c_name}" if owns(record) else "NULL"


# Emit one erased transport adapter for each actual selected handler.
def adapters(workers):
	from compiler import c_type, owns
	# Programs without the loader's worker forms retain their original C output.
	if not workers:
		return []
	lines = ["WVRT_DECLARE_RECORD_WORKERS()", ""]
	drops = {}
	# Nominal record identity prevents aliases from producing duplicate callbacks.
	for handler in workers.values():
		# Each endpoint can contribute its own nominal owning layout.
		for record in (handler.params[0][1], handler.result):
			# Copyable endpoints pass a null destructor instead.
			if owns(record):
				drops[record.c_name] = record
	# All complete layouts and recursive drop helpers precede these callbacks.
	for name in drops:
		lines.append(f"WVRT_DEFINE_WORKER_DROP(wv_seed_worker_drop_{name}, {name}, {name}_drop)")
	# The callee owns the unboxed job and transfers its returned record into the result box.
	for handler in workers.values():
		job = c_type(handler.params[0][1])
		result = c_type(handler.result)
		lines.extend([
			f"static __attribute__((unused)) wvrt_array *wv_seed_worker_{handler.c_name}(wvrt_array *job, int32_t file, uint32_t start, uint32_t end) {{",
			f"    return WVRT_WORKER_PACK({result}, {handler.c_name}(WVRT_WORKER_UNPACK({job}, job)), {drop_argument(handler.result)}, file, start, end);",
			"}", "",
		])
	return lines
