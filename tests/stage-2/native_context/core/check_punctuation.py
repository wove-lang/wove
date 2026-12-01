# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import re
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

from check_lex import reference_tokens

# The oracle declares complete spellings independently of the implementation's byte dispatch.
OPERATORS = re.compile(rb'>>=|<<=|\.\.\.|->|\+\+|--|&&|\|\||<=|>=|==|!=|<<|>>|\+=|-=|\*=|/=|%=|&=|\|=|\^=|##')


# Match at an exact byte position, treating every unmatched or absent input as one byte.
def reference_width(source, start, end):
	match = OPERATORS.match(source, start, end)
	return match.end() - start if match else 1


# Cover all byte pairs plus every single-byte mutation of each three-byte operator.
def width_corpus():
	data = bytearray(value for first in range(256) for second in range(256) for value in (first, second))
	for operator in (b'<<=', b'>>=', b'...'):
		for position in range(3):
			for value in range(256):
				changed = bytearray(operator)
				changed[position] = value
				data.extend(changed)
	return bytes(data)


# Check every offset both in the full capture and as an independently bounded one-/two-byte tail.
def check_widths(program, directory):
	for name, data in [('empty', b''), ('bytes', width_corpus())]:
		path = directory / name
		path.write_bytes(data)
		result = subprocess.run([program, path], capture_output=True, text=True, timeout=30)
		assert result.returncode == 0 and not result.stderr, (name, result)
		actual = [tuple(int(word) for word in line.split('\t')) for line in result.stdout.splitlines()]
		expected = [(index, reference_width(data, index, min(index + 1, len(data))),
			reference_width(data, index, min(index + 2, len(data))), reference_width(data, index, len(data)))
			for index in range(len(data) + 1)]
		assert actual == expected, name


# The surrounding lexer retains its independent regex token kinds and exact UTF-8 byte spans.
def check_tokens(program, directory):
	cases = ['<<= >>= ... << <= >> >= -> -- -= ++ += && &= || |= == != *= /= %= ^= ##',
		'; () {} [] , : ? ~ . .. .... <<== >>== <== >== +++ --- &&& ||| #=',
		'.5 .5e+2 0x1.4p-8 u8"λ\\\"//" L\'\\n\' U"/* text */" /* } ; */ // <<\nname',
		'#pragma pack(push,1)\nint x;\n#pragma pack(pop)\n']
	for operator in ('<<=', '>>=', '...', '->', '++', '--', '&&', '||', '<=', '>=', '==', '!=',
		'<<', '>>', '+=', '-=', '*=', '/=', '%=', '&=', '|=', '^=', '##'):
		cases.extend(operator[:length] for length in range(1, len(operator) + 1))
	for index, source in enumerate(cases):
		path = directory / f'tokens-{index}'
		path.write_text(source)
		result = subprocess.run([program, path], capture_output=True, text=True, timeout=30)
		assert result.returncode == 0 and not result.stderr, (index, result)
		actual = [tuple(int(word) for word in line.split('\t')) for line in result.stdout.splitlines()]
		assert actual == reference_tokens(source), (index, actual, reference_tokens(source))


# Run bounded independent parity cases through the normal compiled fixture entry points.
def main():
	with TemporaryDirectory(prefix='wove-context-punctuation-') as temporary:
		directory = Path(temporary)
		check_widths(Path(sys.argv[1]).resolve(), directory)
		check_tokens(Path(sys.argv[2]).resolve(), directory)
	print('punctuation widths and token spans match independent regex oracles')


if __name__ == '__main__':
	main()
