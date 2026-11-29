# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
from pathlib import Path

from certify import compare, Declined


# External C fixtures distinguish a complete split from lost storage and duplicated per-unit identities.
def main():
	fixtures = Path(__file__).resolve().parent / 'certificates'
	spec = json.loads('\n'.join(line for line in (fixtures / 'cases.jsonc').read_text().splitlines() if not line.startswith('//')))
	for case in spec['cases']:
		serial = (fixtures / case['serial']).read_text()
		parts = [(fixtures / name).read_text() for name in case['parts']]
		try:
			compare(serial, parts, spec['names'], set(case.get('callbacks', [])))
		except Declined as error:
			assert case.get('decline') and case['decline'] in str(error), (case['name'], str(error))
		else:
			assert 'decline' not in case, case['name']
		print(case['name'])


if __name__ == '__main__':
	main()
