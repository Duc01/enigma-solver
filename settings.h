#ifndef SETTINGS_H
#define SETTINGS_H

#include <stddef.h>

#include "plugboard.h"

typedef struct {
  // Internal Enigma order: fastest/rightmost rotor first.
  int rotor[3];
  int offset[3];
  int ring[3];
  int reflector; // 0 = UKW-B, 1 = UKW-C
  Plugboard plugboard;
} EnigmaSettings;

int parse_settings_line(const char *line, EnigmaSettings *out, char *err,
                        size_t errlen);
int load_settings(const char *path, EnigmaSettings *out, char *err,
                  size_t errlen);
void print_settings(const EnigmaSettings *settings);

#endif /* SETTINGS_H */
