// Maze generation (Prim's), Dijkstra hints and maze drawing

#include <stdlib.h>
#include <string.h>
#include "game.h"

// Prim's generator below is written for one grid size,
// so the main maze and the challenge mazes must match.
#if ROWS != MAX_CH_ROWS || COLS != MAX_CH_COLS
#error "Main maze and challenge mazes must have the same size"
#endif

#define INF 1000000000

char maze[ROWS][COLS + 1];
Door doors[TOTAL_DOORS];

static ChallengeMaze challengeMazes[TOTAL_CHALLENGE_MAZES];

// One extra life heart per challenge maze (only some mazes get one)
typedef struct
{
    int row;
    int col;
    int available;
} Heart;

static Heart hearts[TOTAL_CHALLENGE_MAZES];

static const Color BG_COLOR    = {10, 20, 38, 255};
static const Color WALL_COLOR  = {45, 75, 105, 255};
static const Color WALL_EDGE   = {75, 115, 145, 255};
static const Color FLOOR_COLOR = {20, 34, 52, 255};

//maze generation

typedef struct
{
    int row;
    int col;
} Cell;

// states used while the maze is being built
enum { UNTOUCHED, IN_FRONTIER, CARVED, RESERVED };

static int InsideMaze(int row, int col)
{
    return row >= 1 && row <= ROWS - 2 &&
           col >= 1 && col <= COLS - 2;
}

// Puts a cell on the frontier list if we haven't seen it yet
static void AddToFrontier(Cell frontier[], int *count,
                          int state[ROWS][COLS], int row, int col)
{
    if (InsideMaze(row, col) && state[row][col] == UNTOUCHED)
    {
        frontier[*count].row = row;
        frontier[*count].col = col;
        (*count)++;
        state[row][col] = IN_FRONTIER;
    }
}
// Fills grid with a random maze. Start is (1,1), exit 'E' is bottom-right.
// Used for the main maze and for every challenge maze.
static void GeneratePrimMaze(char grid[ROWS][COLS + 1])
{
    // moving 2 cells at a time keeps walls between the paths
    static const int dRow[4] = {-2, 2, 0, 0};
    static const int dCol[4] = {0, 0, -2, 2};

    Cell frontier[ROWS * COLS];
    int frontierCount = 0;
    int state[ROWS][COLS] = {{0}};

    // The exit cell is kept out of the generation. If other paths could
    // pass through it, doors behind it could never be reached because the
    // exit is closed until every door is done.
    state[ROWS - 2][COLS - 2] = RESERVED;

    // start with solid walls
    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
            grid[r][c] = '#';
        grid[r][COLS] = '\0';
    }
    // carve the starting cell
    grid[START_ROW][START_COL] = '.';
    state[START_ROW][START_COL] = CARVED;
    for (int d = 0; d < 4; d++)
        AddToFrontier(frontier, &frontierCount, state,
                      START_ROW + dRow[d], START_COL + dCol[d]);

    while (frontierCount > 0)
    {
        // take a random cell from the frontier
        int pick = rand() % frontierCount;
        Cell cell = frontier[pick];
        frontier[pick] = frontier[--frontierCount];

        // find the already-carved cells next to it
        int options[4];
        int optionCount = 0;
        for (int d = 0; d < 4; d++)
        {
            int nr = cell.row + dRow[d];
            int nc = cell.col + dCol[d];
            if (InsideMaze(nr, nc) && state[nr][nc] == CARVED)
                options[optionCount++] = d;
        }
        // connect to one of them by knocking down the wall in between
        int d = options[rand() % optionCount];
        grid[cell.row + dRow[d] / 2][cell.col + dCol[d] / 2] = '.';
        grid[cell.row][cell.col] = '.';
        state[cell.row][cell.col] = CARVED;

        for (int k = 0; k < 4; k++)
            AddToFrontier(frontier, &frontierCount, state,
                          cell.row + dRow[k], cell.col + dCol[k]);
    }

    // the exit becomes a dead end, joined to one of its two neighbours
    if (rand() % 2)
        grid[ROWS - 3][COLS - 2] = '.';
    else
        grid[ROWS - 2][COLS - 3] = '.';

    grid[ROWS - 2][COLS - 2] = 'E';
}

// New main maze + random positions for the five doors
void GenerateRandomMaze(void)
{
    Cell floorCells[ROWS * COLS];
    int floorCount = 0;

    GeneratePrimMaze(maze);

    // every path cell except the start can hold a door
    for (int r = 1; r < ROWS - 1; r++)
    {
        for (int c = 1; c < COLS - 1; c++)
        {
            if (maze[r][c] == '.' && !(r == START_ROW && c == START_COL))
            {
                floorCells[floorCount].row = r;
                floorCells[floorCount].col = c;
                floorCount++;
            }
        }
    }

    // shuffle just enough to pick TOTAL_DOORS different cells
    for (int i = 0; i < TOTAL_DOORS; i++)
    {
        int j = i + rand() % (floorCount - i);
        Cell temp = floorCells[i];
        floorCells[i] = floorCells[j];
        floorCells[j] = temp;

        doors[i].row = floorCells[i].row;
        doors[i].col = floorCells[i].col;
    }
}

// Puts a heart on a random path cell, but only in mazes 2, 4 and 5
static void PlaceChallengeHeart(int mazeIndex)
{
    Cell pathCells[MAX_CH_ROWS * MAX_CH_COLS];
    int count = 0;

    hearts[mazeIndex].available = 0;

    if (mazeIndex != 1 && mazeIndex != 3 && mazeIndex != 4)
        return;

    for (int r = 1; r < MAX_CH_ROWS - 1; r++)
    {
        for (int c = 1; c < MAX_CH_COLS - 1; c++)
        {
            if (challengeMazes[mazeIndex].cells[r][c] == '.' &&
                !(r == START_ROW && c == START_COL))
            {
                pathCells[count].row = r;
                pathCells[count].col = c;
                count++;
            }
        }
    }

    if (count == 0)
        return;

    int pick = rand() % count;
    hearts[mazeIndex].row = pathCells[pick].row;
    hearts[mazeIndex].col = pathCells[pick].col;
    hearts[mazeIndex].available = 1;
}

int IsChallengeHeartAt(int mazeIndex, int row, int col)
{
    if (mazeIndex < 0 || mazeIndex >= TOTAL_CHALLENGE_MAZES)
        return 0;

    return hearts[mazeIndex].available &&
           hearts[mazeIndex].row == row &&
           hearts[mazeIndex].col == col;
}

void CollectChallengeHeart(int mazeIndex)
{
    if (mazeIndex >= 0 && mazeIndex < TOTAL_CHALLENGE_MAZES)
        hearts[mazeIndex].available = 0;
}

// Called once per new game, the layouts stay the same until the next game
void GenerateChallengeMazes(void)
{
    for (int i = 0; i < TOTAL_CHALLENGE_MAZES; i++)
    {
        GeneratePrimMaze(challengeMazes[i].cells);
        PlaceChallengeHeart(i);
    }
}

ChallengeMaze *GetCurrentChallengeMaze(int currentDoor)
{
    if (currentDoor < 0 || currentDoor >= TOTAL_CHALLENGE_MAZES)
        return NULL;

    return &challengeMazes[currentDoor];
}

int IsWall(int row, int col)
{
    if (row < 0 || row >= ROWS || col < 0 || col >= COLS)
        return 1;

    return maze[row][col] == '#';
}

int IsChallengeWall(int row, int col, int currentDoor)
{
    ChallengeMaze *current = GetCurrentChallengeMaze(currentDoor);

    if (current == NULL)
        return 1;

    if (row < 0 || row >= MAX_CH_ROWS || col < 0 || col >= MAX_CH_COLS)
        return 1;

    return current->cells[row][col] == '#';
}


//  Dijkstra hints

typedef struct
{
    int dist;       // steps from the player
    int prevRow;    // cell we came from on the shortest path
    int prevCol;
} PathNode;

static int hintPath[ROWS][COLS];
static int challengeHintPath[ROWS][COLS];
static float hintTimeRemaining = 0.0f;

static void ClearHintPaths(void)
{
    memset(hintPath, 0, sizeof(hintPath));
    memset(challengeHintPath, 0, sizeof(challengeHintPath));
}

// Shortest distance from the player to every cell (all steps cost 1)
static void RunDijkstra(char grid[ROWS][COLS + 1], Player player,
                        PathNode nodes[ROWS][COLS])
{
    int done[ROWS][COLS] = {{0}};
    static const int dRow[4] = {-1, 1, 0, 0};
    static const int dCol[4] = {0, 0, -1, 1};

    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            nodes[r][c].dist = INF;
            nodes[r][c].prevRow = -1;
            nodes[r][c].prevCol = -1;
        }
    }

    if (player.row < 0 || player.row >= ROWS ||
        player.col < 0 || player.col >= COLS ||
        grid[player.row][player.col] == '#')
        return;

    nodes[player.row][player.col].dist = 0;

    for (int step = 0; step < ROWS * COLS; step++)
    {
        // pick the closest cell we haven't finished yet
        int curRow = -1, curCol = -1, best = INF;
        for (int r = 0; r < ROWS; r++)
        {
            for (int c = 0; c < COLS; c++)
            {
                if (!done[r][c] && nodes[r][c].dist < best)
                {
                    best = nodes[r][c].dist;
                    curRow = r;
                    curCol = c;
                }
            }
        }

        if (curRow == -1)
            break;      // everything reachable is finished

        done[curRow][curCol] = 1;

        // try to improve the 4 neighbours
        for (int d = 0; d < 4; d++)
        {
            int nr = curRow + dRow[d];
            int nc = curCol + dCol[d];

            if (nr < 0 || nr >= ROWS || nc < 0 || nc >= COLS ||
                grid[nr][nc] == '#')
                continue;

            if (best + 1 < nodes[nr][nc].dist)
            {
                nodes[nr][nc].dist = best + 1;
                nodes[nr][nc].prevRow = curRow;
                nodes[nr][nc].prevCol = curCol;
            }
        }
    }
}

// Walk back from the target to the player and mark the cells
static void MarkHintPath(int row, int col, Player player,
                         PathNode nodes[ROWS][COLS], int path[ROWS][COLS])
{
    while (row != player.row || col != player.col)
    {
        path[row][col] = 1;

        int prevRow = nodes[row][col].prevRow;
        int prevCol = nodes[row][col].prevCol;
        if (prevRow < 0 || prevCol < 0)
            return;

        row = prevRow;
        col = prevCol;
    }

    path[player.row][player.col] = 1;
}

void UpdateHintTimer(float deltaTime)
{
    if (hintTimeRemaining <= 0.0f)
        return;

    hintTimeRemaining -= deltaTime;
    if (hintTimeRemaining <= 0.0f)
    {
        hintTimeRemaining = 0.0f;
        ClearHintPaths();
    }
}

// Main maze hint: nearest unfinished door, or the exit if all are done
void GenerateDijkstraHint(Player player, int completedDoors[])
{
    PathNode nodes[ROWS][COLS];
    int targetRow = EXIT_ROW;
    int targetCol = EXIT_COL;

    ClearHintPaths();
    RunDijkstra(maze, player, nodes);

    int nearest = INF;
    for (int i = 0; i < TOTAL_DOORS; i++)
    {
        if (completedDoors[i])
            continue;

        int dist = nodes[doors[i].row][doors[i].col].dist;
        if (dist < nearest)
        {
            nearest = dist;
            targetRow = doors[i].row;
            targetCol = doors[i].col;
        }
    }

    if (nodes[targetRow][targetCol].dist == INF)
        return;

    MarkHintPath(targetRow, targetCol, player, nodes, hintPath);
    hintTimeRemaining = HINT_DURATION;
}

// Challenge hint: path from the player to the challenge exit
void GenerateChallengeDijkstraHint(Player player, int currentDoor)
{
    ChallengeMaze *current = GetCurrentChallengeMaze(currentDoor);
    if (current == NULL)
        return;

    PathNode nodes[ROWS][COLS];

    ClearHintPaths();
    RunDijkstra(current->cells, player, nodes);

    // the 'E' cell is always at the same place
    if (nodes[EXIT_ROW][EXIT_COL].dist == INF)
        return;

    MarkHintPath(EXIT_ROW, EXIT_COL, player, nodes, challengeHintPath);
    hintTimeRemaining = HINT_DURATION;
}



//  Drawing

static void DrawPlayerDot(int cellX, int cellY, int cellSize)
{
    int centerX = cellX + cellSize / 2 - 1;
    int centerY = cellY + cellSize / 2 - 1;

    DrawCircle(centerX, centerY, 5, RED);
    DrawCircleLines(centerX, centerY, 5, WHITE);
}

// Yellow squares over the cells of the hint path
static void DrawHintPath(int path[ROWS][COLS], int originX, int originY,
                         int cellSize, int squareSize, unsigned char alpha)
{
    for (int row = 0; row < ROWS; row++)
    {
        for (int col = 0; col < COLS; col++)
        {
            if (path[row][col])
            {
                DrawRectangle(originX + col * cellSize + 3,
                              originY + row * cellSize + 3,
                              squareSize, squareSize,
                              (Color){245, 205, 55, alpha});
            }
        }
    }
}

// Heart pickup: two red circles, drawn inside one cell
static void DrawHeart(int cellX, int cellY)
{
    int centerX = cellX + CH_CELL / 2;
    int centerY = cellY + CH_CELL / 2;

    DrawCircle(centerX - 3, centerY - 2, 4, RED);
    DrawCircle(centerX + 3, centerY - 2, 4, RED);
    DrawTriangle((Vector2){centerX - 7, centerY},
                 (Vector2){centerX + 7, centerY},
                 (Vector2){centerX, centerY + 8},
                 RED);
}

void DrawMainMaze(Player player, int completedDoors[], int lives)
{
    ClearBackground(BG_COLOR);

    // header
    DrawText("MAIN MAZE", 30, 18, 28, SKYBLUE);
    DrawText("LIVES:", 480, 24, 18, WHITE);
    DrawText(TextFormat("%d", lives), 545, 24, 20, GREEN);
    DrawText(TextFormat("DOORS: %d/%d",
                        CountCompletedDoors(completedDoors), TOTAL_DOORS),
             620, 24, 16, GOLD);

    // walls and floor
    for (int row = 0; row < ROWS; row++)
    {
        for (int col = 0; col < COLS; col++)
        {
            int x = MAZE_X + col * CELL_SIZE;
            int y = MAZE_Y + row * CELL_SIZE;

            if (maze[row][col] == '#')
            {
                DrawRectangle(x, y, CELL_SIZE - 1, CELL_SIZE - 1, WALL_COLOR);
                DrawRectangleLines(x, y, CELL_SIZE - 1, CELL_SIZE - 1, WALL_EDGE);
            }
            else
            {
                DrawRectangle(x, y, CELL_SIZE - 1, CELL_SIZE - 1, FLOOR_COLOR);
            }
        }
    }

    if (hintTimeRemaining > 0.0f)
        DrawHintPath(hintPath, MAZE_X, MAZE_Y, CELL_SIZE, CELL_SIZE - 7, 220);

    // doors (gold = not done, green = done)
    for (int i = 0; i < TOTAL_DOORS; i++)
    {
        int x = MAZE_X + doors[i].col * CELL_SIZE;
        int y = MAZE_Y + doors[i].row * CELL_SIZE;
        Color doorColor = completedDoors[i] ? GREEN : GOLD;

        DrawRectangle(x + 1, y + 1, CELL_SIZE - 3, CELL_SIZE - 3,
                      (Color){100, 65, 40, 255});
        DrawRectangle(x + 2, y + 2, CELL_SIZE - 5, CELL_SIZE - 5, doorColor);
        DrawText(TextFormat("M%d", i + 1), x + 2, y + 3, 8, BLACK);
    }

    // start point
    int startX = MAZE_X + START_COL * CELL_SIZE;
    int startY = MAZE_Y + START_ROW * CELL_SIZE;
    DrawCircle(startX + CELL_SIZE / 2 - 1, startY + CELL_SIZE / 2 - 1, 5, GREEN);
    DrawText("S", startX + 4, startY + 3, 8, WHITE);

    // final exit (red until every door is done)
    int exitX = MAZE_X + EXIT_COL * CELL_SIZE;
    int exitY = MAZE_Y + EXIT_ROW * CELL_SIZE;
    Color exitColor =
        (CountCompletedDoors(completedDoors) == TOTAL_DOORS) ? GREEN : RED;

    DrawRectangle(exitX + 2, exitY + 2, CELL_SIZE - 5, CELL_SIZE - 5, exitColor);
    DrawText("E", exitX + 4, exitY + 3, 9, WHITE);

    DrawPlayerDot(MAZE_X + player.col * CELL_SIZE,
                  MAZE_Y + player.row * CELL_SIZE, CELL_SIZE);

    // controls
    DrawText("WASD / ARROW KEYS = MOVE", 100, 575, 15, WHITE);
    DrawText("H = HINT (-1 LIFE, 5 SEC)", 400, 575, 13, GOLD);
    DrawText("ESC = MENU", 755, 575, 13, LIGHTGRAY);
}

void DrawChallengeMaze(Player player, int currentDoor)
{
    ChallengeMaze *current = GetCurrentChallengeMaze(currentDoor);
    if (current == NULL)
        return;

    ClearBackground(BG_COLOR);

    // header
    DrawText("DOOR CHALLENGE", 30, 18, 28, SKYBLUE);
    DrawText(TextFormat("MANDATORY DOOR M%d", currentDoor + 1),
             315, 52, 18, GOLD);
    DrawText("WASD / ARROW KEYS = MOVE", 300, 78, 14, WHITE);
    DrawText("H = HINT (-1 LIFE)", 560, 78, 14, GOLD);

    // walls, floor and the exit
    for (int row = 0; row < MAX_CH_ROWS; row++)
    {
        for (int col = 0; col < MAX_CH_COLS; col++)
        {
            int x = CH_X + col * CH_CELL;
            int y = CH_Y + row * CH_CELL;
            char cell = current->cells[row][col];

            DrawRectangle(x, y, CH_CELL - 2, CH_CELL - 2,
                          (cell == '#') ? WALL_COLOR : FLOOR_COLOR);

            if (cell == 'E')
            {
                DrawRectangle(x + 3, y + 3, CH_CELL - 6, CH_CELL - 6, GREEN);
                DrawText("E", x + 4, y + 3, 9, WHITE);
            }
        }
    }

    if (hintTimeRemaining > 0.0f)
        DrawHintPath(challengeHintPath, CH_X, CH_Y, CH_CELL, CH_CELL - 6, 230);

    if (hearts[currentDoor].available)
        DrawHeart(CH_X + hearts[currentDoor].col * CH_CELL,
                  CH_Y + hearts[currentDoor].row * CH_CELL);

    DrawText("S", CH_X + START_COL * CH_CELL + 4,
             CH_Y + START_ROW * CH_CELL + 3, 9, GREEN);

    DrawPlayerDot(CH_X + player.col * CH_CELL,
                  CH_Y + player.row * CH_CELL, CH_CELL);
}
