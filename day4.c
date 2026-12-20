/*
  Advent of Code 2026, Day 4: Perilous Pier

  Finding repeating patterns to match a string with wildcard characters.
  
  Ed Karrels, ed.karrels@gmail.com, December 2026
*/

#include "common.h"


/*
  Given a buffer of length (len) to work with, see if a pattern
  of length (len) can be make to match (str).

  This works by initially filling the buffer with wildcard '?' symbols,
  then stepping through the string while cycling through the buffer.
  
   - If a '?' wildcard is encountered in the string, then it doesn't
     matter what's in the buffer.
     
   - If a non-wildcard character in the string is aligned with a wildcard
     '?' in the buffer, then assign that character to the position in
     the buffer.

   - If both are non-wildcard and they match, then continue. Otherwise
     this is a fail and this pattern length won't work.

   Returns 1 on success and 0 on failure.
 */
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
  int str_len = strlen(str);
  char *buf = (char*) malloc(str_len + 1);

  // worst case: the length of the input string
  int result = str_len;
  
  for (int len = 1; len < str_len; ++len) {
    if (tryPatternLen(len, buf, str)) {
      result = len;
      break;
    }
  }

  free(buf);
  
  return result;
}


void part1(Strings *input) {
  int instr_count = 0, n_lines = Strings_size(input);
  for (int i=0; i < n_lines; ++i) {
    instr_count += minimumPatternLength(Strings_get(input, i));
  }
  printf("%d\n", instr_count);
}


void part2(Strings *input_all) {
  char *big_input = Strings_join(input_all, "");
  // printf("big input: %s\n", big_input);

  int len = minimumPatternLength(big_input);
  printf("%d\n", len);
  
  free(big_input);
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
