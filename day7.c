/*
  Advent of Code 2026, Day 7: Lava Flows

  Recursive definition of position, converted to big linear algebra problem.

  Ed Karrels, ed.karrels@gmail.com, December 2026
*/

#include "common.h"

#define MAX_KEY_LEN 6

// inefficient linear search, but there are only 812 lines, so it
// won't be an issue
int findDefinition(const char *key, Strings *input) {
  int key_len = strlen(key), n = Strings_size(input);
  for (int i=0; i < n; ++i) {
    const char *line = Strings_get(input, i);
    if (!strncmp(line, key, key_len) && line[key_len] == ' ')
      return i;
  }
  return -1;
}


Point computePosition(const char *key, Strings *input) {
  Point result;
  // printf("computePosition %s...\n", key);
  int def_idx = findDefinition(key, input);
  if (def_idx == -1) {
    printf("Failed to find definition for %s\n", key);
    exit(1);
  }

  const char *def = Strings_get(input, def_idx);
  const char *pos = def + strlen(key);
  assert(0 == strncmp(pos, " is ", 4));
  pos += 4;

  // "X is at 123,456"
  if (!strncmp(pos, "at ", 3)) {
    pos += 3;
    if (2 != sscanf(pos, "%d,%d", &result.r, &result.c)) {
      printf("Failed to parse direct %s\n", def);
      exit(1);
    }
    //printf("  direct %d,%d\n", result.r, result.c);
  }

  else if (!strncmp(pos, "between ", 8)) {
    pos += 8;
    char ident1[7], ident2[7];
    if (2 != sscanf(pos, "%6s and %6s", ident1, ident2)) {
      printf("Failed to parse interp %s\n", def);
      exit(1);
    }

    // printf("  btwn %s and %s\n", ident1, ident2);

    Point p1 = computePosition(ident1, input);
    Point p2 = computePosition(ident2, input);
    result.r = (p1.r + p2.r) / 2;
    result.c = (p1.c + p2.c) / 2;
    // printf("  btwn result: %d, %d\n", result.r, result.c);
  }

  else {
    int dr, dc;
    char ident[7];
    if (3 != sscanf(pos, "%d,%d from %6s", &dr, &dc, ident)) {
      printf("Failed to parse rel %s\n", def);
      exit(1);
    }

    // printf("  from %s %+d, %+d\n", ident, dr, dc);
    
    Point from = computePosition(ident, input);
    result.r = from.r + dr;
    result.c = from.c + dc;
    // printf("  rel %d, %d\n", result.r, result.c);
  }

  return result;
}


void part1(Strings *input) {
  Point pos = computePosition("SHOVEL", input);
  printf("shovel at %d,%d\n", pos.r, pos.c);
}


void part2(Strings *input) {
  // Point pos = computePosition("X", input);
  // printf("X at %d,%d\n", pos.r, pos.c);
}


int main(int argc, char **argv) {
  const char *filename = "day7.in";
  if (argc >= 2) filename = argv[1];

  Strings *input = readFileStrings(filename);
  
  // part1(input);
  part2(input);
  
  Strings_destroy(input);

  return 0;
}
