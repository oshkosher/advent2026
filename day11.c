/*
  Advent of Code 2026, Day 11: Sprawling Warehouse

  Ed Karrels, ed.karrels@gmail.com, December 2026
*/

#include "common.h"


/* acc = sign * acc + offset */
typedef struct {
  int64_t offset;
  int64_t cond_value;
  int sign;
  char cond;  // ' ' for no condition, or '>' or '<'
} Instruction;


int parseInstruction(Instruction *in, const char *str) {
  Strings *words = splitStringC(str, " ");
  assert(!strcmp(Strings_get(words, 0), "acc"));
  assert(!strcmp(Strings_get(words, 1), "="));

  // acc = acc + <number>
  if (!strcmp(Strings_get(words, 2), "acc")) {
    assert(Strings_get(words, 3)[0] == '+');
    in->sign = +1;
    toLong(Strings_get(words, 4), &in->offset);
  } else {
    // acc = <number> - acc
    toLong(Strings_get(words, 2), &in->offset);
    assert(Strings_get(words, 3)[0] == '-');
    in->sign = -1;
    assert(!strcmp(Strings_get(words, 4), "acc"));
  }

  // has condition
  if (Strings_size(words) > 5) {
    assert(!strcmp(Strings_get(words, 5), "if"));
    assert(!strcmp(Strings_get(words, 6), "acc"));
    in->cond = Strings_get(words, 7)[0];
    assert(in->cond == '<' || in->cond == '>');
    toLong(Strings_get(words, 8), &in->cond_value);
  } else {
    in->cond = ' ';
    in->cond_value = 0;
  }
    
  return 1;
}


int64_t apply(Instruction *in, int64_t acc) {
  if (in->cond == '<' && acc >= in->cond_value) return acc;
  if (in->cond == '>' && acc <= in->cond_value) return acc;
  return in->sign * acc + in->offset;
}


void part1(Strings *input) {
  int64_t acc = 2026;
  Instruction instr;
  for (int i=0; i < Strings_size(input); ++i) {
    const char *line = Strings_get(input, i);
    parseInstruction(&instr, line);
    acc = apply(&instr, acc);
    // printf("%s:  acc = %ld\n", line, (long)acc);
  }
  printf("%" PRIi64 "\n", acc);
}


void part2(Strings *input) {

}


int main(int argc, char **argv) {
  const char *filename = "day11.in";
  if (argc >= 2) filename = argv[1];

  Strings *input = readFileStrings(filename);
  
  part1(input);
  part2(input);
  
  Strings_destroy(input);

  return 0;
}
