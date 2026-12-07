/*
  Advent of Code 2026, Day 6: Obscured Airfield

  Discovering a 2-d mesh based on node connectivity.

  Ed Karrels, ed.karrels@gmail.com, December 2026
*/

#include "common.h"


// well, that's appropriate
#define MAX_ID 2026


typedef struct {
  int id, nb_count;
  int nb[4];  // neighbors
} Line;


typedef struct {
  int id, nb_count, row, col;
  int nb[4];
} Node;


void printNode(const Node *node) {
  printf("node %d (row=%d, col=%d):", node->id, node->row, node->col);
  for (int i=0; i < node->nb_count; ++i)
    printf(" %d", node->nb[i]);
  printf("\n");
}


/* add dest to nodes[src].nb[] */
void addNeighbor(Node nodes[], int src, int dest) {
  assert(src <= MAX_ID && dest <= MAX_ID);
  Node *node = nodes + src;
  for (int i=0; i < 4; ++i)
    if (node->nb[i] == dest) return;

  if (node->nb_count >= 4) {
    printf("Cannot add %d to %d\n", dest, src);
    return;
  }

  node->nb[node->nb_count++] = dest;
}


/* Parse a line like "5-7,6,2" storing the first value in
   id, and the rest in nb[]. I'd use my stringToInts() function, but
   it would think the hyphen is a negative sign on the second value. */
void parseLine(Line *line, const char *str) {
  memset(line, 0, sizeof(Line));

  int consumed;
  if (1 != sscanf(str, "%d%n", &line->id, &consumed)) {
    printf("Error parsing %s\n", str);
    return;
  }

  str += consumed;
  if (*str == '-') ++str;
  
  line->nb_count = 0;
  while (*str && 1 == sscanf(str, "%d%n",
                              &line->nb[line->nb_count], &consumed)) {
    line->nb_count++;
    if (line->nb_count == 4) return;
    str += consumed;
    if (*str == ',') ++str;
  }
}


/* scan the data to find the largest ID and most number of neighbors
   listed on one line */
void findMaxId(Strings *input) {
  int max_id = 0, value, consumed, max_neighbors = 0;
  char *pos;
  int n = Strings_size(input);
  for (int i=0; i < n; ++i) {
    char *line = Strings_get(input, i);
    if (1 != sscanf(line, "%d%n", &value, &consumed)) {
      printf("Error parsing %s\n", line);
      return;
    }
    max_id = MAX(max_id, value);

    line += consumed;
    if (*line == '-') ++line;
    int n_neighbors = 0;
    while (*line && 1 == sscanf(line, "%d%n", &value, &consumed)) {
      max_id = MAX(max_id, value);
      n_neighbors++;
      line += consumed;
      if (*line == ',') ++line;
    }
    max_neighbors = MAX(max_neighbors, n_neighbors);
  }
  printf("max_neighbors = %d\n", max_neighbors);
  printf("max_id = %d\n", max_id);
}


/* Parse the input into an array of nodes */
void readNodes(Strings *input, Node nodes[2027]) {
  memset(nodes, 0, sizeof(Node) * 2027);
  
  for (int i=0; i <= MAX_ID; ++i)
    nodes[i].id = i;
      
  int n = Strings_size(input);
  Line line;
  for (int i=0; i < n; ++i) {
    parseLine(&line, Strings_get(input, i));
    for (int ni=0; ni < line.nb_count; ++ni) { // neighbor index
      int nb = line.nb[ni];
      addNeighbor(nodes, line.id, line.nb[ni]);
      addNeighbor(nodes, line.nb[ni], line.id);
    }
  }
}


/* Returns the first node with two neighbors. We'll make this our
   upper-left corner.

   For testing, this function will choose one of the four 2-neighbor
   corners, and may reverse the order of its neighbors.
*/
int firstCorner(Node nodes[]) {
  int corner_no = 3;  // this will rotate the grid
  int reverse_nb = 0;  // this will flip the grid

  int corners_seen = 0;
  for (int i=0; i <= MAX_ID; ++i) {
    if (nodes[i].nb_count == 2) {
      if (corner_no == corners_seen) {
        if (reverse_nb) {
          int tmp = nodes[i].nb[0];
          nodes[i].nb[0] = nodes[i].nb[1];
          nodes[i].nb[1] = tmp;
        }
        return i;
      }
      corners_seen++;
    }
  }
  return -1;
}


/* Return the first of this node's neighbors that are not prev and
   have less than four neighbors. */
int nextPerimeterNode(Node nodes[], int node_id, int prev) {
  Node *node = nodes + node_id;
  // assert(node->nb_count == 3);
  for (int i=0; i < node->nb_count; ++i) {
    if (node->nb[i] == prev) continue;
    if (nodes[node->nb[i]].nb_count > 3) continue;
    return node->nb[i];
  }

  printf("Error in nextPerimeterNode(%d) none found\n", node_id);
  return 0;
}


/* Find the node adjacent to both n1 and n2 that is not not_this.
   Use this to find interior nodes:

      not_this --- n2
          |         |
         n1 ------ <result>

 */
int commonNode(Node nodes[], int n1, int n2, int not_this) {
  for (int i1 = 0; i1 < nodes[n1].nb_count; ++i1) {
    if (nodes[n1].nb[i1] == not_this) continue;
    for (int i2 = 0; i2 < nodes[n2].nb_count; ++i2) {
      if (nodes[n1].nb[i1] == nodes[n2].nb[i2]) {
        return nodes[n1].nb[i1];
      }
    }
  }
  printf("commonNode failed on %d,%d,%d\n", n1, n2, not_this);
  return -1;
}


/* Find the size of the grid by tracing the top row, then the right side. */
void gridSize(Node nodes[], int top_left, int *width, int *height) {
  int row=0, col=1;
  int prev = top_left;
  int node_id = nodes[top_left].nb[0];

  // trace the top row, until a node with only two neighbors is found
  do {
    int next = nextPerimeterNode(nodes, node_id, prev);
    // printf("%d > %d\n", node_id, next);
    prev = node_id;
    node_id = next;
    col++;
  } while (nodes[node_id].nb_count != 2);

  // trace the righmost column
  do {
    int next = nextPerimeterNode(nodes, node_id, prev);
    prev = node_id;
    node_id = next;
    row++;
  } while (nodes[node_id].nb_count != 2);

  *width = col + 1;
  *height = row + 1;
}


/* Assign a node to a spot in the grid, copying it to the grid array
   as well as setting the row and col fields so it knows where it's at */
void gridAssign(Node nodes[], Node grid[], int width,
                int node_id, int row, int col) {
  nodes[node_id].row = row;
  nodes[node_id].col = col;
  grid[row*width + col] = nodes[node_id];
}


void part1(Strings *input) {
  Node nodes[MAX_ID+1];
  readNodes(input, nodes);

  int top_left = firstCorner(nodes);
  printf("top left: ");
  printNode(nodes + top_left);

  int height, width;
  gridSize(nodes, top_left, &width, &height);
  printf("size %d x %d\n", height, width);

  int node_count = 0;
  for (int i=0; i <= MAX_ID; ++i)
    if (nodes[i].nb_count > 0)
      ++node_count;
  printf("%d nodes\n", node_count);

  // array of nodes
  Node *grid = (Node*) malloc(sizeof(Node) * height * width);
  
  // fill first row

  // start with the top_left and one of its neighbors, which we'll
  // assume is at row 0, column 1
  gridAssign(nodes, grid, width, top_left, 0, 0);
  int node_01 = nodes[top_left].nb[0];
  gridAssign(nodes, grid, width, node_01, 0, 1);
  printf("node01 ");
  printNode(&grid[1]);

  for (int col=2; col < width; ++col) {
    int node_id = nextPerimeterNode(nodes, grid[col-1].id, grid[col-2].id);
    gridAssign(nodes, grid, width, node_id, 0, col);
  }

  for (int row=1; row < height; ++row) {
    int node_id;
    if (row == 1) {
      node_id = nextPerimeterNode(nodes, grid[0].id, grid[1].id);
    } else {
      node_id = nextPerimeterNode(nodes, grid[(row-1)*width].id,
                                  grid[(row-2)*width].id);
    }
    gridAssign(nodes, grid, width, node_id, row, 0);

    for (int col=1; col < width; ++col) {
      int north = grid[(row-1)*width + col].id;
      int west = grid[row*width + (col-1)].id;
      int north_west = grid[(row-1)*width + (col-1)].id;
      
      // look for a node that is shared by the nodes to my left and above
      node_id = commonNode(nodes, west, north, north_west);
      if (node_id == -1) break;

      gridAssign(nodes, grid, width, node_id, row, col);
    }
  }

  // width is odd, center is floor(width/2)
  int center_row = height/2, center_col = width/2;
  int node_id = grid[center_row * width + center_col].id;
  printf("\ngrid[%d,%d] = %d\n", center_row, center_col, node_id);
  printNode(nodes + node_id);

  printNode(nodes + 1);
  printNode(nodes + 2);
  printNode(nodes + 3);
  printNode(nodes + 2026);

  /*
    The light with ID 1 goes at coordinates 47,30.
    The light with ID 2 goes at coordinates 29,59.  (up 18, right 29)
    The light with ID 3 goes at coordinates 56,35.  (down 9, right 5)

    node 1 (row=27, col=36)
    node 2 (row=9, col=7)  (up 18, left 29)
    node 3 (row=36, col=31)  (down 9, left 5)
    node 2026 (row=11, col=19)  (up 16, left 17)

    dr = 1
    dc = -1

    31,47

    another input:
    node 1 (row=27, col=4): 1624 1291 95 1584
    node 2 (row=9, col=33): 599 703 88 1008  (up 18, right 29)
    node 3 (row=36, col=9): 383 1565 627 788  (down 9, right 5)
    node 2026 (row=19, col=14): 1506 1512 277 1148
  */

  int my_dr = nodes[2].row - nodes[1].row;
  int my_dc = nodes[2].col - nodes[1].col;
  printf("my_dr=%d, my_dc=%d\n", my_dr, my_dc);

  // as the official coordinate change, this is how my coordinates
  // should change. 
  Direction vert, horiz;
  if (abs(my_dr) == 18) {
    // my up and down are aligned with the official up & down, but they
    // might be inverted
    assert(abs(my_dc) == 29);
    vert.dc = 0;
    horiz.dr = 0;
    
    if (my_dr == -18) {
      vert.dr = 1;
    } else {
      vert.dr = -1;
    }

    if (my_dc == 29) {
      horiz.dc = 1;
    } else {
      horiz.dc = -1;
    }
  } else {
    // I'm rotated, so left-right is up-down and vice-versa
    assert(abs(my_dr) == 29 && abs(my_dc) == 18);
    vert.dr = 0;
    horiz.dc = 0;

    if (my_dr == -29) {
      horiz.dr = -1;
    } else {
      horiz.dr = 1;
    }

    if (my_dc == -18) {
      vert.dc = 1;
    } else {
      vert.dc = -1;
    }
  }

  printf("vert=(%d, %d)  horiz=(%d, %d)\n",
         vert.dr, vert.dc, horiz.dr, horiz.dc);

  Point node2 = {nodes[1].row, nodes[1].col};
  node2.r += -18 * vert.dr + 29 * horiz.dr;
  node2.c += -18 * vert.dc + 29 * horiz.dc;
  printf("node2 at %d,%d ", node2.r, node2.c);
  int offset = node2.r * width + node2.c;
  if (offset < 0 || offset >= MAX_ID) {
    printf("  <out of range>\n");
  } else {
    printNode(&grid[offset]);
  }

  Point node3 = {nodes[1].row, nodes[1].col};
  node3.r += 9 * vert.dr + 5 * horiz.dr;
  node3.c += 9 * vert.dc + 5 * horiz.dc;
  printf("node3 at %d,%d ", node3.r, node3.c);
  printNode(&grid[node3.r * width + node3.c]);

  printNode(&nodes[2026]);
  printf("from node1 to node2026 is %d%+d, %d%+d\n",
         nodes[1].row, nodes[2026].row - nodes[1].row,
         nodes[1].col, nodes[2026].col - nodes[1].col);

  int goal_dr = nodes[2026].row - nodes[1].row;
  int goal_dc = nodes[2026].col - nodes[1].col;
  printf("in my reference row%+d col%+d\n", goal_dr, goal_dc);
  int inverse_dr = vert.dr
    ? (goal_dr / vert.dr)
    : (goal_dr / horiz.dr);
  int inverse_dc = vert.dc
    ? (goal_dc / vert.dc)
    : (goal_dc / horiz.dc);
  printf("inverse %d, %d -> %d, %d\n",
         inverse_dr, inverse_dc,
         47 + inverse_dr, 30 + inverse_dc);
  
  free(grid);
}


void part2(Strings *input) {

}


int main(int argc, char **argv) {
  const char *filename = "day6.in";
  if (argc >= 2) filename = argv[1];

  Strings *input = readFileStrings(filename);
  // int height, width;
  // char **grid = Strings_toCharGrid(input, &height, &width);
  
  part1(input);
  part2(input);
  
  Strings_destroy(input);
  // free(grid);

  return 0;
}
