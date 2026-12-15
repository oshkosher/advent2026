// m4 -DNAME=LongVector -DTYPE=int64_t < vector.h.m4 > test_vector.h

// `#'include <stdint.h>

typedef struct {
  TYPE *data;
  int size, capacity;
} NAME();

void NAME()_init(NAME() *v, int initial_capacity);
void NAME()_destroy(NAME() *v);
void NAME()_clear(NAME() *v);
void NAME()_grow(NAME() *v, int required);
void NAME()_resize(NAME() *v, int size);
void NAME()_add_n(NAME() *v, TYPE* array, int count);

`#'define NAME()_insure_capacity(v, required) do { \
    if ((v)->capacity < (required)) { \
      NAME()_grow(v, required); \
    } } while(0)

`#'define NAME()_add(v, e) do { \
    NAME()_insure_capacity((v), (v)->size+1); \
    (v)->data[(v)->size] = (e); \
    (v)->size++; \
  } while (0)

`#'define NAME()_addp(v, e) do { \
    NAME()_insure_capacity((v), (v)->size+1); \
    (v)->data[(v)->size] = *(e); \
    (v)->size++; \
  } while (0)

`#'define NAME()_size(v) ((v)->size)
`#'define NAME()_get(v, i) ((v)->data[(i)])
`#'define NAME()_getp(v, i) ((v)->data + (i))
`#'define NAME()_set(v, i, e) do {(v)->data[(i)] = (e);} while (0)
