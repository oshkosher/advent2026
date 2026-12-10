EXECS =  day1 day2 day3 day4 day5 day6 day7 day8 day9 day10
# day11 day12

# CC = gcc -std=gnu23 -g -Wall

ifeq "$(shell uname)" "Darwin"
  # MacOS
  CC = clang -g
  CC += -fsanitize=address -fno-omit-frame-pointer
else
  CC = gcc -std=gnu2x -g -Wall
endif


# to enable leak detection, disable the sanitizer and run as:
#   MallocStackLogging=1 leaks -quiet --atExit -- ./myprogram ...

all: common.o $(EXECS)

common.o: common.c common.h
	$(CC) -c $<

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

day10: day10.c common.o
	$(CC) -o $@ $^

day11: day11.c common.o
	$(CC) -o $@ $^

day12: day12.c common.o
	$(CC) -o $@ $^

clean:
	rm -rf *.o *~ $(EXECS) *.dSYM

