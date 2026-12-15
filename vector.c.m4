// m4 -DNAME=LongVector -DTYPE=int64_t < vector.c.m4 > test_vector.c

`#'include <assert.h>
`#'include <stdlib.h>
`#'include <string.h>
// `#'include "macro_lib.h"


void NAME()_init(NAME() *v, int initial_capacity) {
  v->data = (TYPE*) malloc(sizeof(TYPE) * initial_capacity);
  v->size = 0;
  v->capacity = initial_capacity;
}


void NAME()_destroy(NAME() *v) {
  free(v->data);
  v->data = NULL;
}


void NAME()_clear(NAME() *v) {
  v->size = 0;
}


void NAME()_grow(NAME() *v, int required) {
  v->capacity = (v->capacity * 2 >= required) ? (v->capacity * 2) : required;
  v->data = (TYPE*) realloc(v->data, sizeof(TYPE) * v->capacity);
}


void NAME()_resize(NAME() *v, int size) {
  assert(v->size <= v->capacity);
  if (size > v->size) {
    if (size > v->capacity) {
      NAME()_grow(v, size);
    }
    assert(size <= v->capacity);


    char *p = (char*) (v->data + v->size);
    char *e = (char*) (v->data + size);
    memset(p, 0, e-p);
  }

  v->size = size;
}


void NAME()_add_n(NAME() *v, TYPE *array, int count) {
  int prev_size = v->size;
  NAME()_resize(v, v->size + count);
  TYPE *writep = v->data + prev_size;
  for (int i=0; i < count; ++i) {
    writep[i] = array[i];
  }
}
