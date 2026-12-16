/*
  Advent of Code 2026, Day 12: Unfathomable Workshop

  Layered recursive maze.

  Ed Karrels, ed.karrels@gmail.com, December 2026
*/

#include "common.h"


typedef struct {
  char name;
  int grid_size;
  char **recursive, **mundane;

  // cost to enter mundane version via (entry) and exit via (exit)
  //   = traversal_cost[entry*4 + exit];
  // when entry and exit are sides NESW = [0, 1, 2, 3]
  int traversal_cost[16];
  
} Room;


typedef struct {
  int row, col, distance;
} TraverseNode;


// m4 -DNAME=TraverseQueue -DTYPE="TraverseNode" < queue.c.m4 > day12_traverse_queue.c
#include "day12_traverse_queue_templategen.c"


void foundTraversalDistance(Room *room, int entry_wall, int exit_wall,
                            int distance) {
  if (exit_wall <= entry_wall) return;
  /*
  printf("room %c %d -> %d = %d\n", room->name, entry_wall, exit_wall,
         distance);
  */
  room->traversal_cost[entry_wall * 4 + exit_wall] = distance;
  room->traversal_cost[exit_wall * 4 + entry_wall] = distance;
}


void traverseMundaneRoomBFS(Room *room, int entry_wall,
                            int entry_r, int entry_c) {
  char **grid = gridCopy(room->mundane, room->grid_size, room->grid_size);
  TraverseNode entry_node = {entry_r, entry_c, 0};
  TraverseQueue q;
  
  TraverseQueue_init(&q, 20);
  TraverseQueue_push_back(&q, entry_node);

  while (!TraverseQueue_is_empty(&q)) {
    TraverseNode node = TraverseQueue_pop_front(&q);
    grid[node.row][node.col] = '#';
    
    if (node.distance > 0) {
      if (node.row == 0) {
        foundTraversalDistance(room, entry_wall, NORTH, node.distance + 1);
        continue;
      } else if (node.col == room->grid_size-1) {
        foundTraversalDistance(room, entry_wall, EAST, node.distance + 1);
        continue;
      } else if (node.row == room->grid_size-1) {
        foundTraversalDistance(room, entry_wall, SOUTH, node.distance + 1);
        continue;
      } else if (node.col == 0) {
        foundTraversalDistance(room, entry_wall, WEST, node.distance + 1);
        continue;
      }
    }

    TraverseNode next;
    next.distance = node.distance + 1;
    
    for (int dir=0; dir < 4; ++dir) {
      if (canStep(grid, room->grid_size, room->grid_size,
                  node.row, node.col, dir)) {
        move_rc(&next.row, &next.col, node.row, node.col, dir, 1);
        assert(grid[next.row][next.col] != '#');
        TraverseQueue_push_back(&q, next);
      }
    }
  }

  TraverseQueue_destroy(&q);
  free(grid);
}


void computeTraversalCosts(Room *room) {
  for (int i=0; i < 16; ++i)
    room->traversal_cost[i] = INT_MAX;

  traverseMundaneRoomBFS(room, NORTH, 0,                 room->grid_size/2);
  traverseMundaneRoomBFS(room, EAST,  room->grid_size/2, room->grid_size-1);
  traverseMundaneRoomBFS(room, SOUTH, room->grid_size-1, room->grid_size/2);
  traverseMundaneRoomBFS(room, WEST,  room->grid_size/2, 0);
}


Room* readRoom(Strings *input, int *line_no) {
  // skip blank lines
  while (*line_no < input->size && 0 == Strings_get_len(input, *line_no))
    ++*line_no;

  if (*line_no >= input->size) return 0;

  Room *room = (Room*) malloc(sizeof(Room));
  
  const char *line = Strings_get(input, *line_no);
  assert(!strncmp(line, "Room \"", 6));
  room->name = line[6];

  ++*line_no;
  // blank line
  assert(0 == Strings_get_len(input, *line_no));
  
  ++*line_no;
  room->grid_size = Strings_get_len(input, *line_no);
  room->recursive = gridCreate(room->grid_size, room->grid_size, '.');
  for (int r=0; r < room->grid_size; ++r) {
    assert(*line_no < input->size &&
           Strings_get_len(input, *line_no) == room->grid_size);
    gridPasteRow(room->recursive, room->grid_size, r, 0,
                 Strings_get(input, *line_no), room->grid_size);
    ++*line_no;
  }

  // blank line
  assert(0 == Strings_get_len(input, *line_no));
  
  ++*line_no;  
  room->mundane = gridCreate(room->grid_size, room->grid_size, '.');
  for (int r=0; r < room->grid_size; ++r) {
    assert(*line_no < input->size &&
           Strings_get_len(input, *line_no) == room->grid_size);
    gridPasteRow(room->mundane, room->grid_size, r, 0,
                 Strings_get(input, *line_no), room->grid_size);
    ++*line_no;
  }

  computeTraversalCosts(room);
  
  return room;
}


void printRoom(Room *room) {
  printf("Room \"%c\":\n\n", room->name);
  printGrid(room->recursive);
  putchar('\n');
  printGrid(room->mundane);
  for (int entry=0; entry < 3; ++entry) {
    for (int exit=entry+1; exit < 4; ++exit) {
      int ti = entry*4 + exit;
      if (room->traversal_cost[ti] < INT_MAX) {
        printf("traverse %d -> %d: %d\n", entry, exit,
               room->traversal_cost[ti]);
      }
    }
  }
  putchar('\n');
}


void parseInput(Room *rooms[127], Strings *input, char room_list[128]) {
  Room *room;
  int line_no = 0;
  int room_idx = 0;
  
  while ((room = readRoom(input, &line_no)) != NULL) {
    rooms[(int)room->name] = room;
    room_list[room_idx++] = room->name;
  }
  room_list[room_idx] = 0;
}


void verifyMiddleDoors(char room_list[], Room rooms[127]) {
  
  for (const char *name = room_list; *name; ++name) {
    Room *r = &rooms[(int)*name];
    assert(*name == r->name);

    int middle = r->grid_size / 2;

    for (int i = 0; i < r->grid_size; ++i) {
      char expected = i == middle ? '.' : '#';
      
      // check top row
      char cell = r->mundane[0][i];
      if (cell != expected)
        printf("room %c mundane[0][%d] = %c\n",
               r->name, i, cell);

      // check bottom row
      cell = r->mundane[r->grid_size-1][i];
      if (cell != expected)
        printf("room %c mundane[%d][%d] = %c\n",
               r->name, r->grid_size-1, i, cell);

      // check left column
      cell = r->mundane[i][0];
      if (cell != expected)
        printf("room %c mundane[0][%d] = %c\n",
               r->name, i, cell);

      // check right column
      cell = r->mundane[i][r->grid_size-1];
      if (cell != expected)
        printf("room %c mundane[%d][%d] = %c\n",
               r->name, i, r->grid_size-1, cell);
      
    }
  }
  printf("verify done\n");
}
               


void part1(char room_list[], Room *rooms[]) {

}


void part2(char room_list[], Room *rooms[]) {

}


int main(int argc, char **argv) {
  const char *filename = "day12.in";
  if (argc >= 2) filename = argv[1];

  Strings *input = readFileStrings(filename);
  Room *rooms[127] = {0};
  char room_list[128];
  
  parseInput(rooms, input, room_list);
  Strings_destroy(input);

  printf("Rooms: %s\n", room_list);
  for (const char *r = room_list; *r; ++r) {
    Room *room = rooms[(int) *r];
    printRoom(room);
    putchar('\n');
  }

  // verify that with mundame rooms they have an entry only at the middle
  // cell of each wall
  // verifyMiddleDoors(room_list, rooms);
  
  part1(room_list, rooms);
  part2(room_list, rooms);

  for (const char *r = room_list; *r; ++r) {
    Room *room = rooms[(int) *r];
    free(room->recursive);
    free(room->mundane);
    free(room);
  }

  return 0;
}
