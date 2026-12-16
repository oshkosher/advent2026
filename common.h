#ifndef __ADVENT_COMMON_H__
#define __ADVENT_COMMON_H__

#include <assert.h>
#include <ctype.h>
#include <inttypes.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __WINDOWS__
typedef long long ssize_t;
#else
#include <sys/types.h>
#endif

#ifdef __APPLE__
#include <mach/mach_time.h>
#endif

// #include "int_vectors.h"
#include "common_vectors.h"

#define UP 0
#define RIGHT 1
#define DOWN 2
#define LEFT 3

#define NORTH 0
#define EAST 1
#define SOUTH 2
#define WEST 3

#define MIN(a,b) ((b) < (a) ? (b) : (a))
#define MAX(a,b) ((b) > (a) ? (b) : (a))

extern const char *ARROW_CHARS;

typedef struct {
  int r, c;
} Point;

typedef struct {
  int dr, dc;
} Direction;

// up, right, down, left
extern const Direction direction_vector[4];


// infer input file name from argv[0]
char *inputFilename(char **argv);

/* Returns the number of lines in the file starting at the current position.
   If the last line in the file does not have a trailing newline, it still
   counts as a line. So both "foo\nbar\n" and "foo\nbar" are two lines.
   Before returning, this seeks the file pointer to where it was before
   the call. */
int countFileLines(FILE *inf);

double getSeconds(); // time in seconds since some epoch.
int64_t getNanos();  // time in nanoseconds since some epoch.


// store a string pointer and its length
// yes, I'm using ints, because I don't expect this code to run on anything
// where and int is less than 4 bytes and using unsigned variables for
// sizes is a recipe for errors.
typedef struct {
  int len;
  char *str;
} StringWithLength;

// realloc string to append s
void String_append(StringWithLength *string, const char *s);


/* An automatically-expanding array of strings.
   As strings are added to it, the array will automatically grow.
   (sort of like a C++ vector<string> or Java ArrayList<String>)

   'size' is the number of elements in array[] that may be accessed
   by Strings_set() and Strings_get(). Calling Strings_set() or Strings_get()
   with index < 0 or index >= size is an error and should cause
   an assertion failure.

   The size of the array can be changed with Strings_resize() or
   Strings_add().

   'capacity' is number of elements currently allocated for array.
   'size' will always be less than or equal to 'capacity'.

   The reason size and capacity are two different variables is so that
   we don't have to reallocate every time a string is added to the
   array.

   It is initialized with a capacity of 10 and size of 0.  The user
   can add up to 10 strings and array will not need to be
   reallocated-- just change 'size'.  When the user wants to add the
   11th string, the array will be reallocated to hold 20 strings. If
   that fills up, reallocate it to hold 40 strings, and so on.

   Why double the size each time rather than just adding another 10
   elements? Reallocations can be expensive, and the performance
   will probably suffer if you do a lot of them.
*/
typedef struct {
  /* An array of pointers to the strings in the array and their lengths.
     NULL values are allowed. Their length will be 0. */
  StringWithLength *array;

  /* The current size of the array. */
  int size;
  
  /* The allocated size of array. */
  int capacity;

  int is_sorted;
} Strings;


/* Allocate and return a new Strings structure. */
Strings *Strings_create();

/* Deallocate a Strings structure.
   Every non-NULL entry in array from array[0] to array[size-1] will
   need to be free()d.
*/
void Strings_destroy(Strings *s);

/* Return the number of entries in use in this array. */
int Strings_size(Strings *s);


/* Sets the size of the array.

   If the array grows, new entries will be initialized to NULL.
   If the array shrinks, entries past the new end of the array
   will be deallocated. 

   If the new size is larger than the capacity of the array, the
   capacity will need to be increased, meaning the array will need to
   be reallocated.  The new capacity should be at least twice as big
   as it was before. In other words:

   if new_size > capacity:
     new_capacity = maximum(capacity * 2, new_size);
*/
void Strings_resize(Strings *s, int new_size);

/* Allocate a copy of 'str' and store it in array[index].
   If 'str' is NULL, just store NULL in array[index].
*/
void Strings_set(Strings *s, int index, const char *str);

/* Copy the first (len) bytes of (str) into entry (index). */
void Strings_set_n(Strings *s, int index, const char *str, int len);

/* Returns the string stored at array[index].
   If array[index]==NULL, this will return NULL.

   This does not return a copy of the string; it returns the actual
   char* stored at array[index]. This means the caller must not
   deallocate the string. Also, if the caller modifies the string, it
   will be modifying the copy in use by this data structure.
*/
char *Strings_get(Strings *s, int index);

/* Returns the length of the string stored at array[index]. */
int Strings_get_len(Strings *s, int index);

/* Make the array 1 element longer and set that new element to a
   copy of 'str', or NULL if str is NULL.
   Returns a pointer to the StringWithLength object containing the
   copy that was created. */
StringWithLength* Strings_add(Strings *s, const char *str);

/* Copy the first (len) bytes of (str) into a new entry.
   Returns a pointer to the StringWithLength object containing the
   copy that was created. */
StringWithLength* Strings_add_n(Strings *s, const char *str, int len);

/* sort the strings */
void Strings_sort(Strings *s);

/* Find a given string in the array. Returns -1 if not found.
   If the array is sorted, is_sorted flag will be set, and a
   binary search can be used rather than linear. */
int Strings_find(Strings *s, const char *str);

/* Returns a string with all the strings in s joined together with the
   given delimiter between them. Caller must deallocate the result. */
char *Strings_join(Strings *s, const char *delim);

// reads a file into a Strings object.
// caller must deallocate with Strings_destroy().
Strings *readFileStrings(const char *filename);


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
char **Strings_toCharGrid(Strings *s, int *height, int *width);


/* Create a grid with the given size and fill character.
   Each row is a valid string, terminated with a nul character.
     (grid[i][width] == '\0')
   The array of row pointers will be terminated with NULL
     (grid[height] == NULL)
   Called must deallocate with free(). */
char **gridCreate(int height, int width, char fill_value);


/* Reallocate a copy of the grid with a border of the given width and value.
   The old copy of the grid will be deallocated. Caller must free() the result.
   *height and *width will be increased by 2 * border_width.
 */
char **gridAddBorder(char **grid, int *height, int *width, int border_width,
                     char fill_value);

/* Create a copy of a grid. Caller must deallocate. */
char **gridCopy(char **src, int height, int width);

/* Fill a grid with the given value. */
void gridFill(char **src, int height, int width, char value);

/* Copy the contents of one grid onto another. */
void gridPaste(char **dest, int dest_height, int dest_width,
               int dest_row, int dest_col,
               char **src, int src_height, int src_width);

/* Copy a string into a row of the grid, truncating if necessary */
void gridPasteRow(char **dest, int dest_width,
                  int dest_row, int dest_col,
                  const char *src, int src_length);

void printGrid(char **grid);

/* Count instances of target character. */
int gridCount(char **grid, char target);

/* Searches for first instance of target. If found, store coordinates in
   *coord and return 1. Returns 0 if not found. */
int gridSearch(char **grid, char target, Point *coord);

/* Split a given string and put the results in a Strings object.
   Caller must deallocate it with Strings_destroy().
   If delim is NULL, then the strings are split on whitespace. */
Strings *splitStringC(const char *str, const char *delim);


/* Extracts all the integers from the given string.
   Caller must deallocate the array. */
void stringToInts(int *count, int **int_array, const char *s);

/* Like stringToInts, but this adds each int to vec. */
void addIntsFromString(IntVector *vec, const char *s);

/* Extracts all the 64-bit integers from the given string.
   Caller must deallocate the array. */
void stringToLongs(int *count, int64_t **long_array, const char *s);

/* Like stringToInts, but this adds each int to vec. */
void addLongsFromString(LongVector *vec, const char *s);

/* Returns pointer to the first whitespace character at (str) or
   later.  If a NUL character ('\0') is found before any
   whitespace character, return NULL. */
const char *nextWhitespace(const char *str);

/* Returns pointer to the first non-whitespace character at (str) or
   later.  If a NUL character ('\0') is found before any
   non-whitespace character, return NULL. */
const char *nextNonWhitespace(const char *str);

// converts str to an integer *i, returns zero on error
int toInt(const char *str, int *i);

// converts str to a 64-bit integer *i, returns zero on error
int toLong(const char *str, int64_t *i);

// returns greatest common denominator of a and b
int64_t gcd(int64_t a, int64_t b);

// returns GCD, sets *s and *t such that s*a + t*b = gcd(a,b)
int64_t extendedEuclidean(int64_t a, int64_t b, int64_t *s, int64_t *t);

// compute multiplicative inverse (inv) of a mod m such that a * inv mod m = 1
int64_t modInverse(int64_t a, int64_t m);

// chineseRemainderTheorem([[m, a], ...]) - return t s.t. t%m==a for all
int64_t chineseRemainderTheorem(int count, int64_t eq[][2]);

/* compute a mod m, even if a is negative */
int64_t modulo(int64_t a, int64_t m);

// return (a*b) % m, even if a*b overflows int64_t
int64_t multiplyMod(int64_t a, int64_t b, int64_t m);

// returns a^n % m
int64_t powerMod(int64_t a, int64_t n, int64_t m);

void sortInts(int n, int *array);

// given sorted array, find index such that array[index] == value
// if not found, return -1
int binarySearchInts(int n, const int *array, int value);

// '^' -> 0, '>' -> 1, etc
int arrowToDir(char arrow);

// return this direction turned right 90 degrees
int rightTurn(int dir);

// left 90
int leftTurn(int dir);

// return the opposite direction
int dirReverse(int dir);

// return a Point which is (p) moved (distance) steps in (direction).
Point move(Point p, int direction, int distance);

// Sets *new_r and *new_c to new coordinate after moving from (r,c).
void move_rc(int *new_r, int *new_c, int r, int c, int direction, int distance);

// Modifies a point (p) to move it in the given direction and distance.
void movep(Point *p, int direction, int distance);

/* Modifies p to move it in the given direction and distance,
   but if it goes out of bounds (0 <= p->r < height, 0 <= p->c < width),
   then it is not modified.
   Returns 1 if p has been modified and is still in bounds.
   Returns 0 if p was not modified and moving it would have gone out of bounds*/
int moveBounded(Point *p, int direction, int distance,
                int height, int width);

/* returns 1 if a step in the given direction is in bounds and does not
   land in a cell containing a '#', otherwise 0 */
int canStep(char **grid, int height, int width, int row, int col, int direction);

/* returns the number of digits in n, including '-' */
int intlen(int64_t n);

/* returns 10^p */
int64_t intpow10(int p);

// min-heap
void heapAdd(LongVector *v, int64_t value);
int64_t heapPop(LongVector *v);

typedef struct {
  int64_t numer, denom;
} Fraction;

void Fraction_set(Fraction *f, int64_t numer, int64_t denom);
void Fraction_reduce(Fraction *f);
void Fraction_add(Fraction *result, Fraction *a, Fraction *b);
void Fraction_mult(Fraction *result, Fraction *a, Fraction *b);
int Fraction_equals_int(Fraction *f, int64_t value);

// This will be called if there is an attempt to create a Fraction
// with a denominator of zero. It will output an error and then perform
// the division by zero to cause a runtime error.
void Fraction_div_by_zero(Fraction *f);

void testFraction();

/* Little Linear Algebra library */
typedef struct {
  int height, width;
  Fraction *data;
} Matrix;

// create matrix of all zeros
void Matrix_init(Matrix *m, int height, int width);
void Matrix_destroy(Matrix *m);
Fraction Matrix_get(Matrix *m, int row, int col);
Fraction* Matrix_ptr(Matrix *m, int row, int col);
void Matrix_read(Matrix *m, int row, int col, Fraction *entry);
void Matrix_set(Matrix *m, int row, int col, Fraction value);
void Matrix_seti(Matrix *m, int row, int col, int64_t value);
void Matrix_setp(Matrix *m, int row, int col, Fraction *value);
void Matrix_swap_rows(Matrix *m, int row1, int row2);
void Matrix_scale_row(Matrix *m, int row, Fraction *factor);
void Matrix_add_scaled_row(Matrix *m, int dest_row, int addend_row,
                           Fraction *factor);
void Matrix_row_reduce(Matrix *m);
void Matrix_format_cell(Matrix *m, int row, int col, char buf[41]);
int Matrix_col_max_formatted_width(Matrix *m, int col);
void Matrix_print(Matrix *m);
void testMatrix();


// hash data with FNV algorithm
uint32_t hash(const void *data, size_t size);

// hash string with FNV algorithm
uint32_t hashString(const char *str);
  

typedef struct {
  char *key;

  union {
    void *ptr;
    int64_t i;
  } value;
} StringMapEntry;


typedef struct {
  StringMapEntry *table;
  int size, capacity;
  int free_ptrs;
} StringMap;


void StringMap_init(StringMap *map, int init_size);
void StringMap_destroy(StringMap *map);
// returns 1 this was a new entry, otherwise 0
int StringMap_set_ptr(StringMap *map, const char *key, void *value);
// returns 1 this was a new entry, otherwise 0
int StringMap_set_int(StringMap *map, const char *key, int64_t value);
// returns NULL if not found
StringMapEntry* StringMap_find(StringMap *map, const char *key);
// returns NULL if not found
void* StringMap_get_ptr(StringMap *map, const char *key);
// returns 0 if not found
int64_t StringMap_get_int(StringMap *map, const char *key);
// returns 1 if key was found and remove, 0 if not found
int StringMap_remove(StringMap *map, const char *key);


#endif // __ADVENT_COMMON_H__
