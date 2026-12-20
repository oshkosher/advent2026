#include "common.h"
#include <assert.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>

#include "common_vectors_templategen.c"

#define STRINGS_INITIAL_CAPACITY 10

const char *ARROW_CHARS = "^>v<";

const Direction DIRECTION_VECTOR[4] = {
  {-1, 0},
  {0, 1},
  {1, 0},
  {0, -1}
};


// infer input file name from argv
char *inputFilename(char **argv) {
  static char buf[20];

  if (argv[1]) return argv[1];
  
  const char *day = strstr(argv[0], "day");
  if (!day) {
    fprintf(stderr, "Couldn't find \"day\" in argv[0]: \"%s\"\n", argv[0]);
    exit(1);
  }

  int day_idx;
  if (1 != sscanf(day+3, "%d", &day_idx)) {
    fprintf(stderr, "\"day\" not followed by integer in argv[0]: \"%s\"\n",
            argv[0]);
    exit(1);
  }

  snprintf(buf, 20, "day%d.in", day_idx);
  return buf;
}


/* Returns the number of lines in the file starting at the current position.
   If the last line in the file does not have a trailing newline, it still
   counts as a line. So both "foo\nbar\n" and "foo\nbar" are two lines.
   Before returning, this seeks the file pointer to where it was before
   the call. */
int countFileLines(FILE *inf) {
  char buf[16];
  int buf_size = 16;
  long init_pos = ftell(inf);

  // set this if the last byte read was a newline
  int at_line_start = 1;

  int line_count = 0;

  while (1) {
    size_t bytes_read = fread(buf, 1, buf_size, inf);
    if (bytes_read == 0) break;
    if (at_line_start) {
      line_count++;
      at_line_start = 0;
    }

    for (size_t i = 0; i < bytes_read; ++i) {
      if (buf[i] == '\n') {
        if (i+1 < bytes_read) {
          line_count++;
        } else {
          at_line_start = 1;
        }
      }
    }
  }

  fseek(inf, init_pos, SEEK_SET);
  return line_count;
}


/* Returns the time in nanoseconds since some epoch. */
#ifdef _WIN32

double getSeconds(void) {
  static double scale = 0;

  if (scale == 0) {
    LARGE_INTEGER queryPerfFrequency = {0};
    QueryPerformanceFrequency(&queryPerfFrequency);
    scale = 1.0 / queryPerfFrequency.QuadPart;
  }

  LARGE_INTEGER counter;
  QueryPerformanceCounter(&counter);

  return counter.QuadPart * scale;
}

int64_t getNanos() {
  static double scale = 0;

  if (scale == 0) {
    LARGE_INTEGER queryPerfFrequency = {0};
    QueryPerformanceFrequency(&queryPerfFrequency);
    scale = 1e9 / queryPerfFrequency.QuadPart;
  }

  LARGE_INTEGER counter;
  QueryPerformanceCounter(&counter);

  return (int64_t) (counter.QuadPart * scale);
}

#elif __APPLE__

/* overhead: 22ns, resolution: 18ns */
double getSeconds() {
  static double rate = 0;
  if (rate == 0) {
    mach_timebase_info_data_t ratio;
    mach_timebase_info(&ratio);
    rate =  ratio.numer / (1000.0*1000*1000 * ratio.denom);
  }
  return mach_absolute_time() * rate;
}

int64_t getNanos() {
  return clock_gettime_nsec_np(CLOCK_UPTIME_RAW);
}

#else

/* cygwin overhead: 57ns, resolution: 377ns
   Linux Ubuntu Core i7 overhead: 14.5ns, resolution: 14ns
   Linux CentOS Xeon overhead: 31ns, resolution 25ns */
double getSeconds() {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  /* clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t); */
  return t.tv_sec + 1e-9 * t.tv_nsec;
}

int64_t getNanos() {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec * 1000000000 + t.tv_nsec;
}

#endif


// realloc string to append s
void String_append(StringWithLength *string, const char *s) {
  size_t s_len = strlen(s);
  string->str = (char*) realloc(string->str, string->len + s_len + 1);
  strcpy(string->str + string->len, s);
  string->len += s_len;
  assert(strlen(string->str) == (size_t)string->len);
}



/* Allocate and return a new Strings structure. */
Strings *Strings_create() {
  Strings *s = (Strings*) malloc(sizeof(Strings));
  assert(s);
  
  s->size = 0;
  s->capacity = STRINGS_INITIAL_CAPACITY;
  s->is_sorted = 0;
  
  s->array = (StringWithLength*) calloc(s->capacity, sizeof(StringWithLength));
  assert(s->array);

  return s;
}



/* Deallocate a Strings structure.
   Every non-NULL entry in array from array[0] to array[size-1] will
   need to be free()d.
*/
void Strings_destroy(Strings *s) {
  assert(s);

  // this deallocates all the strings
  Strings_resize(s, 0);

  // now deallocate the array
  free(s->array);
  
  // and the structure
  free(s);
}


/* Return the number of entries in use in this array. */
int Strings_size(Strings *s) {
  assert(s);
  return s->size;
}


/* Sets the number of entries in use in this array.

   If the array grows, new entries will be initialized to NULL.
   Also, when growing the array, grow by at least some constant factor.
   Either 2 or 3/2 are recommended. In other words,
   if new_size > capacity:
     new_capacity = maximum(capacity * 2, new_size);

   If the array shrinks, entries past the new end of the array
   will be deallocated. */
void Strings_resize(Strings *s, int new_size) {
  assert(s);
  assert(s->size <= s->capacity);
  assert(new_size >= 0);
  
  // if we're growing
  if (new_size > s->size) {
    // with new NULLs at the end, the order will be upset
    s->is_sorted = 0;
    
    // check if we need to reallocate
    if (new_size > s->capacity) {

      int new_capacity = s->capacity * 2;
      assert(new_capacity > s->capacity);
      if (new_capacity < new_size)
	new_capacity = new_size;

      s->array = (StringWithLength*) realloc(s->array, new_capacity * sizeof(StringWithLength));
      s->capacity = new_capacity;
    }
  
    // initialize the new entries
    memset(s->array + s->size, 0, sizeof(StringWithLength) * (new_size - s->size));
  }

  // if we're shrinking, deallocate the entries past the end, but don't
  // actually change the capacity.
  else if (new_size < s->size) {
    int i;
    for (i=new_size; i < s->size; i++) {
      Strings_set(s, i, NULL);
    }
  }

  s->size = new_size;
}


/* Allocate a copy of 'str' and store it in array[index].
   If 'str' is NULL, just store NULL in array[index]. */
void Strings_set(Strings *s, int index, const char *str) {
  Strings_set_n(s, index, str, str ? strlen(str) : 0);
}

/* Copy the first (len) bytes of (str) into entry (index). */
void Strings_set_n(Strings *s, int index, const char *str, int len) {
  assert(s);
  assert(index >= 0 && index < s->size);

  // technically we could check if this string is ordered relative to index-1
  // and index+1, but that will probably rarely be used
  s->is_sorted = 0;
  
  StringWithLength *h = s->array + index;
  
  // if given a null string, deallocate what's currently stored,
  // if anything.
  if (str == NULL) {
    if (h->str) free(h->str);
    h->str = NULL;
    h->len = 0;
    return;
  }

  // h->len = strlen(str);
  h->len = len;

  // allocate space for the new string
  if (h->str == NULL) {
    h->str = (char*) malloc(h->len + 1);
  } else {
    h->str = (char*) realloc(h->str, h->len + 1);
  }

  // #pragma GCC diagnostic push
  // #pragma GCC diagnostic ignored "-Wstringop-truncation"
  strncpy(h->str, str, len);
  // #pragma GCC diagnostic pop
  
  h->str[len] = 0;
}


/* Returns the string stored at array[index].
   If array[index]==NULL, this will return NULL.

   This does not return a copy of the string; it returns the actual
   char* stored at array[index]. This means the caller must not
   deallocate the string. Also, if the caller modifies the string, it
   will be modifying the copy in use by this data structure.
*/
char *Strings_get(Strings *s, int index) {
  assert(s);
  assert(index >= 0 && index < s->size);
  return s->array[index].str;
}


/* Returns the length of the string stored at array[index]. */
int Strings_get_len(Strings *s, int index) {
  assert(s);
  assert(index >= 0 && index < s->size);
  return s->array[index].len;
}


/* Make the array 1 element longer and set that new element to a
   copy of 'str', or NULL if str is NULL. */
StringWithLength* Strings_add(Strings *s, const char *str) {
  return Strings_add_n(s, str, str ? strlen(str) : 0);
}

/* Add a string of a given length. */
StringWithLength* Strings_add_n(Strings *s, const char *str, int len) {
  int current_size = Strings_size(s);
  Strings_resize(s, current_size + 1);
  Strings_set_n(s, current_size, str, len);
  return s->array + current_size;
}

static int string_compare_fn(const void *av, const void *bv) {
  StringWithLength *a = (StringWithLength*) av;
  StringWithLength *b = (StringWithLength*) bv;

  if (a->str == NULL) {
    if (b->str == NULL) {
      return 0;
    } else {
      return -1;
    }
  } else if (b->str == NULL) {
    return 1;
  }

  return strcmp(a->str, b->str);
}

/* sort the strings */
void Strings_sort(Strings *s) {
  qsort(s->array, s->size, sizeof(StringWithLength), string_compare_fn);
  s->is_sorted = 1;
}


int Strings_find(Strings *s, const char *str) {
  int n = s->size;

  // if not sorted, use linear search
  if (!s->is_sorted) {
    for (int i=0; i < n; ++i) {
      if (!strcmp(str, s->array[i].str)) return i;
    }
    return -1;
  }

  // if sorted, use binary
  int lo = 0, hi = n-1;
  while (lo < hi) {
    int mid = (lo + hi + 1) / 2;
    int compare = strcmp(str, s->array[mid].str);
    if (compare < 0) {
      hi = mid - 1;
    } else {
      lo = mid;
    }
  }
  
  if (!strcmp(str, s->array[lo].str))
    return lo;
  
  return -1;
}


/* Returns a string with all the strings in s joined together with the
   given delimiter between them. Caller must deallocate the result. */
char *Strings_join(Strings *s, const char *delim) {
  if (s->size == 0)
    return strdup("");

  int delim_len = strlen(delim);
  int total_length = delim_len * (s->size - 1);
  for (int i=0; i < s->size; ++i)
    total_length += Strings_get_len(s, i);

  char *out = (char*) malloc(total_length + 1);
  char *writep = out;
  out[total_length] = 0;
  for (int i=0; i < s->size; ++i) {
    if (i > 0) {
      memcpy(writep, delim, delim_len);
      writep += delim_len;
    }

    int len = Strings_get_len(s, i);
    memcpy(writep, Strings_get(s, i), len);
    writep += len;
  }
  assert(writep == out + total_length && *writep == '\0');
  return out;
}


/* Reads a file into a Strings object.
   Caller must deallocate with Strings_destroy().
   On error, complain to stderr and exit. */
Strings *readFileStrings(const char *filename) {
  FILE *inf = fopen(filename, "rt");
  if (!inf) {
    fprintf(stderr, "Failed to open %s\n", filename);
    exit(1);
  }

  char *buf = NULL;
  size_t buf_size = 0;
  
  Strings *lines = Strings_create();

  while (1) {
    ssize_t len = getline(&buf, &buf_size, inf);
    if (len == -1) break;

    if (len > 0 && buf[len-1] == '\n') {
      buf[len-1] = 0;
      len--;
    }

    Strings_add(lines, buf);
  }

  free(buf);
  fclose(inf);
  return lines;
}


/* Convert this strings object into a 2-d array of chars.

   If 'grid' is the value returns by this function, array elements
   can be accessed as grid[row][col].

   Each grid[row] is a nul-terminated string.
   grid[height] will be NULL.

   The data is allocated in one allocation, so to deallocate it just
   call free(array). It is the caller's responsibility to deallocate.

   This deallocates the Strings object, so don't deallocate it again.

   The width will be set to the maximum string length in s, and shorter rows
   will be padded with spaces. */
char **Strings_toCharGrid(Strings *s, int *height, int *width) {
  *height = Strings_size(s);

  int max_width = 0;
  for (int r=0; r < *height; ++r) {
    int len = Strings_get_len(s, r);
    if (len > max_width)
      max_width = len;
  }
  *width = max_width;

  char **grid = gridCreate(*height, *width, ' ');

  for (int r=0; r < *height; ++r) {
    char *row = grid[r];
    memcpy(row, Strings_get(s, r), Strings_get_len(s, r));
  }

  Strings_destroy(s);
  return grid;
}


/* allocate space for a grid and set the row pointers, but don't fill
   or set line terminators. */
static char **gridAllocate(int height, int width) {
  char **grid = (char**) malloc
    (sizeof(char*) * (height + 1) + (width+1) * height);
     
  char *row = (char*) (grid + height + 1);
  
  for (int r=0; r < height; ++r) {
    grid[r] = row;
    row += width+1;
  }
  grid[height] = NULL;  // set pointer array terminator

  return grid;
}


/* Create a grid with the given size and fill character.
   Each row is a valid string, terminated with a nul character.
     (grid[i][width] == '\0')
   The array of row pointers will be terminated with NULL
     (grid[height] == NULL)
   Caller must deallocate with free(). */
char **gridCreate(int height, int width, char fill_value) {
  assert(height >= 0 && width >= 0);

  char **grid = gridAllocate(height, width);
  
  memset(grid[0], fill_value, height * (width+1));
  
  for (int r=0; r < height; ++r)
    grid[r][width] = 0;

  return grid;
}


/* Reallocate a copy of the grid with a border of the given width and value.
   The old copy of the grid will be deallocated. Caller must free() the result.
   *height and *width will be increased by 2 * border_width.
 */
char **gridAddBorder(char **grid, int *height, int *width, int border_width,
                     char fill_value) {
  int new_height = *height + border_width*2;
  int new_width = *width + border_width*2;

  char **new_grid = gridCreate(new_height, new_width, fill_value);

  // copy the original grid data
  for (int r=0; r < *height; ++r) {
    char *dest_row = new_grid[r+border_width] + border_width;
    memcpy(dest_row, grid[r], *width);
  }

  free(grid);
  *height = new_height;
  *width = new_width;
  return new_grid;
}


/* Create a copy of a grid. Caller must deallocate. */
char **gridCopy(char **src, int height, int width) {
  char **dest = gridAllocate(height, width);
  memcpy(dest[0], src[0], height * (width + 1));
  return dest;
}


/* Fill a grid with the given value. */
void gridFill(char **grid, int height, int width, char value) {
  for (int r=0; r < height; ++r)
    for (int c=0; c < width; ++c)
      grid[r][c] = value;
}



/* Copy the contents of one grid onto another. */
void gridPaste(char **dest, int dest_height, int dest_width,
               int dest_row, int dest_col,
               char **src, int src_height, int src_width) {

  // bounds check
  assert(dest_row >= 0 && dest_col >= 0);
  assert(dest_row + src_height <= dest_height);
  assert(dest_col + src_width <= dest_width);

  for (int r=0; r < src_height; ++r) {
    for (int c=0; c < src_width; ++c) {
      memcpy(dest[dest_row + r], src[r], src_width);
    }
  }
}


/* Copy a string into a row of the grid, truncating if necessary */
void gridPasteRow(char **dest, int dest_width,
                  int dest_row, int dest_col,
                  const char *src, int src_length) {
  assert(dest_col < dest_width);
  
  // truncate copy to fit the grid width
  if (src_length > dest_width - dest_col)
    src_length = dest_width - dest_col;

  strncpy(dest[dest_row] + dest_col, src, src_length);
}


void printGrid(char **grid) {
  while (*grid) {
    puts(*grid);
    ++grid;
  }
}


/* Count instances of target character. */
int gridCount(char **grid, char target) {
  int count = 0;
  for (; *grid; ++grid) {
    const char *row = *grid;
    while (1) {
      const char *found = strchr(row, target);
      if (!found) break;
      count++;
      row = found+1;
    }
  }
  return count;
}


/* Searches for first instance of target. If found, store coordinates in
   *coord and return 1. Returns 0 if not found. */
int gridSearch(char **grid, char target, Point *coord) {
  for (int r=0; *grid; ++grid, ++r) {
    const char *found = strchr(*grid, target);
    if (found) {
      coord->r = r;
      coord->c = found - *grid;
      return 1;
    }
  }
  return 0;
}



/* Split a given string and put the results in a Strings object.
   Caller must deallocate it with Strings_destroy().
   If delim is NULL, then the strings are split on whitespace. */
Strings *splitStringC(const char *str, const char *delim) {
  Strings *out = Strings_create();
  if (delim) {
    size_t delim_len = strlen(delim);
    const char *found;
    while ((found = strstr(str, delim)) != NULL) {
      Strings_add_n(out, str, found - str);
      str = found + delim_len;
    }
    // don't forget the last one, with no trailing delimiter
    if (*str) {
      Strings_add(out, str);
    }
  }

  // split on whitespace
  else {
    const char *found;
    while ((found = nextNonWhitespace(str)) != NULL) {
      const char *end = nextWhitespace(found);
      if (!end) {
        Strings_add(out, found);
        str = NULL;
        break;
      }
      
      Strings_add_n(out, found, end - found);
      str = end;
    }
  }

  return out;
}


/* Scan s for an integer (including negatives with a leading '-').
   Sets *start to the start of the integer and *end to point to the character
   after the end.
   Returns 1 if an integer was found, otherwise 0. */
int nextInteger(const char *s, const char **start, const char **end) {
  while (*s) {
    if (isdigit((int)(*s)) || (*s == '-' && isdigit((int)(s[1])))) {
      *start = s;
      ++s;
      while (isdigit((int)(*s))) ++s;
      *end = s;
      return 1;
    }
    ++s;
  }
  
  return 0;
}


/* Extracts all the integers from the given string.
   Caller must deallocate the array. */
void stringToInts(int *count, int **int_array, const char *s) {
  // to avoid reallocations, scan the string first
  *count = 0;
  const char *readp = s;
  const char *int_start, *int_end;
  while (nextInteger(readp, &int_start, &int_end)) {
    ++*count;
    readp = int_end;
  }

  // allocate nothing if there are none
  if (!*count) {
    *int_array = NULL;
    return;
  }

  *int_array = (int*) malloc(sizeof(int) * *count);
  assert(*int_array);
  
  readp = s;
  for (int i = 0; i < *count; ++i) {
    nextInteger(readp, &int_start, &int_end);
    toInt(int_start, (*int_array) + i);
    readp = int_end;
  }
}


/* Like stringToInts, but this adds each int to vec. */
void addIntsFromString(IntVector *vec, const char *s) {
  const char *int_start, *int_end;
  int value = 0;
  while (nextInteger(s, &int_start, &int_end)) {
    toInt(int_start, &value);
    IntVector_add(vec, value);
    s = int_end;
  }
}


/* Extracts all the 64-bit integers from the given string.
   Caller must deallocate the array. */
void stringToLongs(int *count, int64_t **long_array, const char *s) {
  // to avoid reallocations, scan the string first
  *count = 0;
  const char *readp = s;
  const char *int_start, *int_end;
  while (nextInteger(readp, &int_start, &int_end)) {
    ++*count;
    readp = int_end;
  }

  // allocate nothing if there are none
  if (!*count) {
    *long_array = NULL;
    return;
  }

  *long_array = (int64_t*) malloc(sizeof(int64_t) * *count);
  assert(*long_array);
  
  readp = s;
  for (int i = 0; i < *count; ++i) {
    nextInteger(readp, &int_start, &int_end);
    toLong(int_start, (*long_array) + i);
    readp = int_end;
  }
}


/* Like stringToInts, but this adds each int to vec. */
void addLongsFromString(LongVector *vec, const char *s) {
  const char *int_start, *int_end;
  int64_t value = 0;
  while (nextInteger(s, &int_start, &int_end)) {
    toLong(int_start, &value);
    LongVector_add(vec, value);
    s = int_end;
  }
}


/* Returns pointer to the first whitespace character at (str) or
   later.  If a NUL character ('\0') is found before any
   whitespace character, return NULL. */
const char *nextWhitespace(const char *str) {
  while (*str && !isspace((int)*str))
    str++;
  return *str ? str : NULL;
}


/* Returns pointer to the first non-whitespace character at (str) or
   later.  If a NUL character ('\0') is found before any
   non-whitespace character, return NULL. */
const char *nextNonWhitespace(const char *str) {
  while (*str && isspace((int)*str))
    str++;
  return *str ? str : NULL;
}


// converts str to an integer *i, returns zero on error
int toInt(const char *str, int *i) {
  char *end;
  // #pragma GCC diagnostic push
  // #pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
  long tmp = strtol(str, &end, 10);
  // #pragma GCC diagnostic pop
  if (end == str) {
    return 0;
  } else {
    *i = tmp;
    return 1;
  }
}


// converts str to a 64-bit integer *i, returns zero on error
int toLong(const char *str, int64_t *i) {
  char *end;
  assert(sizeof(long long) == sizeof(int64_t));
  // #pragma GCC diagnostic push
  // #pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
  int64_t tmp = strtoll(str, &end, 10);
  // #pragma GCC diagnostic pop
  if (end == str) {
    return 0;
  } else {
    *i = tmp;
    return 1;
  }
}


// returns greatest common denominator of a and b
int64_t gcd(int64_t a, int64_t b) {
  // if (a < 0) a = -a;
  // if (b < 0) b = -b;
  a = llabs(a);
  b = llabs(b);
  
  if (a < b) {
    int64_t tmp = a;
    a = b;
    b = tmp;
  }

  while (1) {
    int64_t r = a % b;
    if (r == 0) return b;
    a = b;
    b = r;
  }
}


// returns GCD, sets *s and *t such that s*a + t*b = gcd(a,b)
int64_t extendedEuclidean(int64_t a, int64_t b, int64_t *s, int64_t *t) {
  int64_t q, r, s1=1, s2=0, s3, t1=0, t2=1, t3;

  if (a < b) {
    return extendedEuclidean(b, a, t, s);
  }
  
  q = a / b;
  r = a % b;
  s3 = s1 - q * s2;
  t3 = t1 - q * t2;
  
  while (r != 0) {
    a = b;
    b = r;

    q = a / b;
    r = a % b;
    
    s1 = s2;
    s2 = s3;
    s3 = s1 - q * s2;

    t1 = t2;
    t2 = t3;
    t3 = t1 - q * t2;
  }

  *s = s2;
  *t = t2;
  return b;
}


// compute multiplicative inverse (inv) of a mod m such that a * inv mod m = 1
// Note: this will only work if gcd(a, m) == 1
// If gcd(input, base) != 1 then input has no multiplicative inverse, and this
// function will return 0.
int64_t modInverse(int64_t input, int64_t base) {
  int64_t a = base, b = input;
  int64_t q, r, t1=0, t2=1, t3;
  
  q = a / b;
  r = a % b;
  t3 = t1 - q * t2;
  
  while (r != 0) {
    a = b;
    b = r;

    q = a / b;
    r = a % b;

    t1 = t2;
    t2 = t3;
    t3 = t1 - q * t2;
  }

  // printf("modInverse(%ld, %ld): gcd = %ld\n", input, base, b);
  // input and base are not coprime and there is no inverse
  if (b != 1) return 0;

  // the % operators technically computes remainder, not modulo.
  // -7 modulo 10 = 3
  // -7 remainder 10 = -7
  // so if t2 is negative switch it
  int64_t inv = t2 % base;
  if (inv < 0) inv += base;
  return inv;
}


// chineseRemainderTheorem([(m, a), ...]) - return t s.t. t%m==a for all
int64_t chineseRemainderTheorem(int count, int64_t eq[][2]) {
  int64_t prod_all = 1;
  for (int i=0; i < count; ++i)
    prod_all *= eq[i][0];

  int64_t soln = 0;
  for (int i=0; i < count; ++i) {
    int64_t y = prod_all / eq[i][0];
    int64_t y_inv = modInverse(y, eq[i][0]);
    soln += eq[i][1] * y * y_inv;
  }
  return soln % prod_all;
}


/* compute a mod m, even if a is negative */
int64_t modulo(int64_t a, int64_t m) {
  assert(m > 0);
  if (a >= 0 && a < m) return a;
  int64_t r = a % m;
  return r < 0 ? r + m : r;
}


// return (a*b) % m, even if a*b overflows int64_t
int64_t multiplyMod(int64_t a, int64_t b, int64_t m) {
  uint64_t ua = modulo(a, m);
  uint64_t ub = modulo(b, m);
  return ((__int128)ua * ub) % m;
}  


// returns a^n % m
// computed using binary exponentiation
int64_t powerMod(int64_t a, int64_t n, int64_t m) {
  if (n == 0) return 1;

  assert(m > 0);

  // handle values large or negative values of a
  if ((uint64_t)a >= (uint64_t)m) {
    a = a % m;
    if (a < 0) a += m;
  }
  assert(0 <= a && a < m);

  // handle negative powers
  if (n < 0) {
    int64_t a_inv = modInverse(a, m);
    return powerMod(a_inv, -n, m);
  }
  
  int64_t product = 1;
  int64_t factor = a;
  
  while (n) {
    if (n & 1) {
      product = multiplyMod(product, factor, m);
    }
    n >>= 1;
    factor = multiplyMod(factor, factor, m);
  }

  return product;
}


static int compareInts(const void *v1, const void *v2) {
  int a = *(const int*)v1;
  int b = *(const int*)v2;

  if (a < b) {
    return -1;
  } else if (a > b) {
    return 1;
  } else {
    return 0;
  }
}


void sortInts(int n, int *array) {
  qsort(array, n, sizeof(int), compareInts);
}


// given sorted array, find index such that array[index] == value
// if not found, return -1
int binarySearchInts(int n, const int *array, int value) {
  void *result_v = bsearch(&value, array, n, sizeof(int), compareInts);
  
  if (result_v) {
    int *result = (int*) result_v;
    return (int) (result - array);
  }
  return -1;
}


// '^' -> 0, '>' -> 1, etc
int arrowToDir(char arrow) {
  const char *p = strchr(ARROW_CHARS, arrow);
  assert(p);
  return p - ARROW_CHARS;
}


// return this direction turned right 90 degrees
int rightTurn(int dir) {
  return (dir == LEFT) ? UP : dir+1;
}

int leftTurn(int d) {
  return (d == UP) ? LEFT : (d-1);
}


// return the opposite direction
int dirReverse(int dir) {
  return (dir < 2) ? (dir+2) : (dir-2);
}


// return a new Point which is (p) moved (distance) steps in (direction).
Point move(Point p, int direction, int distance) {
  const Direction *d = DIRECTION_VECTOR + direction;
  Point np = {p.r + distance * d->dr, p.c + distance * d->dc};
  return np;
}


// Sets *new_r and *new_c to new coordinate after moving from (r,c).
void move_rc(int *new_r, int *new_c, int r, int c, int direction, int distance) {
  const Direction *d = DIRECTION_VECTOR + direction;
  *new_r = r + distance * d->dr;
  *new_c = c + distance * d->dc;
}


// Modifies a point (p) to move it in the given direction and distance.
void movep(Point *p, int direction, int distance) {
  /*
  const Direction *d = DIRECTION_VECTOR + direction;
  p->r += distance * d->dr;
  p->c += distance * d->dc;
  */

  // this version is easier to read, and is faster on some systems,
  // probably because it only modifies one part.
  switch (direction) {
  case NORTH: p->r -= distance; break;
  case EAST:  p->c += distance; break;
  case SOUTH: p->r += distance; break;
  case WEST:  p->c -= distance; break;
  }

}


/* Modifies p to move it in the given direction and distance,
   but if it goes out of bounds (0 <= p->r < height, 0 <= p->c < width),
   then it is not modified.
   Returns 1 if p has been modified and is still in bounds.
   Returns 0 if p was not modified and moving it would have gone out of bounds*/
int moveBounded(Point *p, int direction, int distance,
                int height, int width) {
  const Direction *d = DIRECTION_VECTOR + direction;
  int new_r = p->r + distance * d->dr;
  if (new_r < 0 || new_r >= height) return 0;

  int new_c = p->c + distance * d->dc;
  if (new_c < 0 || new_c >= width) return 0;

  p->r = new_r;
  p->c = new_c;
  return 1;
}


/* returns 1 if a step in the given direction is in bounds and does not
   land in a cell containing a '#', otherwise 0 */
int canStep(char **grid, int height, int width, int row, int col, int direction) {
  switch (direction) {
  case NORTH: if (--row < 0) return 0; break;
  case EAST: if (++col >= width) return 0; break;
  case SOUTH: if (++row >= height) return 0; break;
  case WEST: if (--col < 0) return 0; break;
  }

  return grid[row][col] != '#';
}



/* returns the number of digits in n, including '-' sign if needed */
int intlen(int64_t n) {
  if (n < 0) {
    return 1 + intlen(-n);
  }
  
  int digits = 1;
  int64_t factor = 10;
  while (n >= factor) {
    factor *= 10;
    digits++;
  }
  return digits;
}


/* returns 10^p */
int64_t intpow10(int p) {
  int64_t n = 1;
  while (p >= 5) {
    n *= 100000;
    p -= 5;
  }

  while (p > 0) {
    n *= 10;
    p--;
  }

  return n;
}


#define heapParent(i) (((i) - 1) >> 1)
#define heapLeftChild(i) (((i) * 2) + 1)


static void heapSiftUp(LongVector *v, int i) {
  while (i > 0) {
    int pi = heapParent(i);
    if (v->data[i] >= v->data[pi]) break;
    int tmp = v->data[i];
    v->data[i] = v->data[pi];
    v->data[pi] = tmp;
    i = pi;
  }
}

void heapAdd(LongVector *v, int64_t value) {
  int end = v->size;
  LongVector_add(v, value);
  heapSiftUp(v, end);
}


static void heapSiftDown(LongVector *v, int i) {
  while (1) {
    int ci = heapLeftChild(i);
    if (ci >= v->size) break;
    int min_child_index = ci;
    if (ci+1 < v->size && v->data[ci+1] < v->data[ci])
      min_child_index++;
    if (v->data[i] <= v->data[min_child_index]) break;
    int tmp = v->data[i];
    v->data[i] = v->data[min_child_index];
    v->data[min_child_index] = tmp;
    i = min_child_index;
  }
}


int64_t heapPop(LongVector *v) {
  assert(v->size > 0);
  int64_t result = v->data[0];
  v->data[0] = v->data[(v->size--)-1];
  heapSiftDown(v, 0);
  return result;
}


void Fraction_set(Fraction *f, int64_t numer, int64_t denom) {
  f->numer = numer;
  f->denom = denom;
  Fraction_reduce(f);
}
  
  
void Fraction_reduce(Fraction *f) {
  // undefined
  if (f->denom == 0) Fraction_div_by_zero(f);

  // zero
  if (f->numer == 0) {
    f->denom = 1;
    return;
  }

  if (f->denom < 0) {
    f->denom *= -1;
    f->numer *= -1;
  }

  int64_t divisor = gcd(f->numer, f->denom);
  f->numer /= divisor;
  f->denom /= divisor;
}
  
void Fraction_add(Fraction *result, Fraction *a, Fraction *b) {
  // use tmp in case result is also a or b
  int64_t tmp = a->denom * b->denom;
  result->numer = a->numer * b->denom + b->numer * a->denom;
  result->denom = tmp;
  Fraction_reduce(result);
}
  
void Fraction_mult(Fraction *result, Fraction *a, Fraction *b) {
  result->numer = a->numer * b->numer;
  result->denom = a->denom * b->denom;
  Fraction_reduce(result);
}

int Fraction_equals_int(Fraction *f, int64_t value) {
  return f->denom == 1 && f->numer == value;
}
  

// This will be called if there is an attempt to create a Fraction
// with a denominator of zero. It will output an error and then perform
// the division by zero to cause a runtime error.
void Fraction_div_by_zero(Fraction *f) {
  fprintf(stderr, "Error creating fraction %" PRIi64 "/%" PRIi64 "\n",
          f->numer, f->denom);
  f->numer = f->numer / f->denom;
}

void testFraction() {
  Fraction a, b, result;

  Fraction_set(&a, 3, 1);
  assert(a.numer == 3 && a.denom == 1);
  Fraction_set(&a, 9, 3);
  assert(a.numer == 3 && a.denom == 1);
  Fraction_set(&a, -300, -100);
  assert(a.numer == 3 && a.denom == 1);

  a.denom = 5;
  Fraction_reduce(&a);
  assert(a.numer == 3 && a.denom == 5);
  a.numer = 25;
  Fraction_reduce(&a);
  assert(a.numer == 5 && a.denom == 1);

  Fraction_set(&b, 2, 1);
  Fraction_set(&a, 1, 3);
  Fraction_add(&result, &a, &b);
  assert(result.numer == 7 && result.denom == 3);

  Fraction_add(&result, &result, &a);
  assert(result.numer == 8 && result.denom == 3);

  Fraction_add(&result, &result, &result);
  assert(result.numer == 16 && result.denom == 3);
  
  Fraction_set(&b, 20, -3);
  assert(b.numer == -20 && b.denom == 3);
  Fraction_add(&result, &result, &b);
  assert(result.numer == -4 && result.denom == 3);

  Fraction_set(&a, 4, 1);
  Fraction_set(&b, 1, 7);
  Fraction_mult(&result, &a, &b);
  assert(result.numer == 4 && result.denom == 7);

  Fraction_set(&a, 2, 15);
  Fraction_set(&b, 60, 1);
  Fraction_mult(&result, &a, &b);
  assert(result.numer == 8 && result.denom == 1);
  
  printf("testFraction ok\n");
}


// create matrix of all zeros
void Matrix_init(Matrix *m, int height, int width) {
  m->height = height;
  m->width = width;
  int64_t count = height * width;
  m->data = (Fraction*) malloc(sizeof(Fraction) * count);
  for (int64_t i=0; i < count; ++i)
    Fraction_set(m->data + i, 0, 1);
}


void Matrix_destroy(Matrix *m) {
  free(m->data);
}


#define Matrix_ptr(m,row,col) ((m)->data + ((row) * (m)->width + (col)))

Fraction Matrix_get(Matrix *m, int row, int col) {
  return *Matrix_ptr(m, row, col);
}
  
void Matrix_read(Matrix *m, int row, int col, Fraction *entry) {
  *entry = *Matrix_ptr(m, row, col);
}
  
void Matrix_set(Matrix *m, int row, int col, Fraction value) {
  Fraction *f = Matrix_ptr(m, row, col);
  *f = value;
}

void Matrix_seti(Matrix *m, int row, int col, int64_t value) {
  Fraction *f = Matrix_ptr(m, row, col);
  f->numer = value;
  f->denom = 1;
}
  
void Matrix_setp(Matrix *m, int row, int col, Fraction *value) {
  Fraction *f = Matrix_ptr(m, row, col);
  *f = *value;
}
  
void Matrix_swap_rows(Matrix *m, int row1, int row2) {
  Fraction tmp, *r1, *r1_end, *r2;
  r1 = Matrix_ptr(m, row1, 0);
  r1_end = r1 + m->width;
  r2 = Matrix_ptr(m, row2, 0);
  for (; r1 < r1_end; ++r1, ++r2) {
    tmp = *r1;
    *r1 = *r2;
    *r2 = tmp;
  }
}
    
  
void Matrix_scale_row(Matrix *m, int row, Fraction *factor) {
  Fraction *p = Matrix_ptr(m, row, 0);
  Fraction *end = p + m->width;
  for (; p < end; ++p)
    Fraction_mult(p, p, factor);
}

  
void Matrix_add_scaled_row(Matrix *m, int dest_row, int addend_row,
                           Fraction *factor) {
  Fraction tmp, *dest, *dest_end, *add;
  dest = Matrix_ptr(m, dest_row, 0);
  dest_end = dest + m->width;
  add = Matrix_ptr(m, addend_row, 0);
  for (; dest < dest_end; ++dest, ++add) {
    Fraction_mult(&tmp, add, factor);
    Fraction_add(dest, dest, &tmp);
  }
}
  
void Matrix_row_reduce(Matrix *m) {
  int pivot_col = 0, pivot_row = 0;
  Fraction *entry, factor;

  while (pivot_col < m->width) {
    // printf("pivot_row=%d, pivot_col=%d\n", pivot_row, pivot_col);
    
    // find first row with a nonzero entry in this column
    int first_nonzero_row = pivot_row;
    for (; first_nonzero_row < m->height; first_nonzero_row++) {
      entry = Matrix_ptr(m, first_nonzero_row, pivot_col);
      if (entry->numer != 0)
        break;
    }

    // entire column is zero. move on
    if (first_nonzero_row == m->height) {
      pivot_col++;
      continue;
    }

    // move nonzero entry into current row
    if (first_nonzero_row != pivot_row) {
      Matrix_swap_rows(m, pivot_row, first_nonzero_row);
      // printf("swap rows %d and %d\n", pivot_row, first_nonzero_row);
      // Matrix_print(m);
    }

    // make leading entry 1
    entry = Matrix_ptr(m, pivot_row, pivot_col);
    assert(entry->numer != 0);
    if (!Fraction_equals_int(entry, 1)) {
      Fraction_set(&factor, entry->denom, entry->numer);
      Matrix_scale_row(m, pivot_row, &factor);
      // printf("scale row %d by %ld/%ld\n", pivot_row,
      // (long)factor.numer, (long)factor.denom);
      // Matrix_print(m);
    }
    assert(Fraction_equals_int(entry, 1));

    // clear out rows below leading entry
    for (int row=pivot_row+1; row < m->height; ++row) {
      entry = Matrix_ptr(m, row, pivot_col);
      if (entry->numer == 0) continue;
      Fraction_set(&factor, -entry->numer, entry->denom);
      Matrix_add_scaled_row(m, row, pivot_row, &factor);
      /* printf("add %ld/%ld * row %d to row %d\n", */
      /*        (long)factor.numer, (long)factor.denom, */
      /*        pivot_row, row); */
      /* Matrix_print(m); */
    }

    ++pivot_row;
    ++pivot_col;
  }

  // now back-propagate to clear out zeros above pivot entries
  for (pivot_row = m->height-1; pivot_row >= 0; --pivot_row) {
    // find first nonzero entry
    for (pivot_col = 0; pivot_col < m->width; ++pivot_col) {
      entry = Matrix_ptr(m, pivot_row, pivot_col);
      if (entry->numer != 0) {
        // should be 1
        assert(Fraction_equals_int(entry, 1));
        break;
      }
    }

    // empty row
    if (pivot_col == m->width) continue;

    // zero-out entries above this pivot
    for (int row=0; row < pivot_row; ++row) {
      entry = Matrix_ptr(m, row, pivot_col);
      if (entry->numer == 0) continue;
      Fraction_set(&factor, -entry->numer, entry->denom);
      Matrix_add_scaled_row(m, row, pivot_row, &factor);
      /* printf("zero out row %d col %d\n", row, pivot_col); */
      /* printf("add %ld/%ld * row %d to row %d\n", */
      /*        (long)factor.numer, (long)factor.denom, */
      /*        pivot_row, row); */
      /* Matrix_print(m); */
    }
  }
}

/* max length value -9223372036854775808/9223372036854775808 */
void Matrix_format_cell(Matrix *m, int row, int col, char buf[41]) {
  Fraction *entry = Matrix_ptr(m, row, col);
  if (entry->denom ==1) {
    snprintf(buf, 41, "%" PRIi64, entry->numer);
  } else {
    snprintf(buf, 41, "%" PRIi64 "/%" PRIi64, entry->numer, entry->denom);
  }
}

int Matrix_col_max_formatted_width(Matrix *m, int col) {
  char buf[41];
  int max = 0;
  for (int row=0; row < m->height; ++row) {
    Matrix_format_cell(m, row, col, buf);
    int len = strlen(buf);
    if (len > max) max = len;
  }
  return max;
}

void Matrix_print(Matrix *m) {
  int line_len = 0;
  int *col_widths = (int*) malloc(sizeof(int) * m->width);
  for (int col=0; col < m->width; ++col) {
    col_widths[col] = Matrix_col_max_formatted_width(m, col);
    if (col > 0) line_len++;
    line_len += col_widths[col];
  }

  char *line = (char*) malloc(line_len + 1);
  line[line_len] = 0;

  char buf[41];  // for each entry
  for (int row=0; row < m->height; ++row) {
    memset(line, ' ', line_len);
    int pos = 0;
    for (int col=0; col < m->width; ++col) {
      Matrix_format_cell(m, row, col, buf);
      int len = strlen(buf);
      memcpy(line + pos + col_widths[col] - len, buf, len);
      pos += col_widths[col] + 1;
    }
    puts(line);
  }

  free(line);
  free(col_widths);
}


void testMatrix() {
  Matrix m;
  Matrix_init(&m, 3, 6);
  int rows[3][6] = {
    {0, 3, -6, 6, 4, -5},
    {3, -7, 8, -5, 8, 9},
    {3, -9, 12, -9, 6, 15}
  };

  for (int r=0; r < 3; ++r)
    for (int c=0; c < 6; ++c)
      Matrix_seti(&m, r, c, rows[r][c]);
  Matrix_print(&m);

  Matrix_row_reduce(&m);
  printf("\n");
  Matrix_print(&m);
  

  Matrix_destroy(&m);
}


#define FNV_HASH_INIT 2166136261u
#define FNV_HASH_PERMUTE 16777619

uint32_t hash(const void *data_v, size_t size) {
  const unsigned char *data = (const unsigned char*) data_v;
  uint32_t hash = FNV_HASH_INIT;
  for (size_t i=0; i < size; ++i) {
    hash = hash ^ data[i];
    hash = hash * FNV_HASH_PERMUTE;
  }
  return hash;
}


uint32_t hashString(const char *str) {
  const unsigned char *p = (const unsigned char *) str;
  uint32_t hash = FNV_HASH_INIT;
  for (; *p; ++p) {
    hash = hash ^ *p;
    hash = hash * FNV_HASH_PERMUTE;
  }
  return hash;
}


void StringMap_init(StringMap *map, int init_capacity) {
  map->size = 0;
  
  // set a minimum size of 2, so at least one element can be added before
  // the table grows
  map->capacity = init_capacity < 2 ? 2 : init_capacity;

  map->table = (StringMapEntry*) calloc(sizeof(StringMapEntry), map->capacity);
  assert(map->table);
}

  
void StringMap_destroy(StringMap *map) {
  assert(map->table);
  StringMapEntry *entry = map->table;
  StringMapEntry *end = map->table + map->capacity;
  for (; entry < end; ++entry)
    if (entry->key) free(entry->key);
  free(map->table);
}

// find a home for this key. 
StringMapEntry* StringMap_find_entry(StringMap *map, const char *key) {
  return 0;
}
  
// returns 1 this was a new entry, otherwise 0
int StringMap_set_ptr(StringMap *map, const char *key, void *value) {
  return 0;
}


// returns 1 this was a new entry, otherwise 0
int StringMap_set_int(StringMap *map, const char *key, int64_t value);
// returns NULL if not found
StringMapEntry* StringMap_find(StringMap *map, const char *key);
// returns NULL if not found
void* StringMap_get_ptr(StringMap *map, const char *key);
// returns 0 if not found
int64_t StringMap_get_int(StringMap *map, const char *key);

