EXECS =  day1 day2 day3 day4 day5 day6 day7 day8 day9 day10 day11 day12

# CC = gcc -std=gnu23 -g -Wall

ifeq "$(shell uname)" "Darwin"
  # MacOS
  CC = clang -g -Wall
  CC += -fsanitize=address -fno-omit-frame-pointer
else
  CC = gcc -std=gnu2x -g -Wall
endif


# to enable leak detection, disable the sanitizer and run as:
#   MallocStackLogging=1 leaks -quiet --atExit -- ./myprogram ...

all: common.o $(EXECS)

common.o: common.c common.h common_vectors.h common_vectors.c
	$(CC) -c $<

common_vectors.h: vector.h.m4
	m4 -DNAME=IntVector -DTYPE=int < $< > $@
	m4 -DNAME=LongVector -DTYPE=int64_t < $< >> $@

common_vectors.c: vector.c.m4
	m4 -DNAME=IntVector -DTYPE=int < $< > $@
	m4 -DNAME=LongVector -DTYPE=int64_t < $< >> $@

# macro_lib.o: macro_lib.c macro_lib.h
# 	$(CC) -c $<

# macro_lib.h: vector.h.m4
# 	m4 -DNAME=LongVector -DTYPE=int64_t < vector.h.m4 > macro_lib.h

# macro_lib.c: vector.c.m4
# 	m4 -DNAME=LongVector -DTYPE=int64_t < vector.c.m4 > macro_lib.c

test_day1_2025: test_day1_2025.c common.o
	$(CC) -o $@ $^

day1: day1.c common.o
	$(CC) -o $@ $^

day2: day2.c common.o
	$(CC) -o $@ $^

day3: day3.c common.o
	$(CC) -o $@ $^

day4: day4.c common.o
	$(CC) -o $@ $^

day5: day5.c common.o
	$(CC) -o $@ $^

day6: day6.c common.o
	$(CC) -o $@ $^

day7: day7.c common.o
	$(CC) -o $@ $^

day8: day8.c common.o
	$(CC) -o $@ $^

day9: day9.c common.o
	$(CC) -o $@ $^

day10: day10.c common.o state_heap_templategen.c
	$(CC) -o $@ day10.c common.o

state_heap_templategen.c: heap.c.m4
	m4 -DNAME=StateHeap -DTYPE="State" < $< > $@

day11: day11.c common.o ranges.h ranges.c
	$(CC) -o $@ day11.c common.o

ranges.h: vector.h.m4
	m4 -DNAME=Ranges -DTYPE="Range" < vector.h.m4 > ranges.h

ranges.c: vector.c.m4
	m4 -DNAME=Ranges -DTYPE="Range" < vector.c.m4 > ranges.c


day12: day12.c common.o day12_traverse_queue_templategen.c \
	day12_cell_node_heap_templategen.c
	$(CC) -o $@ day12.c common.o

day12_traverse_queue_templategen.c: queue.c.m4
	m4 -DNAME=TraverseQueue -DTYPE="TraverseNode" < $< > $@

day12_cell_node_heap_templategen.c: heap.c.m4
	m4 -DNAME=CellNodeHeap -DTYPE="CellNode" < $< > $@

clean:
	rm -rf *.o *~ $(EXECS) *.dSYM ranges.[ch] common_vectors.[ch]

