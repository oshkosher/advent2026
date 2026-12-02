/*
  Advent of Code 2026, Day 2: Fulminating Farmland

  Stepping through modular residues.

  Ed Karrels, ed.karrels@gmail.com, December 2026
*/

#include "common.h"


const int LETTER_MOD[256] = {['r'] = 0, ['o'] = 1, ['y'] = 2,
                             ['g'] = 3, ['b'] = 4, ['v'] = 5};

int letterMod(char c) {
  return LETTER_MOD[(int)c];
}


int sequenceCost(const char *line) {
  int pos = 0;
  for (const char *rd = line; *rd; ++rd) {
    int lm = letterMod(*rd);
    int pm = pos % 6;

    // advance until (pos % 6) == letterMod(*rd)
    if (lm <= pm) lm += 6;
    pos += lm - pm;
    
    // printf("%c: %d\n", *rd, pos);
  }
  return pos;
}


void part1(const char *line) {
  printf("%d\n", sequenceCost(line));
}  


const int LETTER_ORDER[256] = {['r'] = 0, ['v'] = 1, ['b'] = 2,
                               ['g'] = 3, ['y'] = 4, ['o'] = 5};


int compareLetters(const void *va, const void *vb) {
  char a = *(const char*) va;
  char b = *(const char*) vb;
  
  int idx_a = LETTER_ORDER[(int)a];
  int idx_b = LETTER_ORDER[(int)b];

  if (idx_a < idx_b) return -1;
  if (idx_a > idx_b) return +1;
  return 0;
}


void part2(char *line) {
  qsort(line, strlen(line), 1, compareLetters);
  // printf("%s: %d\n", line, sequenceCost(line));
  printf("%d\n", sequenceCost(line));

  /* it would be more efficient to just count the instances of each
     letter, add 6 for each repeat, and use letterMod for each transition */
}


int main(int argc, char **argv) {
  const char *filename = "day2.in";
  if (argc >= 2) filename = argv[1];

  Strings *input = readFileStrings(filename);
  char *line = Strings_get(input, 0);
  
  part1(line);
  part2(line);
  
  Strings_destroy(input);

  return 0;
}
