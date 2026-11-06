#ifndef SOLVER_H
#define SOLVER_H

#include <stdbool.h>
#include <stddef.h>

#include "settings.h"

#define SOLVER_TOP_COUNT 5
#define SOLVER_MAX_PLUGS 20

typedef struct {
  // Internal Enigma order: fastest/rightmost rotor first.
  int rotor[3];
  int offsets[3];
  int rings[3];
  double score;
} RotorSetup;

typedef struct {
  Pair plug;
  double score;
} PlugSetup;

/**
 * @brief Search the top rotor/position/ring configurations.
 * @param[out] possiblerotors Top configurations, best first.
 * @param[in] ciphertext Uppercase ciphertext without whitespace.
 * @param[in] seed Optional known settings. Used as both a candidate and, when
 *                 it contains plugboard pairs, as the scoring plugboard.
 * @param[in] search_rings Whether to refine the best position of each rotor
 *                         order over its middle/right ring settings.
 */
void fixrotors(RotorSetup possiblerotors[SOLVER_TOP_COUNT],
               const char *ciphertext, const EnigmaSettings *seed,
               bool search_rings);

/**
 * @brief Hill-climb the plugboard for one rotor setup.
 * @param[out] plugs Recovered plug pairs.
 * @param[in] ciphertext Uppercase ciphertext without whitespace.
 * @param[in] best_rotor Rotor setup to test.
 * @param[in] seed_pb Optional starting plugboard.
 * @param[out] plaintext_out Decrypted plaintext.
 * @param[in] plaintext_size Capacity of plaintext_out.
 * @return Best trigram score found.
 */
double fixplugs(PlugSetup plugs[SOLVER_MAX_PLUGS], const char *ciphertext,
                const RotorSetup *best_rotor, const Plugboard *seed_pb,
                char *plaintext_out, size_t plaintext_size);

double indexofcoincidence(const char *text);
double scorengram(const char *text, const int textlen);
unsigned int ngramhash(const char *sample);

#endif // SOLVER_H
