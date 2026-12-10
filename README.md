# AlgorithmicEscapeRoom
Algorithmic Escape Room - Updated Project

Maze Generation
1. The Main Maze is generated using Randomized Prim's Algorithm.
2. All five Challenge Mazes are also generated using the same reusable Prim's Algorithm function.
3. The five Challenge Mazes are generated once when a new game starts. Their layouts remain unchanged while that game session is running.
4. Starting a new game or restarting after Game Over/Victory generates a fresh set of mazes.
5. Each maze is 33x33. The player starts at (1,1), and the exit is at (31,31).
6. The maze generator creates connected paths, so every exit is reachable.
7. The exit is always a dead end, so no door can end up trapped behind it.

Game Rules
- All five doors are mandatory.
- Each Challenge Maze has a 30-second time limit.
- The player starts with 3 lives (maximum 5).
- Press H to display a Dijkstra shortest-path hint for five seconds.
- Every hint costs one life. At 0 lives no more hints can be used, but the game goes on.
- Collecting a heart gives a life back, so hints work again.
- If a challenge timer expires, one life is lost; the game ends when lives reach 0 or below.

Score
- Finishing a challenge maze: +100
- Time bonus: +5 for every second left on the challenge timer
- Collecting a heart: +50

Extra Life Hearts
- Challenge Mazes 2, 4 and 5 each hide one heart on a random path cell.
- Collecting a heart gives +1 life (only while lives are below 5).

Final Escape
- After all five challenges are completed, a 60-second timer starts.
- Reach the exit (31,31) before it runs out. A warning shows at 10 seconds left.
- ESC does not open the menu during the Final Escape.

Time Rewinder
- On the Game Over screen, once per game, the player can use TIME REWINDER.
- It halves the score, gives 1 life and returns to the main maze.

Controls
- WASD / Arrow Keys: Move
- H: Show Dijkstra hint
- ESC: Return to menu (main maze only, before the Final Escape starts)

Code Structure
- project.c : main loop, game state, menu / game over / victory screens
- maze.c    : Prim's generation, door and heart placement, Dijkstra hints, maze drawing
- player.c  : keyboard movement for the main maze and challenge mazes
- game.c    : button, door counting and reset helpers
- score.c   : score rules
- game.h / mazes.h / score.h : constants, structs and declarations

Open AlgorithmicEscapeRoom.cbp in Code::Blocks. The project keeps the existing raylib linker configuration.
