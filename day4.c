/*
  Advent of Code 2026, Day 4: Perilous Pier

  Finding repeating patterns to match a string with gaps.
  
  Ed Karrels, ed.karrels@gmail.com, December 2026
*/

#include "common.h"


int tryPatternLen(int len, char buf[], const char *str) {
  // fill pattern buffer with '?'
  memset(buf, '?', len);
  buf[len] = 0;

  int bi = 0;  // buffer index
  for (int si=0; str[si]; ++si) {
    char c = str[si];
    
    if (c != '?') {

      if (buf[bi] == '?') {
        // unassigned slot in the pattern
        buf[bi] = c;
      }

      else if (buf[bi] != c) {
        // fail
        return 0;
      }
    }
    if (++bi == len) bi = 0;
  }

  // printf("%s: %s (%d)\n", str, buf, len);
    
  return 1;
}


int minimumPatternLength(const char *str) {
  char buf[20];
  int str_len = strlen(str);
  assert(20 > str_len);

  for (int len = 1; len < str_len; ++len)
    if (tryPatternLen(len, buf, str))
      return len;

  // worst case: the length of the input string
  return str_len;
}


void part1(Strings *input) {
  int instr_count = 0, n_lines = Strings_size(input);
  for (int i=0; i < n_lines; ++i) {
    instr_count += minimumPatternLength(Strings_get(input, i));
  }
  printf("%d\n", instr_count);
}


void part2(Strings *input) {

}


int main(int argc, char **argv) {
  const char *filename = "day4.in";
  if (argc >= 2) filename = argv[1];

  Strings *input = readFileStrings(filename);
  
  part1(input);
  part2(input);
  
  Strings_destroy(input);

  return 0;
}
