#ifndef ENCRYPT_H
#define ENCRYPT_H
#include "plugboard.h"
void encrypt_str(char *input, int rotoroffsets[], int ringoffsets[],
                 int activerotors[], int rotorcount, const Plugboard *pb);
#endif // ENCRYPT_H
