#ifndef PLUGBOARD_H
#define PLUGBOARD_H

#include <stdbool.h>

#define TOTAL_PAIRS 10
#define PAIR_SIZE 2
// Enough room for ten "AB " groups plus the terminating NUL.
#define PLUGBOARD_LEN (TOTAL_PAIRS * (PAIR_SIZE + 1))

typedef struct {
  char a;
  char b;
} Pair;

typedef struct {
  Pair pairs[TOTAL_PAIRS];
  char joint[PLUGBOARD_LEN + 1];
  char wiredchars[27];
  int pair_count;
} Plugboard;

typedef enum {
  PLUGBOARD_OK = 0,           /* success                                    */
  PLUGBOARD_ERR_NULL = -1,    /* NULL pointer argument                      */
  PLUGBOARD_ERR_FORMAT = -2,  /* too few / malformed pair tokens             */
  PLUGBOARD_ERR_INVALID = -3, /* non-uppercase character inside a pair      */
  PLUGBOARD_ERR_DUPE = -4,    /* letter appears in more than one pair       */
} PlugboardError;

PlugboardError setup_plugboard(const char *input, Plugboard *pb);

void print_plugboard(const Plugboard *pb);

void encrypt_plugboard(const Plugboard *pb, char *input);

void plugboard_reset(Plugboard *pb);

bool plugboard_swap(Plugboard *pb, int a, int b);

bool plugboard_unplug(Plugboard *pb, int a);

void plugboard_rebuild(Plugboard *pb);

#endif /* PLUGBOARD_H */
