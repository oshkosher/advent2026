/*
  Advent of Code 2026, Day 8: Word Pass

  Ed Karrels, ed.karrels@gmail.com, December 2026
*/

#include "common.h"


void parseInput(Strings *input, char seed[20], int *pw_start, int *pw_length) {
  const char *line = Strings_get(input, 0);
  char *colon = index(line, ':');
  strncpy(seed, colon+2, 20);

  line = Strings_get(input, 1);
  colon = index(line, ':');
  toInt(colon+2, pw_start);

  line = Strings_get(input, 2);
  colon = index(line, ':');
  toInt(colon+2, pw_length);
}


void part1(char seed[20], int pw_start, int pw_length) {
  char extended[2000];
  strncpy(extended, seed, 2000);
  int len = strlen(seed);

  int iter = 0;
  while (pw_length + pw_start > len) {
    // extend password
    iter++;
    for (int pos = iter*2-2; pos >= iter-1; --pos)
      extended[len++] = extended[pos];
    extended[len] = 0;
    // printf("extended = %s, length=%d\n", extended, len);
  }

  char pw[100];
  memcpy(pw, extended + pw_start - 1, pw_length);
  pw[pw_length] = 0;
  printf("%s\n", pw);
}


/*
  after k iterations
  length = original_length + (1/2) k (k+1)
    goal_length = (1/2) iters^2 + (1/2) iters + original_length

    (1/2) iters^2 + (1/2) iters + original_length - goal_length = 0
    a = 1/2
    b = 1/2
    c = original_length - goal_length
    iters = (-b + sqrt(b**2 - 4 * a * c)) / (2 * a)
    iters = ~14142135.123
    round up: 14142136
 */
void part2(char seed[20], int64_t pw_start, int pw_length) {
  int64_t original_len = strlen(seed);
  int64_t len = original_len;
  int iter = 0;
  while (len < pw_start + pw_length) {
    ++iter;
    len += iter;
  }

  // After 14142136 iterations, length = 100000012392321
  // printf("After %d iterations, length = %" PRIi64 "\n", iter, len);

  // work backwards, tracking the position of letter until all iterations
  // have been undone
  int64_t letter_pos[16];
  for (int i=0; i < pw_length; ++i) {
    letter_pos[i] = pw_start - 1 + i;
    // printf("letter[%d] at %ld\n", i, (long)letter_pos[i]);
  }

  for (; iter > 0; --iter) {
    int64_t prev_len = len - iter;
    // printf("before iter %d len=%ld\n", iter, (long)prev_len);

    for (int i=0; i < pw_length; ++i) {
      // if this letter was moved in iteration (iter), move it back
      if (letter_pos[i] >= prev_len) {
        int64_t dist_from_end = len - letter_pos[i];
        int64_t new_pos = dist_from_end + iter - 2;
        // printf("  %ld -> %ld\n", (long)letter_pos[i], (long)new_pos);
        letter_pos[i] = new_pos;
      }
    }
    
    len = prev_len;
  }

  // for (int i=0; i < pw_length; ++i)
  //   printf("letter[%d] at %ld\n", i, (long)letter_pos[i]);

  // all the password letters have been mapped back to the seed
  // output the password
  for (int i=0; i < pw_length; ++i) {
    putchar(seed[letter_pos[i]]);
  }
  putchar('\n');
}


int main(int argc, char **argv) {
  const char *filename = "day8.in";
  if (argc >= 2) filename = argv[1];

  Strings *input = readFileStrings(filename);
  char seed[20];
  int pw_start, pw_length;
  parseInput(input, seed, &pw_start, &pw_length);
  // printf("seed '%s', start=%d, length=%d\n", seed, pw_start, pw_length);
  
  part1(seed, pw_start, pw_length);

  int64_t boost = (int64_t)100*1000*1000*1000*1000;
  // int64_t boost = 0;
  part2(seed, pw_start + boost, pw_length);
  
  Strings_destroy(input);

  return 0;
}
