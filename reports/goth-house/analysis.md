# Goth House — Reverse Engineering Report

## 1. Overview

- **Sample / challenge:** Goth House
- **Category:** Crackme / reverse-engineering challenge
- **Source:** https://crackmes.one/crackme/6a59546f055757d3df60fd53
- **Date analyzed:** 23 December 2026
- **Analysis type:** Static analysis and challenge execution for validation
- **Status:** Completed.

### Summary

Goth House is a 64-bit ELF challenge that prompts the user for a secret key. Reverse engineering revealed that the program requires a 17-character input and processes each character through a six-byte character-expansion operation, SHA-256 hashing, and a rolling XOR transformation. The transformed state is compared against 32-byte values stored in the executable.

A custom C program was used to generate candidate SHA-256 digests for lowercase letters. A Python script was then used to reverse the XOR relationship between the stored values and the rolling state. Matching the recovered digests against the generated lookup table revealed the secret key:

`buttercupcosplays`

The recovered key was entered into the original challenge, which returned the access-granted message.

## 2. Sample Identification

| Property | Value |
|---|---|
| Filename | `gothhouse` |
| SHA-256 | 89605fa4f6206e974920bc508130b77d5a8ab0492b23353fc20f7f0697ec2591 |
| File format | ELF |
| Architecture | x86-64 |
| Endianness | little-endian |
| Entry point | entry |
| Compiler / build information | GCC 14.2.0 (Debian 14.2.0-19) |

The challenge binary is not included in this report.

## 3. Lab Environment

- **Host OS:** Windows
- **Guest OS / VM:** Linux
- **Isolation controls:** Not recorded
- **Tools:** Ghidra; C compiler; Python
- **Snapshot / restore point:** Not recorded

The executable was run with the recovered key to validate the result. Record the operating system, tool versions, and any VM isolation settings if available.

## 4. Initial Reconnaissance

| Check | Command / method | Observation |
|---|---|---|
| File identification | `file gothhouse` | ELF executable |
| ELF metadata | `readelf -h gothhouse` | Not recorded |
| Hash | `sha256sum gothhouse` |  89605fa4f6206e974920bc508130b77d5a8ab0492b23353fc20f7f0697ec2591 |
| Strings | Ghidra strings / decompiler | Program prompts for a secret key and prints access-granted or access-denied messages |
| Imports / symbols | Ghidra analysis | SHA-256 routine is called by the validation logic |

## 5. Program Structure

The important validation routine performs the following operations:

1. Clears part of an input buffer and prints the challenge prompt.
2. Reads user input with `fgets`.
3. Calculates the input length and removes a trailing newline if present.
4. Requires an input length of `0x11` (17) characters.
5. Iterates over the 17 characters.
6. Expands each character into a six-byte sequence.
7. Calculates a SHA-256 digest of that sequence.
8. XORs the digest with a 32-byte state.
9. Compares the resulting state with a corresponding 32-byte block stored in the executable.
10. Prints an invalid-sequence message if a comparison fails; otherwise, prints the access-granted message after all iterations pass.

### Relevant decompiled operations

The supplied Ghidra screenshot shows these key operations:

- `input_length != 0x11`: enforces the 17-character length.
- `a = input[i]`: obtains the current input character.
- `sum_array[j] = (char)j + a`: creates the six-byte sequence.
- `SHA256(sum_array, 6, out_array)`: hashes the six bytes into a 32-byte output.
- `input[k] = input[k] ^ out_array[k]`: XORs the digest into the state buffer shown by the decompiler.
- `memcmp(input, &CompareMemoryBlock + i * 0x20, 0x20)`: compares 32 bytes against the corresponding stored block.

The exact function address and call relationships were not recorded.

## 6. Detailed Technical Analysis

### 6.1 Input and arguments

The program prompts for a secret key and reads it using `fgets`. It calculates the string length using `strlen` and removes the newline when one is present.

The program then checks whether the input length is exactly 17 bytes. Inputs of other lengths are rejected.

### 6.2 Character expansion and SHA-256

For each of the 17 input characters, the program constructs a six-byte array. If the current character is represented by byte value `c`, the array is:

```text
[c, c + 1, c + 2, c + 3, c + 4, c + 5]
```

For example, the character `d` produces:

```text
[d, e, f, g, h, i]
```

The six-byte array is passed to SHA-256, producing a 32-byte digest.

### 6.3 Rolling XOR and stored comparisons

The resulting 32-byte digest is XORed byte-by-byte with a 32-byte state. The result becomes the state used in the next character iteration. The program compares the state after each iteration with a 32-byte block in a stored comparison region.

The operation is reversible because XOR has the property:

```text
A XOR B = C
C XOR B = A
```

This property was used to work backwards from the stored comparison data and recover the individual digest values.

### 6.4 Recovery method

Two small helper programs were written to recover the secret key.

**C lookup-table generator**

A C program generated the six-byte sequence for each lowercase letter from `a` to `z`, calculated its SHA-256 digest, and stored the resulting digest as a lookup table.

**Python XOR reversal**

A Python script processed the 32-byte values extracted from the executable. It reversed the rolling XOR relationship to recover the per-character digest values, then matched those digests against the C-generated lookup table.

The matching characters, in order, produced:

```text
buttercupcosplays
```

The recovered key was entered into the challenge executable and the program displayed its access-granted response.

The source code for both helper programs should be included in the project repository to make the recovery process reproducible.

### 6.5 Cryptography / obfuscation

- **Hash function:** SHA-256.
- **Input to each hash:** Six bytes derived from one input character and the next five consecutive byte values.
- **State transformation:** Byte-wise XOR between the current 32-byte state and the newly calculated SHA-256 digest.
- **Stored data:** A sequence of 32-byte comparison blocks embedded in the executable.
- **Recovery:** Reverse the XOR chain and match the recovered digests against precomputed candidate hashes.

SHA-256 is a cryptographic hash function, but the overall challenge mechanism is not encryption. The rolling XOR construction and small candidate alphabet make the secret recoverable through analysis and lookup-table matching.

## 7. Indicators and Artifacts

| Artifact | Significance |
|---|---|
| `SHA256` call | Identifies the six-byte input hashing operation |
| `CompareMemoryBlock` | Addressed comparison data used during validation |
| `0x11` | Required input length: 17 bytes |
| `0x20` | Digest/state/comparison length: 32 bytes |
| `sum_array` | Six-byte character-expansion buffer |
| `out_array` | 32-byte SHA-256 output buffer |
| `buttercupcosplays` | Recovered challenge key; omit from a public report if the challenge expects the answer to remain undisclosed |

## 8. Findings

| ID | Finding | Evidence | Confidence |
|---|---|---|---|
| F-01 | The program requires a 17-character input. | Decompiled length comparison against `0x11`. | High |
| F-02 | Each input character is expanded into six consecutive byte values. | Loop assigns `(char)j + a` for `j` from 0 to 5. | High |
| F-03 | The six-byte sequence is hashed using SHA-256. | Decompiled `SHA256(sum_array, 6, out_array)` call. | High |
| F-04 | The digest is XORed byte-by-byte into a 32-byte state. | Decompiled 32-iteration XOR loop. | High |
| F-05 | The state is compared against successive 32-byte blocks in the executable. | Decompiled `memcmp` using an offset of `i * 0x20`. | High |
| F-06 | The recovered key is `buttercupcosplays`. | Helper-script matching and successful challenge response, as reported during analysis. | High |

## 9. Limitations and Unresolved Questions

- The binary's SHA-256 hash, exact architecture, endianness, entry point, and build metadata were not recorded.
- Exact Ghidra function addresses and the full call graph were not recorded.
- The supplied decompiler screenshot should be cross-checked against the disassembly to confirm the precise input-buffer/state-buffer layout and initial rolling-state value.
- The C and Python helper scripts have not yet been attached to this report.
- The report does not include the full extracted comparison block or all intermediate digest values.
- The exact challenge source URL and analysis environment details remain to be added.

## 10. Conclusion

The Goth House challenge used a 17-character validation routine built around per-character six-byte expansion, SHA-256 hashing, and a rolling XOR state compared against data embedded in the executable.

Rather than attempting to guess the key, the analysis reconstructed the validation algorithm. A C lookup-table generator produced candidate hashes for lowercase letters, and a Python script reversed the XOR chain to recover the digest associated with each character. Matching the recovered digests revealed `buttercupcosplays`, which was accepted by the original executable.

This exercise demonstrated practical use of decompilation, loop and data-flow analysis, cryptographic API identification, extraction of embedded comparison data, and custom scripting to reverse a validation mechanism.

## 11. References

- **Tools:** Ghidra, C compiler, Python.
- **Challenge / sample source:** https://crackmes.one/crackme/6a59546f055757d3df60fd53

## Appendix: Screenshots

### A. Main validation routine

The screenshot below shows the input-length check, six-byte character expansion, SHA-256 call, rolling XOR operation, and comparison against the stored 32-byte block.

![Goth House validation routine in Ghidra](screenshots/goth-house-validation.png)

### B. Hash lookup table

![Generated Hash table](screenshots/hash-table.png)

### C. Reversed XOR results

![XOR Reversal Results](screenshots/xor-result.png)

### D. Successful key validation

![Final Result key validation](screenshots/result.png)
