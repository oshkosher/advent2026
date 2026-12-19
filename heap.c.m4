/*
  define NAME to set the prefix for all functions and name of the heap type
  define TYPE to set the pointer type stored in the heap
  TYPE must be a struct with members 'heap_value' and 'heap_idx'
  Heap will be min-heap based on the heap_value member.
*/

`#'include <assert.h>
`#'include <stdlib.h>
`#'include <stdio.h>

typedef struct {
  int size, capacity;
  TYPE **data;
} NAME;


void NAME()_init(NAME *h, int initial_capacity) {
  h->data = (TYPE**) malloc(sizeof(TYPE*) * initial_capacity);
  h->size = 0;
  h->capacity = initial_capacity;
}
  

// if free_elements is nonzero, free() will be called on each remaining element
void NAME()_destroy(NAME *h, int free_elements) {
  if (free_elements)
    for (int i=0; i < h->size; ++i)
      free(h->data[i]);
      
  free(h->data);
  h->data = NULL;
  h->size = 0;
  h->capacity = 0;
}


// increase size to h->capacity * 2 or (required), whichever is greater
void NAME()_grow(NAME *h, int required) {
  h->capacity = (h->capacity * 2 >= required)
    ? (h->capacity * 2)
    : required;
  h->data = (TYPE**) realloc(h->data, sizeof(TYPE*) * h->capacity);
}


void NAME()_store(NAME *h, TYPE *x, int idx) {
  h->data[idx] = x;
  x->heap_idx = idx;
}


// move x up the heap until it's in the right place
void NAME()_sift_up(NAME *h, TYPE *x) {
  assert(h->data[x->heap_idx] == x);
  int child_idx = x->heap_idx;

  while (1) {
    if (child_idx == 0) break;
    int parent_idx = (child_idx - 1) / 2;
    TYPE *parent = h->data[parent_idx];
    if (x->heap_value >= parent->heap_value)
      break;
    NAME()_store(h, parent, child_idx);
    child_idx = parent_idx;
  }
  NAME()_store(h, x, child_idx);
}


// move x down the heap until it's in the right place
void NAME()_sift_down(NAME *h, TYPE *x) {
  assert(h->data[x->heap_idx] == x);
  int parent_idx = x->heap_idx;

  while (1) {
    // left child
    int child_idx = parent_idx * 2 + 1;

    // if no children, we're done
    if (child_idx >= h->size) break;

    // if just one child, only need to check that one
    if (child_idx + 1 >= h->size) {
      if (h->data[child_idx]->heap_value < x->heap_value) {
        NAME()_store(h, h->data[child_idx], parent_idx);
        parent_idx = child_idx;
      }
      break;
    }

    // two children; compare against the lesser of the two
    else {
      int smaller_child_idx = child_idx;
      if (h->data[child_idx+1]->heap_value < h->data[child_idx]->heap_value) {
        smaller_child_idx = child_idx + 1;
      }

      if (h->data[smaller_child_idx]->heap_value < x->heap_value) {
        NAME()_store(h, h->data[smaller_child_idx], parent_idx);
        parent_idx = smaller_child_idx;
      } else {
        break;
      }
    }
  }
  NAME()_store(h, x, parent_idx);
}


void NAME()_add(NAME *h, TYPE *x) {
  if (h->size == h->capacity)
    NAME()_grow(h, 0);
  x->heap_idx = h->size;
  h->data[h->size++] = x;
  NAME()_sift_up(h, x);
}


// returns the value at the top of the heap (minimum x->heap_value)
// without removing it
TYPE* NAME()_top(NAME *h) {
  assert(h->size > 0);
  return h->data[0];
}


// returns the value at the top of the heap and removes it
TYPE* NAME()_pop(NAME *h) {
  assert(h->size > 0);
  TYPE* result = h->data[0];

  if (h->size == 1) {
    h->size = 0;
  } else {
    h->data[0] = h->data[--h->size];
    h->data[0]->heap_idx = 0;
    NAME()_sift_down(h, h->data[0]);
  }

  result->heap_idx = -1;
  return result;
}
  

void NAME()_key_changed(NAME *h, TYPE *x) {
  int idx = x->heap_idx;
  if (idx < 0) return;
  
  if (idx > 0) {
    TYPE *parent = h->data[(idx-1)/2];
    if (x->heap_value < parent->heap_value) {
      NAME()_sift_up(h, x);
      return;
    }
  }

  NAME()_sift_down(h, x);
}


int NAME()_is_valid(NAME *h) {
  if (h->size < 2) return 1;

  for (int i = h->size - 1; i > 0; --i) {
    TYPE *item = h->data[i];
    if (item == 0) {
      fprintf(stderr, "heap[%d] is NULL\n", i);
      return 0;
    }

    if (item->heap_idx != i) {
      fprintf(stderr, "heap[%d]->heap_idx is %d\n", i, (int)item->heap_idx);
      return 0;
    }

    int parent_idx = (i-1)/2;
    TYPE *parent = h->data[parent_idx];
    if (parent == 0) {
      fprintf(stderr, "heap[%d] is NULL\n", parent_idx);
      return 0;
    }
    
    if (item->heap_value < parent->heap_value) {
      fprintf(stderr, "head[%d]->heap_value = %d, heap[%d]->heap_value = %d\n",
              i, (int)item->heap_value,
              parent_idx, (int)parent->heap_value);
      return 0;
    }
  }
  return 1;
}
