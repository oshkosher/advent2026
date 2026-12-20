/*
  Advent of Code 2026, Day 7: Lava Flows

  Recursive definition of position, converted to big linear algebra problem.

  Ed Karrels, ed.karrels@gmail.com, December 2026
*/

#include "common.h"

#define MAX_KEY_LEN 6

#define RULE_ABS 0
#define RULE_REL 1
#define RULE_BTWN 2

typedef struct {
  int type;
  char name1[7], name2[7], name3[7];
  int x, y;
} Rule;


// find the given variable name, return the index or -1 if not found
// linear search, just to make it simple
int findVar(const char *name, int count, char vars[][8]) {
  for (int i=0; i < count; ++i)
    if (!strcmp(name, vars[i])) return i;
  return -1;
}


int addVar(const char *name, int *count, char vars[][8]) {
  int existing = findVar(name, *count, vars);
  if (existing != -1) return 0;

  strcpy(vars[*count], name);
  ++*count;
  return 1;
}


void readRule(Rule *rule, const char *line) {
  // memset(rule, 0, sizeof(Rule));

  const char *pos = strchr(line, ' ');
  assert(pos && pos > line && pos - line <= 6);
  memcpy(rule->name1, line, pos-line);
  rule->name1[pos-line] = 0;
  
  assert(0 == strncmp(pos, " is ", 4));
  pos += 4;

  // "A is at 10606,13707"
  if (!strncmp(pos, "at ", 3)) {
    rule->type = RULE_ABS;
    pos += 3;
    if (2 != sscanf(pos, "%d,%d", &rule->x, &rule->y)) {
      printf("Failed to parse direct %s\n", line);
      exit(1);
    }
    //printf("  direct %d,%d\n", result.r, result.c);
  }

  // "SHOVEL is between F and C"
  else if (!strncmp(pos, "between ", 8)) {
    rule->type = RULE_BTWN;
    pos += 8;
    if (2 != sscanf(pos, "%6s and %6s", rule->name2, rule->name3)) {
      printf("Failed to parse btwn %s\n", line);
      exit(1);
    }
  }

  // "C is -91,+60 from D"
  else {
    rule->type = RULE_REL;
    if (3 != sscanf(pos, "%d,%d from %6s", &rule->x, &rule->y, rule->name2)) {
      printf("Failed to parse rel %s\n", line);
      exit(1);
    }
  }
}


void printRule(Rule *rule) {
  switch (rule->type) {
  case RULE_ABS:
    printf("%s is at %d,%d\n", rule->name1, rule->x, rule->y);
    break;
  case RULE_REL:
    printf("%s is %d,%d from %s\n", rule->name1, rule->x, rule->y, rule->name2);
    break;
  case RULE_BTWN:
    printf("%s is between %s and %s\n", rule->name1, rule->name2, rule->name3);
    break;
  default:
    assert(0);
  }
}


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
  printf("%d,%d\n", pos.r, pos.c);
}


int compareNames(const void *va, const void *vb) {
  const char *a = (const char*) va;
  const char *b = (const char*) vb;
  return strcmp(a, b);
}


/* 920 unique names in the file */
void part2(Strings *input) {
  Rule rules[1000] = {0};
  int n_rules = input->size;
  assert(n_rules < 1000);
  
  char vars[1000][8] = {0};
  int n_vars = 0;

  for (int i=0; i < n_rules; ++i) {
    readRule(rules + i, Strings_get(input, i));
    // printRule(rules + i);
    addVar(rules[i].name1, &n_vars, vars);
    if (rules[i].type == RULE_ABS) continue;
    addVar(rules[i].name2, &n_vars, vars);
    if (rules[i].type == RULE_REL) continue;
    addVar(rules[i].name3, &n_vars, vars);
    assert(n_vars < 1000);
  }

  qsort(vars, n_vars, 8, compareNames);

  // vars are now sorted, and the last one is X

  /* Create two matrices, one for each coordinate.
     One definition per row, one column per variable plus a column
     for constants.

     'at' definition
      V is at 19258,10742
    
      cols:     V       1
                1   19258

      'rel' definition
      PKC is +260,+86 from FCV
        PKC1 = FCV1 + 260
        PKC2 = FCV2 + 86

      cols:    PKC1  FCV1     1
                  1    -1   260
    
      'btwn' definition
      JVFP is between PGVDP and NDS
        JVFP = 1/2 PGVDP + 1/2 NDS

      cols:  JVFP  PGVDP   NDS   1
                1   -1/2  -1/2   0
  */

  Matrix m1, m2;
  Matrix_init(&m1, n_rules, n_vars + 1);
  Matrix_init(&m2, n_rules, n_vars + 1);
  int last_col = n_vars;
  int col1, col2, col3;
  Fraction negative_half;
  Fraction_set(&negative_half, -1, 2);

  for (int ri=0; ri < n_rules; ++ri) {
    Rule *rule = rules + ri;
    col1 = findVar(rule->name1, n_vars, vars);
    if (rule->name2[0]) col2 = findVar(rule->name2, n_vars, vars);
    if (rule->name3[0]) col3 = findVar(rule->name3, n_vars, vars);
    
    switch (rule->type) {
    case RULE_ABS:
      Matrix_seti(&m1, ri, col1, 1);
      Matrix_seti(&m1, ri, last_col, rule->x);
      Matrix_seti(&m2, ri, col1, 1);
      Matrix_seti(&m2, ri, last_col, rule->y);
      break;
      
    case RULE_REL:
      Matrix_seti(&m1, ri, col1, 1);
      Matrix_seti(&m1, ri, col2, -1);
      Matrix_seti(&m1, ri, last_col, rule->x);
      Matrix_seti(&m2, ri, col1, 1);
      Matrix_seti(&m2, ri, col2, -1);
      Matrix_seti(&m2, ri, last_col, rule->y);
      break;
      
    case RULE_BTWN:
      Matrix_seti(&m1, ri, col1, 1);
      Matrix_set(&m1, ri, col2, negative_half);
      Matrix_set(&m1, ri, col3, negative_half);
      Matrix_seti(&m1, ri, last_col, 0);
      Matrix_seti(&m2, ri, col1, 1);
      Matrix_set(&m2, ri, col2, negative_half);
      Matrix_set(&m2, ri, col3, negative_half);
      Matrix_seti(&m2, ri, last_col, 0);
      break;
    }

  }

  Matrix_row_reduce(&m1);
  Matrix_row_reduce(&m2);
  
  int x_col = findVar("X", n_vars, vars);
  if (x_col == -1) return;
  
  Fraction value;
  
  value = Matrix_get(&m1, m1.height-1, x_col);
  assert(value.numer == 1 && value.denom == 1);
  value = Matrix_get(&m1, m1.height-1, m1.width-1);
  assert(value.denom == 1);
  int coord1 = value.numer;

  value = Matrix_get(&m2, m2.height-1, x_col);
  assert(value.numer == 1 && value.denom == 1);
  value = Matrix_get(&m2, m2.height-1, m2.width-1);
  assert(value.denom == 1);
  int coord2 = value.numer;

  printf("%d,%d\n", coord1, coord2);

  Matrix_destroy(&m2);
  Matrix_destroy(&m1);
}


int main(int argc, char **argv) {
  const char *filename = "day7.in";
  if (argc >= 2) filename = argv[1];

  Strings *input = readFileStrings(filename);
  
  part1(input);
  part2(input);
  
  Strings_destroy(input);

  return 0;
}
