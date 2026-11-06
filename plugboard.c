#include "plugboard.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool is_letter(char c) {
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

void plugboard_reset(Plugboard *pb) {
  if (!pb)
    return;

  for (int i = 0; i < 26; i++)
    pb->wiredchars[i] = (char)('A' + i);
  pb->wiredchars[26] = '\0';

  pb->pair_count = 0;
  memset(pb->pairs, 0, sizeof(pb->pairs));
  memset(pb->joint, 0, sizeof(pb->joint));
}

void plugboard_rebuild(Plugboard *pb) {
  if (!pb)
    return;

  pb->pair_count = 0;
  memset(pb->pairs, 0, sizeof(pb->pairs));
  memset(pb->joint, 0, sizeof(pb->joint));

  for (int i = 0; i < 26; i++) {
    int partner = pb->wiredchars[i] - 'A';
    if (partner > i && pb->pair_count < TOTAL_PAIRS) {
      pb->pairs[pb->pair_count].a = (char)('A' + i);
      pb->pairs[pb->pair_count].b = (char)('A' + partner);
      pb->pair_count++;
    }
  }

  int pos = 0;
  for (int i = 0; i < pb->pair_count; i++) {
    if (pos + 2 >= (int)sizeof(pb->joint))
      break;
    pb->joint[pos++] = pb->pairs[i].a;
    pb->joint[pos++] = pb->pairs[i].b;
    if (i + 1 < pb->pair_count)
      pb->joint[pos++] = ' ';
  }
  pb->joint[pos] = '\0';
}

bool plugboard_swap(Plugboard *pb, int a, int b) {
  if (!pb || a < 0 || a > 25 || b < 0 || b > 25 || a == b)
    return false;

  if (pb->wiredchars[a] == (char)('A' + b) &&
      pb->wiredchars[b] == (char)('A' + a))
    return false;

  bool a_paired = pb->wiredchars[a] != (char)('A' + a);
  bool b_paired = pb->wiredchars[b] != (char)('A' + b);

  int new_count = pb->pair_count;
  if (!a_paired && !b_paired)
    new_count++;
  else if (a_paired && b_paired)
    new_count--;

  if (new_count > TOTAL_PAIRS)
    return false;

  if (a_paired) {
    int old = pb->wiredchars[a] - 'A';
    pb->wiredchars[old] = (char)('A' + old);
  }
  if (b_paired) {
    int old = pb->wiredchars[b] - 'A';
    pb->wiredchars[old] = (char)('A' + old);
  }

  pb->wiredchars[a] = (char)('A' + b);
  pb->wiredchars[b] = (char)('A' + a);
  pb->pair_count = new_count;
  return true;
}

bool plugboard_unplug(Plugboard *pb, int a) {
  if (!pb || a < 0 || a > 25)
    return false;

  if (pb->wiredchars[a] == (char)('A' + a))
    return false;

  int partner = pb->wiredchars[a] - 'A';
  pb->wiredchars[a] = (char)('A' + a);
  pb->wiredchars[partner] = (char)('A' + partner);
  if (pb->pair_count > 0)
    pb->pair_count--;
  return true;
}

PlugboardError setup_plugboard(const char *input, Plugboard *pb) {
  if (!input || !pb)
    return PLUGBOARD_ERR_NULL;

  plugboard_reset(pb);

  char letters[2 * TOTAL_PAIRS + 1];
  int letter_count = 0;

  for (int i = 0; input[i] != '\0'; i++) {
    unsigned char c = (unsigned char)input[i];
    if (isspace(c))
      continue;
    if (!is_letter((char)c))
      return PLUGBOARD_ERR_INVALID;
    if (letter_count >= (int)sizeof(letters) - 1)
      return PLUGBOARD_ERR_FORMAT;
    letters[letter_count++] = (char)toupper(c);
  }
  letters[letter_count] = '\0';

  if (letter_count % PAIR_SIZE != 0)
    return PLUGBOARD_ERR_FORMAT;
  if (letter_count / PAIR_SIZE > TOTAL_PAIRS)
    return PLUGBOARD_ERR_FORMAT;

  bool seen[26] = {false};
  for (int i = 0; i < letter_count; i += 2) {
    int a = letters[i] - 'A';
    int b = letters[i + 1] - 'A';
    if (a == b)
      return PLUGBOARD_ERR_INVALID;
    if (seen[a] || seen[b])
      return PLUGBOARD_ERR_DUPE;
    seen[a] = true;
    seen[b] = true;
  }

  for (int i = 0; i < letter_count; i += 2) {
    int a = letters[i] - 'A';
    int b = letters[i + 1] - 'A';
    pb->wiredchars[a] = letters[i + 1];
    pb->wiredchars[b] = letters[i];
  }

  plugboard_rebuild(pb);
  return PLUGBOARD_OK;
}

void print_plugboard(const Plugboard *pb) {
  if (!pb)
    return;

  printf("Plugboard: ");
  if (pb->pair_count == 0) {
    printf("(empty)\n");
    return;
  }

  for (int i = 0; i < pb->pair_count; i++)
    printf("%c%c%s", pb->pairs[i].a, pb->pairs[i].b,
           (i + 1 < pb->pair_count) ? " " : "\n");
}

void encrypt_plugboard(const Plugboard *pb, char *input) {
  if (!pb)
    return;

  for (int i = 0; input[i] != '\0'; i++) {
    if (input[i] >= 'a' && input[i] <= 'z')
      input[i] -= 32;

    if (input[i] >= 'A' && input[i] <= 'Z')
      input[i] = pb->wiredchars[input[i] - 'A'];
  }
}
