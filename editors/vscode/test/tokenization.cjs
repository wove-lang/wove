// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const textmate = require('vscode-textmate');
const oniguruma = require('vscode-oniguruma');

// Keep the real tokenizer's source offsets and rule stack across multiline fixtures.
function tokenize(grammar, source) {
	const tokens = [];
	let stack = textmate.INITIAL;
	let offset = 0;
	for (const line of source.split('\n')) {
		const result = grammar.tokenizeLine(line, stack);
		for (const token of result.tokens) {
			tokens.push({ start: offset + token.startIndex, end: offset + token.endIndex, scopes: token.scopes });
		}
		stack = result.ruleStack;
		offset += line.length + 1;
	}
	return tokens;
}

// Locate only manifest-owned text anchors; syntax interpretation belongs to TextMate.
function checkScope(source, tokens, expected) {
	let start = -1;
	for (let index = 0; index <= (expected.occurrence || 0); index += 1) {
		start = source.indexOf(expected.needle, start + 1);
		assert.notEqual(start, -1, `missing fixture anchor ${expected.needle}`);
	}
	start += expected.offset || 0;
	const end = start + (expected.length || expected.needle.length);
	const selected = tokens.filter(token => token.end > start && token.start < end);
	assert.ok(selected.length, `no token at ${expected.needle}`);
	let covered = start;
	for (const token of selected) {
		assert.ok(token.start <= covered, `uncovered fixture span at ${covered}`);
		for (const scope of expected.scopes || []) {
			assert.ok(token.scopes.includes(scope), `${JSON.stringify(expected)}: ${JSON.stringify(token)}`);
		}
		for (const scope of expected.notScopes || []) {
			assert.ok(!token.scopes.includes(scope), `${JSON.stringify(expected)}: ${JSON.stringify(token)}`);
		}
		covered = Math.max(covered, token.end);
	}
	assert.ok(covered >= end, `incomplete fixture span at ${expected.needle}`);
}

// Load the extension grammar through the official VS Code TextMate and Oniguruma implementations.
async function main() {
	const grammarPath = path.resolve(process.argv[2] || path.join(__dirname, '../syntaxes/wove.tmLanguage.json'));
	const raw = textmate.parseRawGrammar(fs.readFileSync(grammarPath, 'utf8'), grammarPath);
	const wasm = fs.readFileSync(require.resolve('vscode-oniguruma/release/onig.wasm'));
	await oniguruma.loadWASM(wasm.buffer.slice(wasm.byteOffset, wasm.byteOffset + wasm.byteLength));
	const registry = new textmate.Registry({
		onigLib: Promise.resolve({
			createOnigScanner: patterns => new oniguruma.OnigScanner(patterns),
			createOnigString: value => new oniguruma.OnigString(value),
		}),
		loadGrammar: async scope => scope === raw.scopeName ? raw : null,
	});
	const grammar = await registry.loadGrammar('source.wove');
	const manifest = fs.readFileSync(path.join(__dirname, 'cases.jsonc'), 'utf8');
	const cases = JSON.parse(manifest.split('\n').filter(line => !line.trimStart().startsWith('//')).join('\n'));
	let failures = 0;
	for (const fixture of cases) {
		try {
			const tokens = tokenize(grammar, fixture.source);
			for (const expected of fixture.expect) checkScope(fixture.source, tokens, expected);
			console.log(`PASS ${fixture.name}`);
		} catch (error) {
			failures += 1;
			console.error(`FAIL ${fixture.name}: ${error.message}`);
		}
	}
	registry.dispose();
	assert.equal(failures, 0, `${failures} tokenization cases failed`);
	console.log(`${cases.length} TextMate tokenization cases passed`);
}

main().catch(error => { console.error(error.message); process.exitCode = 1; });
