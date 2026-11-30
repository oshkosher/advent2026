#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "int_vectors.h"


void IntVector_init(IntVector *v, int initial_capacity) {
  v->data = (int*) malloc(sizeof(int) * initial_capacity);
  v->size = 0;
  v->capacity = initial_capacity;
}


void IntVector_destroy(IntVector *v) {
  free(v->data);
  v->data = NULL;
}


void IntVector_clear(IntVector *v) {
  v->size = 0;
}


void IntVector_grow(IntVector *v, int required) {
  v->capacity = (v->capacity * 2 >= required) ? (v->capacity * 2) : required;
  v->data = (int*) realloc(v->data, sizeof(int) * v->capacity);
}


void IntVector_resize(IntVector *v, int size) {
  assert(v->size <= v->capacity);
  if (size > v->size) {
    if (size > v->capacity) {
      IntVector_grow(v, size);
    }
    assert(size <= v->capacity);


    char *p = (char*) (v->data + v->size);
    char *e = (char*) (v->data + size);
    memset(p, 0, e-p);
  }

  v->size = size;
}


void IntVector_add_n(IntVector *v, int *array, int count) {
  int prev_size = v->size;
  IntVector_resize(v, v->size + count);
  int *writep = v->data + prev_size;
  for (int i=0; i < count; ++i) {
    writep[i] = array[i];
  }
}


void LongVector_init(LongVector *v, int initial_capacity) {
  v->data = (int64_t*) malloc(sizeof(int64_t) * initial_capacity);
  v->size = 0;
  v->capacity = initial_capacity;
}


void LongVector_destroy(LongVector *v) {
  free(v->data);
  v->data = NULL;
}


void LongVector_clear(LongVector *v) {
  v->size = 0;
}


void LongVector_grow(LongVector *v, int required) {
  v->capacity = (v->capacity * 2 >= required) ? (v->capacity * 2) : required;
  v->data = (int64_t*) realloc(v->data, sizeof(int64_t) * v->capacity);
}


void LongVector_resize(LongVector *v, int size) {
  assert(v->size <= v->capacity);
  if (size > v->size) {
    if (size > v->capacity) {
      LongVector_grow(v, size);
    }
    assert(size <= v->capacity);


    char *p = (char*) (v->data + v->size);
    char *e = (char*) (v->data + size);
    memset(p, 0, e-p);
  }

  v->size = size;
}


void LongVector_add_n(LongVector *v, int64_t *array, int count) {
  int prev_size = v->size;
  LongVector_resize(v, v->size + count);
  int64_t *writep = v->data + prev_size;
  for (int i=0; i < count; ++i) {
    writep[i] = array[i];
  }
}


// doesn't make sense to shrink when the queue is already small
const int INT_QUEUE_MIN_SIZE = 16;


void IntQueue_init(IntQueue *q, int initial_capacity) {
  q->capacity = initial_capacity;
  q->data = (int64_t*) malloc(sizeof(int64_t) * q->capacity);
  q->begin = q->end = 0;
}

void IntQueue_destroy(IntQueue *q) {
  free(q->data);
}

int IntQueue_size(IntQueue *q) {
  /* add array capacity to end to handle when end wraps around.
     for example, if capcity=16, begin = 14, end = 2:
     xx____________xx
       e           b
     end + capacity = 18
     end + capacity - begin = 4
     (end + capacity - begin) & 15 = 4

     And the inverse, begin=2, end=14:
     __xxxxxxxxxxxx__
       b           e
     end + capacity = 30
     end + capacity - 2 = 28
     (end + capacity - begin) & 15 = 12

     empty
     ________________
       b
       e

     full
     x_xxxxxxxxxxxxxx
      eb

  */

  return q->end >= q->begin
    ? q->end - q->begin
    : q->end + q->capacity - q->begin;
  
}

int IntQueue_is_empty(IntQueue *q) {
  return q->begin == q->end;
}

int IntQueue_is_full(IntQueue *q) {
  return q->begin == 0
    ? q->end == q->capacity-1
    : q->end == q->begin-1;
}


// Copies the full contents of the queue into a contiguous array,
// returns the size of q
static int IntQueue_copy_contents(IntQueue *q, int64_t *dest) {

  if (q->end >= q->begin) {
    
    // no wrap-around
    int size = q->end - q->begin;
    memcpy(dest, q->data + q->begin, size * sizeof(int64_t));
    
    return size;
    
  } else {
    
    // wrap-around
    int tail_size = q->capacity - q->begin;
    memcpy(dest, q->data + q->begin, tail_size * sizeof(int64_t));
    memcpy(dest + tail_size, q->data, q->end * sizeof(int64_t));
    
    return tail_size + q->end;
  }
}


static void IntQueue_resize(IntQueue *q, int new_capacity) {
  assert(new_capacity >= IntQueue_size(q));
  int64_t *new_data = (int64_t*) malloc(new_capacity * sizeof(int64_t));
  assert(new_data);

  q->end = IntQueue_copy_contents(q, new_data);
  q->begin = 0;
  q->capacity = new_capacity;
  free(q->data);
  q->data = new_data;
}


static void IntQueue_grow(IntQueue *q) {
  IntQueue_resize(q, q->capacity * 2);
}


static void IntQueue_shrink(IntQueue *q) {
  if (q->capacity <= INT_QUEUE_MIN_SIZE) return;
  IntQueue_resize(q, q->capacity / 2);
}


void IntQueue_push_front(IntQueue *q, int64_t value) {
  if (IntQueue_is_full(q))
    IntQueue_grow(q);

  if (q->begin == 0)
    q->begin = q->capacity-1;
  else
    --q->begin;

  q->data[q->begin] = value;
}


void IntQueue_push_back(IntQueue *q, int64_t value) {
  if (IntQueue_is_full(q))
    IntQueue_grow(q);

  q->data[q->end++] = value;
  
  if (q->end == q->capacity)
    q->end = 0;
}

  
int64_t IntQueue_pop_front(IntQueue *q) {
  if (IntQueue_is_empty(q)) {
    // fail with an assertion if assertions are turned on
    assert(!IntQueue_is_empty(q));
    // return 0 if they are not
    return 0;
  }

  int64_t result = q->data[q->begin++];

  if (q->begin == q->capacity)
    q->begin = 0;

  // if we're above a minimum capacity and we're below 1/4 capacity, shrink
  if (q->capacity > INT_QUEUE_MIN_SIZE
      && IntQueue_size(q) < (q->capacity << 2))
    IntQueue_shrink(q);

  return result;
}


int64_t IntQueue_pop_back(IntQueue *q) {
  if (IntQueue_is_empty(q)) {
    // fail with an assertion if assertions are turned on
    assert(!IntQueue_is_empty(q));
    // return 0 if they are not
    return 0;
  }

  if (q->end == 0)
    q->end = q->capacity - 1;
  else
    --q->end;

  int64_t result = q->data[q->end];

  // if we're above a minimum capacity and we're below 1/4 capacity, shrink
  if (q->capacity > INT_QUEUE_MIN_SIZE
      && IntQueue_size(q) < (q->capacity << 2))
    IntQueue_shrink(q);

  return result;
}
