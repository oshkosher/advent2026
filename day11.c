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
  char cond;  // '\0' for no condition, or '>' or '<'
} Instruction;


typedef struct {
  int64_t start, length;
} Range;


typedef struct {
  int size, capacity;
  Range *data;
} Ranges;


void Ranges_init(Ranges *rv) {
  rv->size = 0;
  rv->capacity = 100;
  rv->data = (Range*) malloc(sizeof(Range) * rv->capacity);
  assert(rv->data);
}


void Ranges_destroy(Ranges *rv) {
  free(rv->data);
}


void Ranges_add(Ranges *rv, const Range *r) {
  if (rv->size == rv->capacity) {
    rv->capacity *= 2;
    rv->data = (Range*) realloc(rv->data, sizeof(Range) * rv->capacity);
    assert(rv->data);
  }
  rv->data[rv->size++] = *r;
}


int compareRanges(const void *va, const void *vb) {
  const Range *a = (const Range*) va;
  const Range *b = (const Range*) vb;
  if (a->start < b->start) return -1;
  if (a->start > b->start) return +1;
  return 0;
}


void Ranges_condense(Ranges *rv) {
  if (rv->size < 2) return;
  
  qsort(rv->data, rv->size, sizeof(Range), compareRanges);

  /* Maintain a read pointer and write pointer.
     They start out aligned, but if a range is absorbed, the read pointer
     will step to the next one while the write pointer stays on the current. */
  Range *w = rv->data, *r = rv->data + 1, *end = rv->data + rv->size;
  while (r < end) {
    assert(w->start <= r->start);
    
    // if there's overlap, combine this range and the next
    if (w->start + w->length >= r->start) {
      int r_len = r->start + r->length - w->start;
      if (r_len > w->length)
        w->length = r_len;
      ++r;
    }
    
    ++w;
  }
  rv->size = w - rv->data;
}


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
    in->cond = 0;
    in->cond_value = 0;
  }
    
  return 1;
}


int meetsCondition(Instruction *in, int64_t value) {
  if (in->cond == '<') return value < in->cond_value;
  if (in->cond == '>') return value > in->cond_value;
  return 1;
}


int64_t apply(Instruction *in, int64_t acc) {
  if (!meetsCondition(in, acc)) return acc;
  // if (in->cond == '<' && acc >= in->cond_value) return acc;
  // if (in->cond == '>' && acc <= in->cond_value) return acc;
  return in->sign * acc + in->offset;
}


// ignore condition, just apply the inverse
int64_t applyInverse(Instruction *in, int64_t acc) {
  // forward: out = sign * in + offset
  // reverse: out - offset = sign * in
  //       -> in = sign * (out - offset)
  return in->sign * (acc - in->offset);
}


int64_t invertedRangeStart(Instruction *instr, Range *range) {
  if (instr->sign == 1) {
    return range->start - instr->offset;
  } else {
    /* -( [a .. (a+length-1)] - offset )
       -( [(a-offset) .. (a + length - 1 - offset)] )
       [ (-a - length + 1 + offset) .. (offset - a) ]

       For example, if instr is "acc == 13 - acc" and
       range = {start=20, length=5} = [20..25) = [20..24]

       -a - length + 1 + offset = -20 - 5 + 1 + 13 = -11
       offset - a = 13 - 20 = -7
       new range = [-11 .. -7] = {start=-11, length=5}
    */
    return -range->start - range->length + 1 + instr->offset;
  }
}


void part1(Strings *input) {
  int64_t acc = 412;
  Instruction instr;
  for (int i=0; i < Strings_size(input); ++i) {
    const char *line = Strings_get(input, i);
    parseInstruction(&instr, line);
    acc = apply(&instr, acc);
    printf("%s:  acc = %ld\n", line, (long)acc);
  }
  printf("%" PRIi64 "\n", acc);
}


int compareLongs(const void *av, const void *bv) {
  const int64_t *a = (const int64_t*) av;
  const int64_t *b = (const int64_t*) bv;
  if (*a < *b) return -1;
  if (*a > *b) return +1;
  return 0;
}


void copyUnique(LongVector *out, LongVector *in) {
  if (in->size == 0) return;
  
  // sort input vector
  qsort(in->data, in->size, sizeof(int64_t), compareLongs);
  int64_t prev = in->data[0];
  LongVector_add(out, prev);

  // only add one copy of each value
  for (int i=1; i < in->size; ++i) {
    if (in->data[i] != prev) {
      prev = in->data[i];
      LongVector_add(out, prev);
    }
  }
}


/*
  Working backwards:
    instructions in the form acc_out = acc_in + X:
      just invert the addition
      acc_in = acc_out - X
    acc_out = X - acc_in:
      acc_in = X - acc_out

    With conditionals, consider the set N of all current outputs,
    and the set T, the set of all inputs that would yield those outputs
    if the condition was met.
    Eliminate from N values that meet the condition.
      Or include values from N which do not meet the condiion.
    Eliminate from T values that don't meet the condition.
      Or include values from T which do meet the condition.
      

    acc = 2026
    
  acc = acc + -359

    acc = acc + 359 = 2385
  
  acc = 4769 - acc if acc < 2385

    branch taken:
      acc = 4769 - 2385 = 2384
    branch not taken:
      2385

    {2384, 2385}
  
  acc = acc + -1 if acc < 2384

    branch taken: 2385, 2386
      neither meet the condition, so are eliminate
    branch not taken: 2384, 2385

    {2384, 2385}
  
  acc = 4765 - acc if acc < 2382
    not: 2384, 2385  both fail
    taken: 2381, 2380  both pass
    {2380, 2381, 2384, 2385}
    
  acc = acc + 1 if acc > 2380
    N = {2380, 2381, 2384, 2385}  keep 2380
    T = {2379, 2380, 2383, 2384}  keep 2383, 2384
    {2380, 2383, 2384}
  acc = 4773 - acc if acc > 2385
  acc = 3937 - acc
  acc = acc + -8 if acc > 1554
  acc = acc + 513
  acc = 2109 - acc if acc > 1055
  acc = 1538 - acc
  acc = acc + 48 if acc < 460
    
 */

void part2_v1(Strings *input) {
  LongVector outs, ins;
  LongVector_init(&outs, 100);
  LongVector_init(&ins, 100);

  LongVector_add(&outs, 2026);

  Instruction instr;
  for (int line_no = Strings_size(input)-1; line_no >= 0 ; --line_no) {
    const char *line = Strings_get(input, line_no);
    parseInstruction(&instr, line);

    if (instr.cond) {
      // include values from 'outs' which do not meet the condition
      for (int i=0; i < outs.size; ++i) {
        int64_t value = outs.data[i];
        if (!meetsCondition(&instr, value)) {
          LongVector_add(&ins, value);
        }

        int64_t input = applyInverse(&instr, value);
        if (meetsCondition(&instr, input)) {
          LongVector_add(&ins, input);
        }
      }
      
      LongVector_clear(&outs);
      // copy unique values from ins to outs
      copyUnique(&outs, &ins);
      LongVector_clear(&ins);

    }

    else {
      // if no condition, just invert all the outputs
      for (int i=0; i < outs.size; ++i) {
        outs.data[i] = applyInverse(&instr, outs.data[i]);
      }
      
    }
    printf("%d: %d inputs\n", line_no, outs.size);
    for (int i=0; i < outs.size; ++i)
      printf(" %ld", (long) outs.data[i]);
    putchar('\n');
    fflush(stdout);
    
  }

  printf("%d\n", outs.size);

  LongVector_destroy(&ins);
  LongVector_destroy(&outs);
}


// Add to dest whatever subrange of r is excluded by the condition in instr
void addExcludedRange(Ranges *dest, Instruction *instr, const Range *r) {
  if (instr->cond == '<') {
    // the entire range meets the condition, so include none of it
    if (r->start + r->length - 1 < instr->cond_value)
      return;

    // none of the range meets the condition, so include all of it
    if (r->start >= instr->cond_value) {
      Ranges_add(dest, r);
      return;
    }

    // the range is split. include only the end
    assert(r->start < instr->cond_value &&
           r->start + r->length - 1 >= instr->cond_value);
          
    Range part = {
      instr->cond_value,
      r->start + r->length - instr->cond_value
    };
    Ranges_add(dest, &part);
  }

  else {
    assert(instr->cond == '>');
    
    // the entire range meets the condition, so include none of it
    if (r->start > instr->cond_value)
      return;

    // none of the range meets the condition, so include all of it
    if (r->start + r->length - 1 <= instr->cond_value) {
      Ranges_add(dest, r);
      return;
    }

    // the range is split. include only the beginning
    assert(r->start <= instr->cond_value &&
           r->start + r->length - 1 > instr->cond_value);
          
    Range part = {
      r->start, 
      instr->cond_value - r->start + 1
    };
    Ranges_add(dest, &part);
  }
}


// Add to dest whatever subrange of r is included by the condition in instr
void addIncludedRange(Ranges *dest, Instruction *instr, const Range *r) {
  if (instr->cond == '<') {
    // the entire range meets the condition, so include all of it
    if (r->start + r->length - 1 < instr->cond_value) {
      Ranges_add(dest, r);
      return;
    }
    
    // none of the range meets the condition, so include none of it
    if (r->start >= instr->cond_value)
      return;

    // the range is split. include only the end
    assert(r->start < instr->cond_value &&
           r->start + r->length - 1 >= instr->cond_value);
          
    Range part = {
      r->start,
      instr->cond_value - r->start
    };
    Ranges_add(dest, &part);
  }

  else {
    assert(instr->cond == '>');
    
    // the entire range meets the condition, so include all of it
    if (r->start > instr->cond_value) {
      Ranges_add(dest, r);
      return;
    }

    // none of the range meets the condition, so include none of it
    if (r->start + r->length - 1 <= instr->cond_value)
      return;

    // the range is split. include only the beginning
    assert(r->start <= instr->cond_value &&
           r->start + r->length - 1 > instr->cond_value);
          
    Range part = {
      instr->cond_value + 1,
      r->start + r->length - instr->cond_value - 1
    };
    Ranges_add(dest, &part);
  }
}


void part2_v2(Strings *input) {
  Ranges range_list1, range_list2;
  Ranges_init(&range_list1);
  Ranges_init(&range_list2);
  Ranges *range_list = &range_list1, *next_range_list = &range_list2;

  Range range = {2026, 1};
  Ranges_add(range_list, &range);

  Instruction instr;
  for (int line_no = Strings_size(input)-1; line_no >= 0 ; --line_no) {
    const char *line = Strings_get(input, line_no);
    parseInstruction(&instr, line);

    if (!instr.cond) {
      // no condition, just invert all the ranges
      for (int i=0; i < range_list->size; ++i) {
        Range *r = range_list->data + i;
        r->start = invertedRangeStart(&instr, r);
      }

      /* XXX no need to sort--if sign == +1 they're still ordered,
         and if sign == -1 they just need to be reversed */

    } else {

      next_range_list->size = 0;
      
      for (int i=0; i < range_list->size; ++i) {
        Range *r = range_list->data + i;
        
        // include ranges which do not meet the condition
        addExcludedRange(next_range_list, &instr, r);

        // include inverted ranges which do meet the condition
        Range inverted = {
          invertedRangeStart(&instr, r),
          r->length
        };
        addIncludedRange(next_range_list, &instr, &inverted);
      }

      // swap in and out
      Ranges *tmp = next_range_list;
      next_range_list = range_list;
      range_list = tmp;
      next_range_list->size = 0;
    }

    Ranges_condense(range_list);

    printf("%d \"%s\" %d ranges:", line_no, line, range_list->size);
    int64_t input_count = 0;
    for (int i=0; i < range_list->size; ++i) {
      Range *r = range_list->data + i;
      input_count += r->length;
      printf(" %ld-%ld", (long)r->start, (long)(r->start + r->length - 1));
    }
    printf("\ntotal %ld values\n\n", (long)input_count);
    /*
    for (int i=0; i < outs.size; ++i)
      printf(" %ld", (long) outs.data[i]);
    putchar('\n');
    */
    fflush(stdout);
    
  }

  // 234373282623239 is too high
  
  printf("%d\n", range_list->size);

  Ranges_destroy(&range_list1);
  Ranges_destroy(&range_list2);
}


int main(int argc, char **argv) {
  const char *filename = "day11.in";
  if (argc >= 2) filename = argv[1];

  Strings *input = readFileStrings(filename);
  
  part1(input);
  part2_v2(input);
  
  Strings_destroy(input);

  return 0;
}
