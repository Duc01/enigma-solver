#include <float.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "encode.h"
#include "plugboard.h"
#include "rotors.h"
#include "settings.h"
#include "solver.h"

#define NGRAM_SPACE 17576
#define FLOOR_FREQ 0.0000001

static double str_freqs[NGRAM_SPACE];
static double log_str_freqs[NGRAM_SPACE];
static int str_freqs_loaded = 0;

int frequency(char target, const char *text) {
  int f = 0;
  for (int i = 0; text[i] != '\0'; i++) {
    if (target == text[i])
      f++;
  }
  return f;
}

double indexofcoincidence(const char *text) {
  int textlen = 0;
  int counts[26] = {0};
  for (int i = 0; text[i] != '\0'; i++) {
    if (text[i] >= 'A' && text[i] <= 'Z') {
      counts[text[i] - 'A']++;
      textlen++;
    }
  }
  if (textlen <= 1)
    return 0.0;
  double coincidence = 0;
  for (int i = 0; i < 26; i++) {
    coincidence += (double)counts[i] * (counts[i] - 1);
  }
  coincidence /= ((double)textlen * (textlen - 1));
  return coincidence;
}

// base-26 based hash function. Perfectly flat distribution across 26^3 values.
unsigned int ngramhash(const char *sample) {
  unsigned int c0 = (sample[0] >= 'A' && sample[0] <= 'Z')   ? (sample[0] - 'A')
                    : (sample[0] >= 'a' && sample[0] <= 'z') ? (sample[0] - 'a')
                                                             : 0;
  unsigned int c1 = (sample[1] >= 'A' && sample[1] <= 'Z')   ? (sample[1] - 'A')
                    : (sample[1] >= 'a' && sample[1] <= 'z') ? (sample[1] - 'a')
                                                             : 0;
  unsigned int c2 = (sample[2] >= 'A' && sample[2] <= 'Z')   ? (sample[2] - 'A')
                    : (sample[2] >= 'a' && sample[2] <= 'z') ? (sample[2] - 'a')
                                                             : 0;
  return (c0 * 676) + (c1 * 26) + c2;
}

static int load_trigram_freqs(const char *path) {
  double floor_log = log(FLOOR_FREQ);
  for (int i = 0; i < NGRAM_SPACE; i++) {
    str_freqs[i] = FLOOR_FREQ;
    log_str_freqs[i] = floor_log;
  }

  FILE *file = fopen(path, "r");
  if (file == NULL) {
    perror("Error opening file");
    return -1;
  }

  char sample_str[5];
  double sample_freq;
  while (fscanf(file, "%4s %lf", sample_str, &sample_freq) == 2) {
    if (sample_freq > 0) {
      unsigned int h = ngramhash(sample_str);
      str_freqs[h] = sample_freq;
      log_str_freqs[h] = log(sample_freq);
    }
  }
  fclose(file);
  return 0;
}

double scorengram(const char *text, const int textlen) {
  if (!str_freqs_loaded) {
    if (load_trigram_freqs("english_trigrams.txt") != 0) {
      return 0.0;
    }
    str_freqs_loaded = 1;
  }

  int len = textlen;
  for (int i = 0; i < textlen; i++) {
    if (text[i] == '\n' || text[i] == '\0') {
      len = i;
      break;
    }
  }

  double sigma = 0.0;
  for (int i = 0; i + 2 < len; i++) {
    if (text[i] >= 'A' && text[i] <= 'Z' && text[i + 1] >= 'A' &&
        text[i + 1] <= 'Z' && text[i + 2] >= 'A' && text[i + 2] <= 'Z') {
      unsigned int hash = ((text[i] - 'A') * 676) + ((text[i + 1] - 'A') * 26) +
                          (text[i + 2] - 'A');
      sigma += log_str_freqs[hash];
    }
  }

  return sigma;
}

static void decrypt_setup(const char *ciphertext, int cipherlen,
                          const RotorSetup *setup, const Plugboard *pb,
                          char *out) {
  int offsets[3] = {setup->offsets[0], setup->offsets[1], setup->offsets[2]};
  int rings[3] = {setup->rings[0], setup->rings[1], setup->rings[2]};
  int rotors[3] = {setup->rotor[0], setup->rotor[1], setup->rotor[2]};
  Plugboard board = *pb;

  memcpy(out, ciphertext, (size_t)cipherlen);
  out[cipherlen] = '\0';
  encrypt_str(out, offsets, rings, rotors, 3, &board);
}

static double score_decrypted(const char *plaintext, int cipherlen,
                              bool use_ioc) {
  double ng = scorengram(plaintext, cipherlen);
  if (!use_ioc)
    return ng;
  return ng + (indexofcoincidence(plaintext) * 20000.0);
}

static double score_setup(const char *ciphertext, int cipherlen,
                          const RotorSetup *setup, const Plugboard *pb,
                          bool use_ioc, char *scratch) {
  decrypt_setup(ciphertext, cipherlen, setup, pb, scratch);
  return score_decrypted(scratch, cipherlen, use_ioc);
}

static void insert_candidate(RotorSetup candidates[SOLVER_TOP_COUNT],
                             const RotorSetup *candidate) {
  if (candidate->score <= candidates[SOLVER_TOP_COUNT - 1].score)
    return;

  int idx = SOLVER_TOP_COUNT - 1;
  while (idx > 0 && candidate->score > candidates[idx - 1].score) {
    candidates[idx] = candidates[idx - 1];
    idx--;
  }
  candidates[idx] = *candidate;
}

static void rotor_label(int rotor, char *buffer, size_t buflen) {
  static const char *names[ROTOR_COUNT] = {"I",    "II", "III", "IV",
                                           "V",    "VI", "VII", "VIII"};
  if (rotor < 0 || rotor >= ROTOR_COUNT)
    snprintf(buffer, buflen, "?");
  else
    snprintf(buffer, buflen, "%s", names[rotor]);
}

void fixrotors(RotorSetup possiblerotors[SOLVER_TOP_COUNT],
               const char *ciphertext, const EnigmaSettings *seed,
               bool search_rings) {
  for (int i = 0; i < SOLVER_TOP_COUNT; i++) {
    memset(&possiblerotors[i], 0, sizeof(possiblerotors[i]));
    possiblerotors[i].score = -DBL_MAX;
  }

  if (!str_freqs_loaded) {
    if (load_trigram_freqs("english_trigrams.txt") != 0) {
      fprintf(stderr, "Could not load trigrams file\n");
      return;
    }
    str_freqs_loaded = 1;
  }

  const int cipherlen = (int)strlen(ciphertext);
  char *scratch = malloc((size_t)cipherlen + 1);
  if (scratch == NULL)
    return;

  Plugboard scoring_pb;
  setup_plugboard("", &scoring_pb);
  bool have_known_plugs = false;
  if (seed != NULL && seed->plugboard.pair_count > 0) {
    scoring_pb = seed->plugboard;
    have_known_plugs = true;
  }

  // Score the supplied settings too, but never force them into the result.
  if (seed != NULL) {
    RotorSetup seeded;
    memcpy(seeded.rotor, seed->rotor, sizeof(seeded.rotor));
    memcpy(seeded.offsets, seed->offset, sizeof(seeded.offsets));
    memcpy(seeded.rings, seed->ring, sizeof(seeded.rings));
    seeded.score = score_setup(ciphertext, cipherlen, &seeded, &scoring_pb,
                               !have_known_plugs, scratch);
    insert_candidate(possiblerotors, &seeded);
  }

  RotorSetup order_best[8 * 7 * 6];
  int order_count = 0;

  int progress = 0;
  for (int r0 = 0; r0 < ROTOR_COUNT; r0++) {
    for (int r1 = 0; r1 < ROTOR_COUNT; r1++) {
      if (r1 == r0)
        continue;
      for (int r2 = 0; r2 < ROTOR_COUNT; r2++) {
        if (r2 == r0 || r2 == r1)
          continue;

        RotorSetup best_for_order;
        memset(&best_for_order, 0, sizeof(best_for_order));
        best_for_order.score = -DBL_MAX;
        best_for_order.rotor[0] = r0;
        best_for_order.rotor[1] = r1;
        best_for_order.rotor[2] = r2;

        for (int a = 0; a < 26; a++) {
          for (int b = 0; b < 26; b++) {
            for (int c = 0; c < 26; c++) {
              RotorSetup candidate;
              candidate.rotor[0] = r0;
              candidate.rotor[1] = r1;
              candidate.rotor[2] = r2;
              candidate.offsets[0] = a;
              candidate.offsets[1] = b;
              candidate.offsets[2] = c;
              candidate.rings[0] = 0;
              candidate.rings[1] = 0;
              candidate.rings[2] = 0;
              candidate.score =
                  score_setup(ciphertext, cipherlen, &candidate, &scoring_pb,
                              !have_known_plugs, scratch);
              insert_candidate(possiblerotors, &candidate);
              if (candidate.score > best_for_order.score)
                best_for_order = candidate;
            }
          }
        }

        if (search_rings) {
          order_best[order_count] = best_for_order;
          order_count++;
        }

        progress++;
        if (progress % 12 == 0) {
          char l0[8], l1[8], l2[8];
          rotor_label(r0, l0, sizeof(l0));
          rotor_label(r1, l1, sizeof(l1));
          rotor_label(r2, l2, sizeof(l2));
          fprintf(stderr, "Searched rotor orders: %d/%d (%s %s %s)\r",
                  progress, ROTOR_COUNT * (ROTOR_COUNT - 1) * (ROTOR_COUNT - 2),
                  l0, l1, l2);
          fflush(stderr);
        }
      }
    }
  }
  fprintf(stderr, "\n");

  // Ring settings change the wiring offset relative to the fixed turnover
  // notches. The slowest (left) rotor's ring is redundant with its position;
  // only the right and middle rings can change the keystream.
  if (search_rings) {
    // Refine the best position found for each rotor order.
    for (int oi = 0; oi < order_count; oi++) {
      for (int right_ring = 0; right_ring < 26; right_ring++) {
        for (int middle_ring = 0; middle_ring < 26; middle_ring++) {
          RotorSetup candidate = order_best[oi];
          candidate.rings[0] = right_ring;
          candidate.rings[1] = middle_ring;
          candidate.rings[2] = 0;
          candidate.score =
              score_setup(ciphertext, cipherlen, &candidate, &scoring_pb,
                          !have_known_plugs, scratch);
          insert_candidate(possiblerotors, &candidate);
        }
      }
    }

    // If a seed was supplied, also refine its exact rotor positions. This
    // makes a seed with correct rotors/middle/right positions but wrong rings
    // useful. The left ring is redundant with the left rotor position, so we
    // search the left position and normalise the left ring to A.
    if (seed != NULL) {
      for (int left_offset = 0; left_offset < 26; left_offset++) {
        for (int right_ring = 0; right_ring < 26; right_ring++) {
          for (int middle_ring = 0; middle_ring < 26; middle_ring++) {
            RotorSetup candidate;
            memcpy(candidate.rotor, seed->rotor, sizeof(candidate.rotor));
            memcpy(candidate.offsets, seed->offset, sizeof(candidate.offsets));
            candidate.offsets[2] = left_offset;
            candidate.rings[0] = right_ring;
            candidate.rings[1] = middle_ring;
            candidate.rings[2] = 0;
            candidate.score =
                score_setup(ciphertext, cipherlen, &candidate, &scoring_pb,
                            !have_known_plugs, scratch);
            insert_candidate(possiblerotors, &candidate);
          }
        }
      }
    }
  }

  free(scratch);
}

static double score_for_plugs(const char *ciphertext, int cipherlen,
                              const RotorSetup *setup, const Plugboard *pb,
                              char *scratch) {
  decrypt_setup(ciphertext, cipherlen, setup, pb, scratch);
  return scorengram(scratch, cipherlen);
}

static double hillclimb_plugboard(const char *ciphertext, int cipherlen,
                                  const RotorSetup *setup, Plugboard *pb,
                                  char *scratch) {
  double best = score_for_plugs(ciphertext, cipherlen, setup, pb, scratch);
  bool improved = true;
  int passes = 0;

  while (improved && passes++ < 20) {
    improved = false;

    for (int a = 0; a < 26; a++) {
      for (int b = a + 1; b < 26; b++) {
        Plugboard test = *pb;
        if (!plugboard_swap(&test, a, b))
          continue;
        double score = score_for_plugs(ciphertext, cipherlen, setup, &test,
                                       scratch);
        if (score > best + 1e-9) {
          *pb = test;
          best = score;
          improved = true;
        }
      }
    }

    for (int a = 0; a < 26; a++) {
      Plugboard test = *pb;
      if (!plugboard_unplug(&test, a))
        continue;
      double score =
          score_for_plugs(ciphertext, cipherlen, setup, &test, scratch);
      if (score > best + 1e-9) {
        *pb = test;
        best = score;
        improved = true;
      }
    }
  }

  plugboard_rebuild(pb);
  return best;
}

double fixplugs(PlugSetup plugs[SOLVER_MAX_PLUGS], const char *ciphertext,
                const RotorSetup *best_rotor, const Plugboard *seed_pb,
                char *plaintext_out, size_t plaintext_size) {
  for (int i = 0; i < SOLVER_MAX_PLUGS; i++) {
    plugs[i].plug.a = '\0';
    plugs[i].plug.b = '\0';
    plugs[i].score = -DBL_MAX;
  }

  int cipherlen = (int)strlen(ciphertext);
  char *scratch = malloc((size_t)cipherlen + 1);
  if (scratch == NULL)
    return -DBL_MAX;

  Plugboard empty_pb;
  setup_plugboard("", &empty_pb);

  Plugboard best_pb = empty_pb;
  double best_score = hillclimb_plugboard(ciphertext, cipherlen, best_rotor,
                                          &best_pb, scratch);

  if (seed_pb != NULL && seed_pb->pair_count > 0) {
    Plugboard seeded_pb = *seed_pb;
    double seeded_score = hillclimb_plugboard(ciphertext, cipherlen, best_rotor,
                                              &seeded_pb, scratch);
    if (seeded_score > best_score) {
      best_score = seeded_score;
      best_pb = seeded_pb;
    }
  }

  int pair_idx = 0;
  for (int i = 0; i < 26 && pair_idx < SOLVER_MAX_PLUGS; i++) {
    if (best_pb.wiredchars[i] > (char)('A' + i)) {
      plugs[pair_idx].plug.a = (char)('A' + i);
      plugs[pair_idx].plug.b = best_pb.wiredchars[i];
      plugs[pair_idx].score = best_score;
      pair_idx++;
    }
  }

  if (plaintext_out != NULL && plaintext_size > 0) {
    decrypt_setup(ciphertext, cipherlen, best_rotor, &best_pb, scratch);
    size_t copy_len = strlen(scratch);
    if (copy_len >= plaintext_size)
      copy_len = plaintext_size - 1;
    memcpy(plaintext_out, scratch, copy_len);
    plaintext_out[copy_len] = '\0';
  }

  free(scratch);
  return best_score;
}
