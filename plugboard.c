#include "plugboard.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void *safe_calloc(int n) {
  void *mem = calloc(n, 1);
  if (mem == nullptr) {
    fprintf(stderr, "Failed to assign %d bytes", n);
    abort();
  }
  return mem;
}
Pair *setup_plugs(const char *input) {
  int input_len = strlen(input);
  int pair_count = (input_len - input_len / 3) / 2;
  Pair *pairs = safe_calloc(pair_count * sizeof(Pair));

  for (int i = 0; i < pair_count; i++) {
    pairs[i].a = input[i * 3];
    pairs[i].b = input[i * 3 + 1];
  }

  return pairs;
}

char *encrypt_board_text(Plugboard *pb, const char *text) {
  int textlen = strlen(text);
  char *output = malloc(textlen);
  if (output == nullptr)
    for (int i = 0; i < textlen; i++) {
      output[i] = pb->wiredchars[text[i] - 'A'];
    }

  return output;
}

Plugboard setup_plugboard(const char *input) {
  // Input type: AB CD EF GH IG KL ...
  Plugboard res = {0};
  Pair *pairs = setup_plugs(input);
  for (int i = 0; i < 26; i++) {
    res.wiredchars[i] = 'A' + i;
  }
  res.wiredchars[26] = '\0';

  for (int i = 0; i < 10; i++) {
    res.pairs[i].a = pairs[i].a;
    res.pairs[i].b = pairs[i].b;
  }

  for (int i = 0; i < TOTAL_PAIRS; i++) {
    res.wiredchars[pairs[i].a - 'A'] = pairs[i].b;
    res.wiredchars[pairs[i].b - 'A'] = pairs[i].a;
  }

  free(pairs);

  return res;
}

}
