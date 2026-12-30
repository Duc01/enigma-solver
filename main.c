#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "encrypt.h"
#include "plugboard.h"
#include "rotors.h"
#include "settings.h"
#include "solver.h"

#define MAX_INPUT_LEN 65535

static void usage(const char *program) {
  fprintf(stderr,
          "Usage:\n"
          "  %s <settings.txt> <input.txt>              decrypt with settings\n"
          "  %s --solve <input.txt> [settings.txt]      search for the key\n"
          "  %s --solve --rings <input.txt> [settings]  also search ring "
          "settings\n",
          program, program, program);
}

static int read_ciphertext(const char *path, char *out, size_t capacity,
                           char *err, size_t errlen) {
  FILE *file = fopen(path, "r");
  if (file == NULL) {
    snprintf(err, errlen, "could not open input file '%s'", path);
    return -1;
  }

  size_t used = 0;
  int c = 0;
  while ((c = fgetc(file)) != EOF) {
    if (isspace((unsigned char)c))
      continue;
    if (!isalpha((unsigned char)c)) {
      snprintf(err, errlen, "input must contain only English letters");
      fclose(file);
      return -1;
    }
    if (used + 1 >= capacity) {
      snprintf(err, errlen, "input is too long");
      fclose(file);
      return -1;
    }
    out[used++] = (char)toupper((unsigned char)c);
  }
  fclose(file);

  out[used] = '\0';
  if (used == 0) {
    snprintf(err, errlen, "input file is empty");
    return -1;
  }
  return 0;
}

static const char *rotor_name(int rotor) {
  static const char *names[ROTOR_COUNT] = {"I", "II", "III", "IV",
                                           "V", "VI", "VII", "VIII"};
  if (rotor < 0 || rotor >= ROTOR_COUNT)
    return "?";
  return names[rotor];
}

static void print_rotor_setup(const RotorSetup *setup, const char *prefix) {
  printf("%s rotors (L->R): %s %s %s\n", prefix, rotor_name(setup->rotor[2]),
         rotor_name(setup->rotor[1]), rotor_name(setup->rotor[0]));
  printf("%s positions:     %c %c %c\n", prefix, 'A' + setup->offsets[2],
         'A' + setup->offsets[1], 'A' + setup->offsets[0]);
  printf("%s rings:         %c %c %c\n", prefix, 'A' + setup->rings[2],
         'A' + setup->rings[1], 'A' + setup->rings[0]);
}

static void print_plugs(const PlugSetup plugs[SOLVER_MAX_PLUGS], double score) {
  printf("Plugboard:      ");
  int count = 0;
  for (int i = 0; i < SOLVER_MAX_PLUGS; i++) {
    if (plugs[i].plug.a == '\0' || plugs[i].plug.b == '\0')
      break;
    if (count > 0)
      printf(" ");
    printf("%c%c", plugs[i].plug.a, plugs[i].plug.b);
    count++;
  }
  if (count == 0)
    printf("(empty)");
  printf("\nScore:          %.2f\n", score);
}

int main(int argc, char **argv) {
  Plugboard *pb = setup_plugboard("AB CD EF GH IJ KL");
  print_plugboard(pb);
  printf("%s\n", pb->wiredchars);

  char *text = "HELLO THERE";
  printf("%s\n", text);
  char *encrypted = encrypt_through_plugboard(pb, text);
  printf("Encrypted: %s\n", encrypted);

  free(encrypted);
  // if (argc < 2) {
  //   usage(argv[0]);
  //   return 1;
  // }
  //
  // bool solve_mode = false;
  // bool search_rings = false;
  // const char *positional[4];
  // int positional_count = 0;
  //
  // for (int i = 1; i < argc; i++) {
  //   if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
  //     usage(argv[0]);
  //     return 0;
  //   } else if (strcmp(argv[i], "--solve") == 0) {
  //     solve_mode = true;
  //   } else if (strcmp(argv[i], "--rings") == 0) {
  //     search_rings = true;
  //   } else if (strncmp(argv[i], "--", 2) == 0) {
  //     fprintf(stderr, "Unknown option: %s\n", argv[i]);
  //     usage(argv[0]);
  //     return 1;
  //   } else {
  //     if (positional_count >=
  //         (int)(sizeof(positional) / sizeof(positional[0]))) {
  //       usage(argv[0]);
  //       return 1;
  //     }
  //     positional[positional_count++] = argv[i];
  //   }
  // }
  //
  // if (search_rings && !solve_mode) {
  //   fprintf(stderr, "--rings can only be used with --solve\\n");
  //   usage(argv[0]);
  //   return 1;
  // }
  //
  // char err[256] = {0};
  // const char *input_path = NULL;
  // const char *settings_path = NULL;
  //
  // if (solve_mode) {
  //   if (positional_count == 1) {
  //     input_path = positional[0];
  //   } else if (positional_count == 2) {
  //     settings_path = positional[0];
  //     input_path = positional[1];
  //   } else {
  //     usage(argv[0]);
  //     return 1;
  //   }
  // } else {
  //   if (positional_count != 2) {
  //     usage(argv[0]);
  //     return 1;
  //   }
  //   settings_path = positional[0];
  //   input_path = positional[1];
  // }
  //
  // char *ciphertext = malloc(MAX_INPUT_LEN);
  // if (ciphertext == NULL) {
  //   fprintf(stderr, "Out of memory\n");
  //   return 1;
  // }
  // if (read_ciphertext(input_path, ciphertext, MAX_INPUT_LEN, err,
  //                     sizeof(err)) != 0) {
  //   fprintf(stderr, "%s\n", err);
  //   free(ciphertext);
  //   return 1;
  // }
  //
  // if (!solve_mode) {
  //   EnigmaSettings settings;
  //   if (load_settings(settings_path, &settings, err, sizeof(err)) != 0) {
  //     fprintf(stderr, "%s: %s\n", settings_path, err);
  //     free(ciphertext);
  //     return 1;
  //   }
  //
  //   set_reflector(settings.reflector);
  //   char *plaintext = malloc(strlen(ciphertext) + 1);
  //   if (plaintext == NULL) {
  //     fprintf(stderr, "Out of memory\n");
  //     free(ciphertext);
  //     return 1;
  //   }
  //   strcpy(plaintext, ciphertext);
  //   encrypt_str(plaintext, settings.offset, settings.ring, settings.rotor, 3,
  //               &settings.plugboard);
  //   printf("%s\n", plaintext);
  //
  //   free(plaintext);
  //   free(ciphertext);
  //   return 0;
  // }
  //
  // EnigmaSettings seed;
  // EnigmaSettings *seed_ptr = NULL;
  // if (settings_path != NULL) {
  //   if (load_settings(settings_path, &seed, err, sizeof(err)) != 0) {
  //     fprintf(stderr, "%s: %s\n", settings_path, err);
  //     free(ciphertext);
  //     return 1;
  //   }
  //   seed_ptr = &seed;
  //   set_reflector(seed.reflector);
  // } else {
  //   set_reflector(0);
  // }
  //
  // RotorSetup candidates[SOLVER_TOP_COUNT];
  // fixrotors(candidates, ciphertext, seed_ptr, search_rings);
  //
  // printf("Top rotor candidates:\n");
  // for (int i = 0; i < SOLVER_TOP_COUNT; i++) {
  //   if (candidates[i].score <= -1e300)
  //     continue;
  //   printf("%d. score %.2f\n", i + 1, candidates[i].score);
  //   print_rotor_setup(&candidates[i], "   ");
  // }
  //
  // // Evaluate the plugboard for every top rotor candidate, not just the
  // first. char *best_plaintext = malloc(MAX_INPUT_LEN); if (best_plaintext ==
  // NULL) {
  //   fprintf(stderr, "Out of memory\n");
  //   free(ciphertext);
  //   return 1;
  // }
  // best_plaintext[0] = '\0';
  // double best_score = -1e300;
  // int best_index = -1;
  // PlugSetup best_plugs[SOLVER_MAX_PLUGS];
  // memset(best_plugs, 0, sizeof(best_plugs));
  //
  // char *plaintext = malloc(MAX_INPUT_LEN);
  // if (plaintext == NULL) {
  //   fprintf(stderr, "Out of memory\n");
  //   free(best_plaintext);
  //   free(ciphertext);
  //   return 1;
  // }
  //
  // for (int i = 0; i < SOLVER_TOP_COUNT; i++) {
  //   if (candidates[i].score <= -1e300)
  //     continue;
  //
  //   PlugSetup plugs[SOLVER_MAX_PLUGS];
  //   double score = fixplugs(plugs, ciphertext, &candidates[i],
  //                           seed_ptr != NULL ? &seed_ptr->plugboard : NULL,
  //                           plaintext, MAX_INPUT_LEN);
  //   if (score > best_score) {
  //     best_score = score;
  //     best_index = i;
  //     strcpy(best_plaintext, plaintext);
  //     memcpy(best_plugs, plugs, sizeof(best_plugs));
  //   }
  // }
  //
  // if (best_index >= 0) {
  //   printf("\nBest key:\n");
  //   print_rotor_setup(&candidates[best_index], "");
  //   print_plugs(best_plugs, best_score);
  //   printf("\nPlaintext:\n%s\n", best_plaintext);
  // } else {
  //   fprintf(stderr, "Could not find a viable rotor configuration.\n");
  // }
  //
  // free(plaintext);
  // free(best_plaintext);
  // free(ciphertext);
  free(pb);
  return 0;
}
