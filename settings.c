#include "settings.h"

#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rotors.h"

#define MAX_SETTINGS_TOKENS 64
#define MAX_SETTINGS_LINE 2048

static bool is_number_token(const char *token) {
  if (token == NULL || *token == '\0')
    return false;
  for (int i = 0; token[i] != '\0'; i++) {
    if (!isdigit((unsigned char)token[i]))
      return false;
  }
  return true;
}

static bool parse_number(const char *token, int *value) {
  if (!is_number_token(token))
    return false;
  errno = 0;
  char *end = NULL;
  long parsed = strtol(token, &end, 10);
  if (errno != 0 || end == token || *end != '\0')
    return false;
  if (parsed < 0 || parsed > 1000000)
    return false;
  *value = (int)parsed;
  return true;
}

static bool equals_ignore_case(const char *a, const char *b) {
  if (a == NULL || b == NULL)
    return false;
  while (*a != '\0' && *b != '\0') {
    if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
      return false;
    a++;
    b++;
  }
  return *a == '\0' && *b == '\0';
}

static void set_error(char *err, size_t errlen, const char *message) {
  if (err != NULL && errlen > 0)
    snprintf(err, errlen, "%s", message);
}

int parse_settings_line(const char *line, EnigmaSettings *out, char *err,
                        size_t errlen) {
  if (line == NULL || out == NULL) {
    set_error(err, errlen, "settings line is null");
    return -1;
  }

  char buffer[MAX_SETTINGS_LINE];
  snprintf(buffer, sizeof(buffer), "%s", line);

  char *tokens[MAX_SETTINGS_TOKENS];
  int token_count = 0;
  for (char *token = strtok(buffer, " \t\r\n");
       token != NULL && token_count < MAX_SETTINGS_TOKENS;
       token = strtok(NULL, " \t\r\n")) {
    tokens[token_count++] = token;
  }

  if (token_count < 6) {
    set_error(err, errlen,
              "expected at least 6 numbers: 3 rotors and 3 positions");
    return -1;
  }

  int left_to_right_rotor[3];
  int left_to_right_offset[3];
  int left_to_right_ring[3] = {0, 0, 0};

  for (int i = 0; i < 6; i++) {
    int value = 0;
    if (!parse_number(tokens[i], &value)) {
      set_error(err, errlen, "first six settings fields must be numbers");
      return -1;
    }
    if (i < 3)
      left_to_right_rotor[i] = value;
    else
      left_to_right_offset[i - 3] = value;
  }

  int next = 6;
  if (next < token_count && is_number_token(tokens[next])) {
    if (next + 2 >= token_count) {
      set_error(err, errlen, "ring settings need three numbers");
      return -1;
    }
    for (int i = 0; i < 3; i++) {
      int value = 0;
      if (!parse_number(tokens[next + i], &value)) {
        set_error(err, errlen, "invalid ring setting");
        return -1;
      }
      left_to_right_ring[i] = value;
    }
    next += 3;
  }

  int reflector = 0;
  if (next < token_count && (equals_ignore_case(tokens[next], "B") ||
                             equals_ignore_case(tokens[next], "UKW-B") ||
                             equals_ignore_case(tokens[next], "C") ||
                             equals_ignore_case(tokens[next], "UKW-C"))) {
    reflector = (equals_ignore_case(tokens[next], "C") ||
                 equals_ignore_case(tokens[next], "UKW-C"))
                    ? 1
                    : 0;
    next++;
  }

  bool seen_rotor[ROTOR_COUNT] = {false};
  for (int i = 0; i < 3; i++) {
    if (left_to_right_rotor[i] < 0 || left_to_right_rotor[i] >= ROTOR_COUNT) {
      set_error(err, errlen, "rotor number must be between 0 and 7");
      return -1;
    }
    if (seen_rotor[left_to_right_rotor[i]]) {
      set_error(err, errlen, "rotors must be distinct");
      return -1;
    }
    seen_rotor[left_to_right_rotor[i]] = true;
    if (left_to_right_offset[i] < 0 || left_to_right_offset[i] > 25) {
      set_error(err, errlen, "rotor position must be between 0 and 25");
      return -1;
    }
    if (left_to_right_ring[i] < 0 || left_to_right_ring[i] > 25) {
      set_error(err, errlen, "ring setting must be between 0 and 25");
      return -1;
    }
  }

  char plugboard_text[MAX_SETTINGS_LINE];
  plugboard_text[0] = '\0';
  size_t used = 0;
  for (int i = next; i < token_count; i++) {
    size_t len = strlen(tokens[i]);
    if (used + len + 2 >= sizeof(plugboard_text)) {
      set_error(err, errlen, "plugboard settings are too long");
      return -1;
    }
    if (len != 2) {
      set_error(err, errlen, "plugboard entries must be two-letter pairs");
      return -1;
    }
    if (used > 0)
      plugboard_text[used++] = ' ';
    memcpy(plugboard_text + used, tokens[i], len);
    used += len;
    plugboard_text[used] = '\0';
  }

  Plugboard plugboard;
  PlugboardError pb_error = setup_plugboard(plugboard_text, &plugboard);
  if (pb_error != PLUGBOARD_OK) {
    set_error(err, errlen, "invalid plugboard settings");
    return -1;
  }

  // The user-facing file is left-to-right; the encoder works right-to-left.
  for (int i = 0; i < 3; i++) {
    out->rotor[i] = left_to_right_rotor[2 - i];
    out->offset[i] = left_to_right_offset[2 - i];
    out->ring[i] = left_to_right_ring[2 - i];
  }
  out->reflector = reflector;
  out->plugboard = plugboard;
  return 0;
}

int load_settings(const char *path, EnigmaSettings *out, char *err,
                  size_t errlen) {
  if (path == NULL || out == NULL) {
    set_error(err, errlen, "settings path is null");
    return -1;
  }

  FILE *file = fopen(path, "r");
  if (file == NULL) {
    set_error(err, errlen, "could not open settings file");
    return -1;
  }

  char line[MAX_SETTINGS_LINE];
  bool found = false;
  while (fgets(line, sizeof(line), file) != NULL) {
    char *start = line;
    while (isspace((unsigned char)*start))
      start++;
    if (*start != '\0') {
      found = true;
      break;
    }
  }
  fclose(file);

  if (!found) {
    set_error(err, errlen, "settings file is empty");
    return -1;
  }

  return parse_settings_line(line, out, err, errlen);
}

static const char *rotor_name(int rotor) {
  static const char *names[ROTOR_COUNT] = {"I",    "II", "III", "IV",
                                           "V",    "VI", "VII", "VIII"};
  if (rotor < 0 || rotor >= ROTOR_COUNT)
    return "?";
  return names[rotor];
}

void print_settings(const EnigmaSettings *settings) {
  if (settings == NULL)
    return;

  printf("Rotors (L->R):    %s %s %s\n",
         rotor_name(settings->rotor[2]), rotor_name(settings->rotor[1]),
         rotor_name(settings->rotor[0]));
  printf("Positions (L->R): %c %c %c\n", 'A' + settings->offset[2],
         'A' + settings->offset[1], 'A' + settings->offset[0]);
  printf("Rings (L->R):     %c %c %c\n", 'A' + settings->ring[2],
         'A' + settings->ring[1], 'A' + settings->ring[0]);
  printf("Reflector:        UKW-%c\n", settings->reflector == 1 ? 'C' : 'B');
  print_plugboard(&settings->plugboard);
}
