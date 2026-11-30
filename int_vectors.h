#ifndef __INT_VECTORS_H__
#define __INT_VECTORS_H__


#include <stdint.h>

typedef struct {
  int *data;
  int size, capacity;
} IntVector;

void IntVector_init(IntVector *v, int initial_capacity);
void IntVector_destroy(IntVector *v);
void IntVector_clear(IntVector *v);
void IntVector_grow(IntVector *v, int required);
void IntVector_resize(IntVector *v, int size);
void IntVector_add_n(IntVector *v, int* array, int count);

#define IntVector_insure_capacity(v, required) do { \
    if ((v)->capacity < (required)) { \
      IntVector_grow(v, required); \
    } } while(0)

#define IntVector_add(v, e) do { \
    IntVector_insure_capacity((v), (v)->size+1); \
    (v)->data[(v)->size] = (e); \
    (v)->size++; \
  } while (0)

#define IntVector_size(v) ((v)->size)
#define IntVector_get(v, i) ((v)->data[(i)])
#define IntVector_getp(v, i) ((v)->data + (i))
#define IntVector_set(v, i, e) do {(v)->data[(i)] = (e);} while (0)


typedef struct {
  int64_t *data;
  int size, capacity;
} LongVector;

void LongVector_init(LongVector *v, int initial_capacity);
void LongVector_destroy(LongVector *v);
void LongVector_clear(LongVector *v);
void LongVector_grow(LongVector *v, int required);
void LongVector_resize(LongVector *v, int size);
void LongVector_add_n(LongVector *v, int64_t* array, int count);

#define LongVector_insure_capacity(v, required) do { \
    if ((v)->capacity < (required)) { \
      LongVector_grow(v, required); \
    } } while(0)

#define LongVector_add(v, e) do { \
    LongVector_insure_capacity((v), (v)->size+1); \
    (v)->data[(v)->size] = (e); \
    (v)->size++; \
  } while (0)

#define LongVector_size(v) ((v)->size)
#define LongVector_get(v, i) ((v)->data[(i)])
#define LongVector_getp(v, i) ((v)->data + (i))
#define LongVector_set(v, i, e) do {(v)->data[(i)] = (e);} while (0)


typedef struct {
  int64_t *data;
  int capacity;
  int begin;  // offset of first entry
  int end;    // offset after last entry
} IntQueue;

void IntQueue_init(IntQueue *q, int initial_capacity);
void IntQueue_destroy(IntQueue *q);
int IntQueue_size(IntQueue *q);
int IntQueue_is_empty(IntQueue *q);
void IntQueue_push_front(IntQueue *q, int64_t value);
void IntQueue_push_back(IntQueue *q, int64_t value);
int64_t IntQueue_pop_front(IntQueue *q);
int64_t IntQueue_pop_back(IntQueue *q);

#endif /* __INT_VECTORS_H__ */

