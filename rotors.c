#include <stdbool.h>
#include <string.h>

#include "rotors.h"

const int ROTORCONFIGS[ROTOR_COUNT][26] = {
    {4,  10, 12, 5,  11, 6,  3,  16, 21, 25, 13, 19, 14,
     22, 24, 7,  23, 20, 18, 15, 0,  8,  1,  17, 2,  9}, // Rotor I
    {0,  9,  3, 10, 18, 8,  17, 20, 23, 1, 11, 7,  22,
     19, 12, 2, 16, 6,  25, 13, 15, 24, 5, 21, 14, 4}, // Rotor II
    {1,  3,  5, 7, 9,  11, 2, 15, 17, 19, 23, 21, 25,
     13, 24, 4, 8, 22, 6,  0, 10, 12, 20, 18, 16, 14}, // Rotor III
    {4, 18, 14, 21, 15, 25, 9, 0,  24, 16, 20, 8,  17,
     7, 23, 11, 13, 5,  19, 6, 10, 3,  2,  12, 22, 1}, // Rotor IV
    {21, 25, 1,  17, 6,  8,  19, 24, 20, 15, 18, 3, 13,
     7,  11, 23, 0,  22, 12, 9,  16, 14, 5,  4,  2, 10}, // Rotor V
    {9,  15, 6,  21, 14, 20, 12, 5,  24, 16, 1,  4,  13,
     7,  25, 17, 3,  10, 0,  18, 23, 11, 8,  2,  19, 22}, // Rotor VI
    {13, 25, 9,  7,  6,  17, 2,  23, 12, 24, 18, 22, 1,
     14, 20, 5,  0,  8,  21, 11, 15, 4,  10, 16, 3,  19}, // Rotor VII
    {5,  10, 16, 7,  19, 11, 23, 14, 2,  1,  9,  18, 15,
     3,  25, 17, 0,  12, 4,  22, 13, 8,  20, 24, 6,  21} // Rotor VIII
};

const int REFLECTORCONFIG_B[] = {24, 17, 20, 7,  16, 18, 11, 3, 15,
                                 23, 13, 6,  14, 10, 12, 8,  4, 1,
                                 5,  25, 2,  22, 21, 9,  0,  19}; // UKW-B
const int REFLECTORCONFIG_C[] = {5,  21, 15, 9,  8,  0,  14, 24, 4,
                                 3,  17, 25, 23, 22, 6,  2,  19, 10,
                                 20, 16, 18, 1,  13, 12, 7,  11}; // UKW-C

// Notch positions for each rotor. Rotors VI-VIII have two notches
// (Z and M); -1 marks an unused entry.
const int ROTORNOTCHES[ROTOR_COUNT][ROTOR_NOTCH_COUNT] = {
    {16, -1}, // I:   Q
    {4, -1},  // II:  E
    {21, -1}, // III: V
    {9, -1},  // IV:  J
    {25, -1}, // V:   Z
    {25, 12}, // VI:  Z, M
    {25, 12}, // VII: Z, M
    {25, 12}  // VIII:Z, M
};

static int ROTORINVERSE[ROTOR_COUNT][26];
static bool inverse_initialized = false;
static int active_reflector = 0; // 0 = UKW-B, 1 = UKW-C

static bool rotor_is_at_notch(int rotor, int position) {
  if (rotor < 0 || rotor >= ROTOR_COUNT)
    return false;
  for (int i = 0; i < ROTOR_NOTCH_COUNT; i++) {
    if (ROTORNOTCHES[rotor][i] == position)
      return true;
  }
  return false;
}

static void init_rotors(void) {
  if (inverse_initialized)
    return;
  for (int r = 0; r < ROTOR_COUNT; r++) {
    for (int i = 0; i < 26; i++) {
      ROTORINVERSE[r][ROTORCONFIGS[r][i]] = i;
    }
  }
  inverse_initialized = true;
}

void set_reflector(int type) {
  active_reflector = (type == 1) ? 1 : 0;
}

void encode_char(char *input, int rotoroffsets[], int ringoffsets[],
                 int activerotors[], int rotorcount) {
  init_rotors();
  for (int i = 0; input[i] != '\0'; i++) {
    // Only process uppercase letters
    if (input[i] < 'A' || input[i] > 'Z')
      continue;

    // Convert from ASCII letter to 0-25
    input[i] -= 'A';

    increment_rotors(rotoroffsets, ringoffsets, activerotors, rotorcount);

    // Forward through rotors
    iteraterotors(rotoroffsets, ringoffsets, &input[i], true, activerotors,
                  rotorcount);

    // Reflector
    reflector(&input[i]);

    // Backward through rotors (in reverse order)
    iteraterotors(rotoroffsets, ringoffsets, &input[i], false, activerotors,
                  rotorcount);

    // Convert back to ASCII uppercase
    input[i] += 'A';
  }
}

void runthrough(int rotoroffset, int ringoffset, char *input, bool forward,
                int activerotor) {
  int val = *input; // 0-25
  const int *rotorconf = ROTORCONFIGS[activerotor];

  // Combined offset: rotor position minus ring setting (normalised)
  int adjustedOffset = (rotoroffset - ringoffset + 26) % 26;

  if (forward) {
    // Apply offset, traverse core mapping, remove offset
    int pinIn = (val + adjustedOffset) % 26;
    int pinOut = rotorconf[pinIn];
    *input = (pinOut - adjustedOffset + 26) % 26;
  } else {
    // Apply offset, direct inverse table lookup (O(1)), remove offset
    init_rotors();
    int pinIn = (val + adjustedOffset) % 26;
    int pinOut = ROTORINVERSE[activerotor][pinIn];
    *input = (pinOut - adjustedOffset + 26) % 26;
  }
}

void iteraterotors(int rotoroffsets[], int ringoffsets[], char *input,
                   bool forward, int activerotors[], int rotorcount) {
  if (forward) {
    for (int i = 0; i < rotorcount; i++) {
      runthrough(rotoroffsets[i], ringoffsets[i], input, true, activerotors[i]);
    }
  } else {
    for (int i = rotorcount - 1; i >= 0; i--) {
      runthrough(rotoroffsets[i], ringoffsets[i], input, false,
                 activerotors[i]);
    }
  }
}

void increment_rotors(int rotoroffsets[], int ringoffsets[], int activerotors[],
                      int rotorcount) {
  bool step_middle = false;
  bool step_left = false;

  (void)ringoffsets; // The M3 turnover notch is fixed to the display ring.

  // Check notch states BEFORE moving anything. The pawl engages when the
  // displayed letter is a notch letter, independent of the ring setting.
  if (rotorcount > 1) {
    if (rotor_is_at_notch(activerotors[0], rotoroffsets[0]))
      step_middle = true;
  }

  // Double stepping anomaly
  if (rotorcount > 2) {
    if (rotor_is_at_notch(activerotors[1], rotoroffsets[1])) {
      step_middle = true;
      step_left = true;
    }
  }

  rotoroffsets[0] = (rotoroffsets[0] + 1) % 26;

  if (step_middle && rotorcount > 1)
    rotoroffsets[1] = (rotoroffsets[1] + 1) % 26;

  if (step_left && rotorcount > 2)
    rotoroffsets[2] = (rotoroffsets[2] + 1) % 26;
}

// Reflector
void reflector(char *input) {
  if ((unsigned char)*input < 26) {
    const int *config =
        (active_reflector == 1) ? REFLECTORCONFIG_C : REFLECTORCONFIG_B;
    *input = config[(int)*input];
  } else {
    *input = -1; // Should never happen if the input is valid
  }
}
