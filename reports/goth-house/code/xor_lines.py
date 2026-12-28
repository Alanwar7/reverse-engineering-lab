import sys

lines = [line.strip() for line in sys.stdin if line.strip()]
if not lines:
    sys.exit(0)

print(lines[0])

for prev_hex, curr_hex in zip(lines, lines[1:]):
    prev_b = bytes.fromhex(prev_hex)
    curr_b = bytes.fromhex(curr_hex)
    n = min(len(prev_b), len(curr_b))
    print(bytes(prev_b[i] ^ curr_b[i] for i in range(n)).hex())
