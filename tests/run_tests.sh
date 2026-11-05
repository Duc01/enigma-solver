#!/usr/bin/env bash
set -euo pipefail

repo_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$repo_dir"

make >/dev/null

tmp_dir="$(mktemp -d)"
trap 'rm -rf "$tmp_dir"' EXIT

fail() {
  printf 'FAIL: %s\n' "$1" >&2
  exit 1
}

check_text() {
  local name="$1"
  local expected_file="$2"
  local actual_file="$3"
  if ! cmp -s "$expected_file" "$actual_file"; then
    printf 'FAIL: %s\n' "$name" >&2
    diff -u "$expected_file" "$actual_file" >&2 || true
    exit 1
  fi
  printf 'ok: %s\n' "$name"
}

check_command() {
  local name="$1"
  local expected="$2"
  local actual="$3"
  if [[ "$expected" != "$actual" ]]; then
    printf 'FAIL: %s\n' "$name" >&2
    printf 'expected: %s\nactual:   %s\n' "$expected" "$actual" >&2
    exit 1
  fi
  printf 'ok: %s\n' "$name"
}

# Current ciphertext: missing M was restored.
current_plaintext="$(cat tests/current_plaintext.txt)"
actual="$(./enigma codebook.txt input.txt)"
check_command "current ciphertext decrypts" "$current_plaintext" "$actual"

# Enigma is reciprocal. Decrypting the plaintext must reproduce the ciphertext.
./enigma codebook.txt input.txt > "$tmp_dir/plain.txt"
./enigma codebook.txt "$tmp_dir/plain.txt" > "$tmp_dir/reencrypted.txt"
tr -d '[:space:]' < input.txt > "$tmp_dir/input.normalized"
tr -d '[:space:]' < "$tmp_dir/reencrypted.txt" > "$tmp_dir/reencrypted.normalized"
check_text "current ciphertext round trip" "$tmp_dir/input.normalized" \
  "$tmp_dir/reencrypted.normalized"

# Legacy six-field settings file (no rings, no plugboard).
legacy_plaintext="$(cat tests/legacy_plaintext.txt)"
actual="$(./enigma tests/legacy_settings.txt tests/legacy_input.txt)"
check_command "legacy ciphertext decrypts" "$legacy_plaintext" "$actual"

# Non-zero ring settings.
ring_ciphertext="$(cat tests/ring_ciphertext.txt)"
ring_plaintext="$(cat tests/ring_plaintext.txt)"
actual="$(./enigma tests/ring_settings.txt tests/ring_plaintext.txt)"
check_command "non-zero rings encrypt" "$ring_ciphertext" "$actual"
actual="$(./enigma tests/ring_settings.txt tests/ring_ciphertext.txt)"
check_command "non-zero rings decrypt" "$ring_plaintext" "$actual"

# Rotor VI has two notches. Start it on M so the next step is a turnover.
dual_ciphertext="$(cat tests/dual_notch_ciphertext.txt)"
dual_plaintext="$(cat tests/dual_notch_plaintext.txt)"
actual="$(./enigma tests/dual_notch_settings.txt tests/dual_notch_plaintext.txt)"
check_command "dual-notch rotor encrypt" "$dual_ciphertext" "$actual"
actual="$(./enigma tests/dual_notch_settings.txt tests/dual_notch_ciphertext.txt)"
check_command "dual-notch rotor decrypt" "$dual_plaintext" "$actual"

# Rotor IV, V, VII, and VIII wiring.
printf '0 1 3 0 0 0\n' > "$tmp_dir/rotor4.settings"
printf '0 1 4 0 0 0\n' > "$tmp_dir/rotor5.settings"
printf '0 1 6 0 0 0\n' > "$tmp_dir/rotor7.settings"
printf '0 1 7 0 0 0\n' > "$tmp_dir/rotor8.settings"
printf 'HELLOWORLD\n' > "$tmp_dir/hello.txt"
actual="$(./enigma "$tmp_dir/rotor4.settings" "$tmp_dir/hello.txt")"
check_command "rotor IV encrypt" "BFHSZVMIJK" "$actual"
actual="$(./enigma "$tmp_dir/rotor5.settings" "$tmp_dir/hello.txt")"
check_command "rotor V encrypt" "DPGPIMPKEF" "$actual"
actual="$(./enigma "$tmp_dir/rotor7.settings" "$tmp_dir/hello.txt")"
check_command "rotor VII encrypt" "LYEJLOHJMY" "$actual"
actual="$(./enigma "$tmp_dir/rotor8.settings" "$tmp_dir/hello.txt")"
check_command "rotor VIII encrypt" "ETFFJXISWC" "$actual"

# Optional UKW-C reflector token.
reflector_ciphertext="$(cat tests/reflector_ciphertext.txt)"
reflector_plaintext="$(cat tests/reflector_plaintext.txt)"
actual="$(./enigma tests/reflector_settings.txt tests/reflector_plaintext.txt)"
check_command "UKW-C encrypt" "$reflector_ciphertext" "$actual"
actual="$(./enigma tests/reflector_settings.txt tests/reflector_ciphertext.txt)"
check_command "UKW-C decrypt" "$reflector_plaintext" "$actual"

if [[ "${RUN_SLOW_TESTS:-0}" == "1" ]]; then
  printf 'running slow solver test...\n'
  ./enigma --solve codebook.txt input.txt > "$tmp_dir/solve.out"
  if ! grep -q "$current_plaintext" "$tmp_dir/solve.out"; then
    fail "solver did not recover the plaintext"
  fi
  printf 'ok: seeded solver recovers the plaintext\n'
fi

printf 'All tests passed.\n'
