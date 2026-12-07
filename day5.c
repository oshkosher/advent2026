/*
  Advent of Code 2026, Day 5: Rhythmic Factory

  Count reachable values given a set of number transformations.

  This gave me flashbacks to Keypad Conundrum (2024 day 21)

  Ed Karrels, ed.karrels@gmail.com, December 2026
*/

#include "common.h"


enum ButtonType {BT_APPEND, BT_MULT, BT_DIV, BT_REPLACE, BT_OCT, BT_BKSP};

typedef struct {
  enum ButtonType type;
  int value1, value2;
} Button;


void printButton(const Button *b) {
  switch (b->type) {
  case BT_APPEND: printf("[%d]", b->value1); break;
  case BT_MULT: printf("[*%d]", b->value1); break;
  case BT_DIV: printf("[/%d]", b->value1); break;
  case BT_REPLACE: printf("[%d->%d]", b->value1, b->value2); break;
  case BT_OCT: printf("[oct]"); break;
  case BT_BKSP: printf("[bksp]"); break;
  }
}


int applyButton(const Button *b, const int input) {
  int result = 0;
  
  switch (b->type) {
  case BT_APPEND:
    result = input * 10 + b->value1;
    break;
  case BT_MULT:
    result = input * b->value1;
    break;
  case BT_DIV:
    result = input / b->value1;
    break;
  case BT_REPLACE:
    {
      if (input == 0 && b->value1 == 0) {
        result = b->value2;
        break;
      }

      int factor = 1;
      int value = input;
      while (value) {
        int digit = value % 10;
        value = value / 10;
        if (digit == b->value1) {
          digit = b->value2;
        }
        result += factor * digit;
        factor *= 10;
      }
    }
    break;
    
  case BT_OCT:
    {
      int factor = 1;
      int value = input;
      while (value) {
        int octet = value % 8;
        value = value / 8;
        result += factor * octet;
        factor *= 10;
      }
    }
    break;
    
  case BT_BKSP:
    result = input / 10;
    break;
  }

  // if the result exceeds 9999, return the input value
  if (result > 9999)
    return input;
  else
    return result;
}


/* Parse one button description at (s), filling in (button), and return
   a pointer to the character after the ']' at the end of the button
   description. */
const char *readButton(const char *s, Button *button) {
  button->value1 = button->value2 = 0;
  
  // skip until '['
  while (*s && *s != '[') ++s;

  if (!*s) {
    printf("Error: end of string reached in readButton\n");
    exit(1);
  }

  // long tmp;
  char *endp;
  ++s;

  // either [A] or [A->B]
  if ('0' <= *s && *s <= '9') {
    button->value1 = (int) strtol(s, &endp, 10);
    assert(endp != s);
    s = endp;
    if (*s == ']') {
      button->type = BT_APPEND;
    } else {
      assert(s[0] == '-' && s[1] == '>');
      button->type = BT_REPLACE;
      s += 2;
      button->value2 = (int) strtol(s, &endp, 10);
      assert(endp != s);
      s = endp;
    }
  }
    
  else if (*s == '*') {
    button->type = BT_MULT;
    ++s;
    button->value1 = strtol(s, &endp, 10);
    assert(endp != s);
    s = endp;
  }

  else if (*s == '/') {
    button->type = BT_DIV;
    ++s;
    button->value1 = strtol(s, &endp, 10);
    assert(endp != s);
    s = endp;
  }

  else if (*s == 'o') {
    assert(!strncmp(s, "oct", 3));
    button->type = BT_OCT;
    s += 3;
  }

  else if (*s == 'b') {
    assert(!strncmp(s, "bksp", 4));
    button->type = BT_BKSP;
    s += 4;
  }

  assert(*s == ']');
  return s+1;
}


void parseInput(const char *line, int *n_buttons, Button **buttonsp) {
  // count number of '[' characters, which will be the number of buttons
  *n_buttons = 0;
  for (const char *p = line; *p; ++p)
    if (*p == '[')
      ++*n_buttons;

  Button *buttons = (Button*) malloc(sizeof(Button) * *n_buttons);
  *buttonsp = buttons;

  const char *p = line;
  for (int i=0; i < *n_buttons; ++i) {
    p = readButton(p, &buttons[i]);
    // oprintButton(buttons + i);
  }
}


// unit tests for each button type
void test() {
  Button b;
  b.type = BT_APPEND;
  b.value1 = 5;

  assert(applyButton(&b, 0) == 5);
  assert(applyButton(&b, 11) == 115);

  b.type = BT_MULT;
  b.value1 = 2;
  assert(applyButton(&b, 0) == 0);
  assert(applyButton(&b, 3) == 6);
  assert(applyButton(&b, 123) == 246);
  assert(applyButton(&b, 450) == 900);
  assert(applyButton(&b, 900) == 1800);
  assert(applyButton(&b, 1800) == 3600);
  assert(applyButton(&b, 3600) == 7200);
  assert(applyButton(&b, 7200) == 7200);

  b.type = BT_DIV;
  b.value1 = 3;
  assert(applyButton(&b, 0) == 0);
  assert(applyButton(&b, 21) == 7);
  assert(applyButton(&b, 8) == 2);

  b.type = BT_REPLACE;
  b.value1 = 2;
  b.value2 = 7;
  assert(applyButton(&b, 0) == 0);
  assert(applyButton(&b, 2) == 7);
  assert(applyButton(&b, 20) == 70);
  assert(applyButton(&b, 1357) == 1357);
  assert(applyButton(&b, 2529) == 7579);

  b.value1 = 0;
  b.value2 = 7;
  assert(applyButton(&b, 300) == 377);
  assert(applyButton(&b, 0) == 7);
  
  b.type = BT_OCT;
  assert(applyButton(&b, 0) == 0);
  assert(applyButton(&b, 1) == 1);  
  assert(applyButton(&b, 7) == 7);  
  assert(applyButton(&b, 8) == 10);  
  assert(applyButton(&b, 15) == 17);  
  assert(applyButton(&b, 16) == 20);  
  assert(applyButton(&b, 64) == 100);
  assert(applyButton(&b, 1234) == 2322);
  assert(applyButton(&b, 2322) == 4422);
  assert(applyButton(&b, 4422) == 4422);  // 10506 overflows

  b.type = BT_BKSP;
  assert(applyButton(&b, 0) == 0);
  assert(applyButton(&b, 3) == 0);
  assert(applyButton(&b, 30) == 3);
  assert(applyButton(&b, 39) == 3);
  assert(applyButton(&b, 1234) == 123);
  assert(applyButton(&b, 123) == 12);
  assert(applyButton(&b, 12) == 1);
  assert(applyButton(&b, 1) == 0);
  
  printf("test ok\n");
}


/* given sorted array, return sum of unique value */
int sumUnique(IntVector *v) {
  if (v->size == 0) return 0;

  int sum = 0;
  int prev = v->data[0];
  for (int i=1; i < v->size; ++i) {
    if (v->data[i] != prev) {
      sum += prev;
      // printf("  %d\n", prev);
      prev = v->data[i];
    }
  }

  sum += prev;
  // printf("  %d\n", prev);

  return sum;
}
  

void part1(int n_buttons, const Button *buttons) {
  IntVector seen;
  IntVector_init(&seen, 100);
  
  // printf("0: (no buttons pushed)\n");
  for (int b0 = 0; b0 < n_buttons; ++b0) {
    int v0 = applyButton(buttons + b0, 0);
    IntVector_add(&seen, v0);
    /*
    printf("%d: ", v0);
    printButton(buttons + b0);
    putchar('\n');
    */
    
    for (int b1 = 0; b1 < n_buttons; ++b1) {
      int v1 = applyButton(buttons + b1, v0);
      IntVector_add(&seen, v1);
      /*
      printf("%d: ", v1);
      printButton(buttons + b0);
      printButton(buttons + b1);
      putchar('\n');
      */

      for (int b2 = 0; b2 < n_buttons; ++b2) {
        int v2 = applyButton(buttons + b2, v1);
        IntVector_add(&seen, v2);
        /*
        printf("%d: ", v2);
        printButton(buttons + b0);
        printButton(buttons + b1);
        printButton(buttons + b2);
        putchar('\n');
        */
      }
    }
  }

  sortInts(seen.size, seen.data);
  int sum_unique = sumUnique(&seen);
  
  IntVector_destroy(&seen);

  printf("%d\n", sum_unique);
}


/* Recursively try pushing every button at every value seen. */
void tryButtons(int value, int visited[],
                int n_buttons, const Button *buttons) {

  assert(0 <= value && value <= 9999);
  if (visited[value]) return;
  visited[value] = 1;

  for (int b=0; b < n_buttons; ++b) {
    int output = applyButton(buttons + b, value);
    if (!visited[output])
      tryButtons(output, visited, n_buttons, buttons);
  }
}


void part2(int n_buttons, const Button *buttons) {
  /* Array of flags noting which values have been processed already.
     The maximum value is 9999, so visited[] only needs to contain 10000
     elements. */
  int visited[10000] = {0};

  // starting at 0, recursively try every button
  tryButtons(0, visited, n_buttons, buttons);

  int sum = 0;
  for (int i=0; i < 10000; ++i)
    if (visited[i])
      sum += i;

  printf("%d\n", sum);
}


int main(int argc, char **argv) {
  const char *filename = "day5.in";
  if (argc >= 2) filename = argv[1];

  Strings *input = readFileStrings(filename);
  int n_buttons;
  Button *buttons;
  parseInput(Strings_get(input, 0), &n_buttons, &buttons);
  Strings_destroy(input);

  /*
  for (int i=0; i < n_buttons; ++i)
    printButton(buttons + i);
  */

  // test();
  
  part1(n_buttons, buttons);
  part2(n_buttons, buttons);

  free(buttons);

  return 0;
}
