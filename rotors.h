#ifndef ROTORS_H
#define ROTORS_H

#include <stdbool.h>

#define ROTOR_COUNT 8
#define ROTOR_NOTCH_COUNT 2

extern const int ROTORCONFIGS[ROTOR_COUNT][26];
extern const int ROTORNOTCHES[ROTOR_COUNT][ROTOR_NOTCH_COUNT];

void increment_rotors(int rotoroffsets[], int ringoffsets[], int activerotors[],
                      int rotorcount);

void runthrough(int rotoroffset, int ringoffset, char *input, bool forward,
                int activerotor);
void iteraterotors(int rotoroffsets[], int ringoffsets[], char *input,
                   bool forward, int activerotors[], int rotorcount);
void encode_char(char *input, int rotoroffsets[], int ringoffsets[],
                 int activerotors[], int rotorcount);

void reflector(char *input);
void set_reflector(int type);

#endif /* ROTORS_H */
