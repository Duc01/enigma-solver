# enigma-solver

A command-line Enigma M3 simulator and ciphertext solver. It supports all eight
M3 rotors (including the two-notch rotors VI-VIII), UKW-B/UKW-C reflectors,
ring settings, and the plugboard.

## Build

```bash
make
```

## Decrypt or encrypt with known settings

```bash
./enigma codebook.txt input.txt
```

Enigma is reciprocal, so the same command encrypts plaintext and decrypts
ciphertext. Input may contain spaces or line breaks; they are ignored and the
letters are uppercased. The program prints the resulting text without spaces.

The settings file is a single line:

```text
5 0 2 00 16 11 00 00 00 BQ CR DI EJ KW MT OS PX UZ GH
```

Fields are read left to right:

1. Three rotor numbers (0 = I, 1 = II, ..., 7 = VIII).
2. Three starting positions (00 = A, 01 = B, ..., 25 = Z).
3. Optional three ring settings in the same 00-25 form. If omitted, all rings
   are A.
4. Optional reflector token (`B`, `UKW-B`, `C`, or `UKW-C`). The default is
   UKW-B.
5. Up to ten plugboard pairs.

Older six-number settings files are still accepted:

```text
0 1 2 12 05 01 HR AT IW SK UY DF GV LJ BO MX
```

The leftmost rotor in the file is the slow rotor, matching the physical
left-to-right machine order. Internally the program reverses this into
right-to-left arrays because the signal enters the fast rotor first.

## Solving

```bash
./enigma --solve input.txt
./enigma --solve settings.txt input.txt
./enigma --solve --rings settings.txt input.txt
```

The optional settings file is used as a seed and, when it contains a
plugboard, as the scoring plugboard. The solver scores all rotor orders and
positions, evaluates the top candidates, and hill-climbs the plugboard. With
`--rings`, it also refines the middle and right ring settings for the best
position of each rotor order. The left ring is redundant with the left rotor
position and is not searched separately.

Ciphertext-only solving with a full ten-plug board and no seed remains a hard
search problem; supplying known settings as a seed is strongly recommended.
For the included fixture, the seeded solver recovers the key and plaintext.

## Tests

```bash
make test
RUN_SLOW_TESTS=1 make test   # also runs the full seeded solver
```

The tests cover the included ciphertext, a legacy settings file, non-zero ring
settings, all eight rotor wirings, the dual notches on rotor VI, and the
optional UKW-C reflector.
