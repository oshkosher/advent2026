typedef struct {
  TYPE *data;
  int capacity;
  int begin;  // offset of first entry
  int end;    // offset after last entry
} NAME;

void NAME()_init(NAME *q, int initial_capacity) {
  // fprintf(stderr, "q init %p size=%d\n", q, initial_capacity);
  q->capacity = initial_capacity;
  q->data = (TYPE*) malloc(sizeof(TYPE) * q->capacity);
  q->begin = q->end = 0;
}

void NAME()_destroy(NAME *q) {
  free(q->data);
}

int NAME()_size(NAME *q) {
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

int NAME()_is_empty(NAME *q) {
  return q->begin == q->end;
}

/*
   bxxxxxxe
   xxxxebxx
*/
int NAME()_is_full(NAME *q) {
  return q->begin == 0
    ? q->end == q->capacity-1
    : q->end == q->begin-1;
}


// Copies the full contents of the queue into a contiguous array,
// returns the size of q
static int NAME()_copy_contents(NAME *q, TYPE *dest) {

  if (q->end >= q->begin) {
    
    // no wrap-around
    int size = q->end - q->begin;
    memcpy(dest, q->data + q->begin, size * sizeof(TYPE));
    
    return size;
    
  } else {
    
    // wrap-around
    int tail_size = q->capacity - q->begin;
    memcpy(dest, q->data + q->begin, tail_size * sizeof(TYPE));
    memcpy(dest + tail_size, q->data, q->end * sizeof(TYPE));
    
    return tail_size + q->end;
  }
}


static void NAME()_resize(NAME *q, int new_capacity) {
  assert(new_capacity >= NAME()_size(q));
  TYPE *new_data = (TYPE*) malloc(new_capacity * sizeof(TYPE));
  assert(new_data);

  q->end = NAME()_copy_contents(q, new_data);
  q->begin = 0;
  q->capacity = new_capacity;
  free(q->data);
  q->data = new_data;
}


static void NAME()_grow(NAME *q) {
  /* fprintf(stderr, "growing size=%d capacity=%d b=%d e=%d\n",
     NAME()_size(q), q->capacity, q->begin, q->end); */
  NAME()_resize(q, q->capacity * 2);
}


static void NAME()_shrink(NAME *q) {
  if (q->capacity <= 100) return;
  /* fprintf(stderr, "shrinking size=%d capacity=%d b=%d e=%d\n",
     NAME()_size(q), q->capacity, q->begin, q->end); */
  NAME()_resize(q, q->capacity / 2);
}


void NAME()_push_front(NAME *q, TYPE value) {
  if (NAME()_is_full(q))
    NAME()_grow(q);

  if (q->begin == 0)
    q->begin = q->capacity-1;
  else
    --q->begin;

  q->data[q->begin] = value;
}


void NAME()_push_back(NAME *q, TYPE value) {
  if (NAME()_is_full(q))
    NAME()_grow(q);

  q->data[q->end++] = value;
  
  if (q->end == q->capacity)
    q->end = 0;
}

  
TYPE NAME()_pop_front(NAME *q) {
  if (NAME()_is_empty(q)) {
    // fail with an assertion if assertions are turned on
    assert(!NAME()_is_empty(q));
    // return uninitialized element if they are not
    TYPE uninit = {0};
    return uninit;
  }

  TYPE result = q->data[q->begin++];

  if (q->begin == q->capacity)
    q->begin = 0;

  // shrink if we're below 1/4 capacity
  if (NAME()_size(q) < (q->capacity >> 2))
    NAME()_shrink(q);

  return result;
}


TYPE NAME()_pop_back(NAME *q) {
  if (NAME()_is_empty(q)) {
    // fail with an assertion if assertions are turned on
    assert(!NAME()_is_empty(q));
    // return uninitialized element if they are not
    TYPE uninit = {0};
    return uninit;
  }

  if (q->end == 0)
    q->end = q->capacity - 1;
  else
    --q->end;

  TYPE result = q->data[q->end];

  // shrink if we're below 1/4 capacity
  if (NAME()_size(q) < (q->capacity >> 2))
    NAME()_shrink(q);

  return result;
}
