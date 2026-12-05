#include "raylib.h"
#include "stack.h"
#include <stdio.h>
#include <math.h>

#define GRID_SIZE 6
#define CELL_SIZE 80
#define MAZE_X 60
#define MAZE_Y 110

// Cell states
#define UNVISITED 0
#define VISITED   1
#define POPPED    2

// Wall bitmasks
#define WALL_TOP    1
#define WALL_RIGHT  2
#define WALL_BOTTOM 4
#define WALL_LEFT   8

// Game state
int walls[GRID_SIZE][GRID_SIZE];
int state[GRID_SIZE][GRID_SIZE];
Stack pathStack;

Point startCell = {0, 0}; // A (bottom-left)
Point exitCell  = {5, 5}; // B (top-right)

bool isSolved = false;
bool autoPlay = true;
float stepTimer = 0.0f;
float stepDelay = 0.45f;

int totalMoves = 0;
int deadEnds = 0;
char statusBanner[64] = "PUSH A (0,0): Start";
bool lastActionWasPop = false;

// Smooth spider animation coordinates
float spiderDrawX, spiderDrawY;

// Convert grid (r, c) to screen center coordinates (r=0 is bottom row)
Vector2 GetCellCenter(int r, int c) {
    float x = MAZE_X + c * CELL_SIZE + CELL_SIZE / 2.0f;
    float y = MAZE_Y + (GRID_SIZE - 1 - r) * CELL_SIZE + CELL_SIZE / 2.0f;
    return (Vector2){x, y};
}

// Helper to place a wall between two adjacent cells
void AddWall(int r, int c, int dir) {
    walls[r][c] |= dir;
    if (dir == WALL_TOP && r + 1 < GRID_SIZE)    walls[r + 1][c] |= WALL_BOTTOM;
    if (dir == WALL_BOTTOM && r - 1 >= 0)        walls[r - 1][c] |= WALL_TOP;
    if (dir == WALL_RIGHT && c + 1 < GRID_SIZE)  walls[r][c + 1] |= WALL_LEFT;
    if (dir == WALL_LEFT && c - 1 >= 0)          walls[r][c - 1] |= WALL_RIGHT;
}

// Initialize maze layout matching the assignment mockup
void InitMaze(void) {
    for (int r = 0; r < GRID_SIZE; r++) {
        for (int c = 0; c < GRID_SIZE; c++) {
            walls[r][c] = 0;
            state[r][c] = UNVISITED;
            if (r == 0) walls[r][c] |= WALL_BOTTOM;
            if (r == GRID_SIZE - 1) walls[r][c] |= WALL_TOP;
            if (c == 0) walls[r][c] |= WALL_LEFT;
            if (c == GRID_SIZE - 1) walls[r][c] |= WALL_RIGHT;
        }
    }

    // Internal walls designed to match the visual layout & create dead ends
    AddWall(0, 0, WALL_RIGHT);
    AddWall(1, 0, WALL_RIGHT);
    AddWall(1, 1, WALL_BOTTOM);
    AddWall(1, 2, WALL_BOTTOM);
    AddWall(1, 2, WALL_RIGHT);
    AddWall(2, 2, WALL_RIGHT);
    AddWall(2, 2, WALL_TOP);
    AddWall(2, 1, WALL_TOP);
    AddWall(3, 1, WALL_TOP);
    AddWall(3, 2, WALL_TOP);
    AddWall(3, 1, WALL_RIGHT);

    AddWall(0, 3, WALL_RIGHT);
    AddWall(1, 3, WALL_RIGHT);
    AddWall(2, 3, WALL_RIGHT);
    AddWall(1, 4, WALL_TOP);

    AddWall(4, 3, WALL_RIGHT);
    AddWall(5, 3, WALL_RIGHT);
    AddWall(4, 5, WALL_TOP);
    AddWall(3, 5, WALL_TOP);

    // Reset stack and game variables
    initStack(&pathStack);
    push(&pathStack, startCell);
    state[startCell.r][startCell.c] = VISITED;

    isSolved = false;
    totalMoves = 0;
    deadEnds = 0;
    lastActionWasPop = false;
    snprintf(statusBanner, sizeof(statusBanner), "PUSH A (0,0): Start");

    Vector2 startPos = GetCellCenter(startCell.r, startCell.c);
    spiderDrawX = startPos.x;
    spiderDrawY = startPos.y;
}

// Perform one step of DFS + Backtracking
void StepDFS(void) {
    if (isSolved || isEmpty(&pathStack)) return;

    Point curr = peek(&pathStack);

    // Check if exit reached
    if (curr.r == exitCell.r && curr.c == exitCell.c) {
        isSolved = true;
        lastActionWasPop = false;
        snprintf(statusBanner, sizeof(statusBanner), "SUCCESS! Spider is Free!");
        return;
    }

    // Directions: Up, Right, Down, Left (prioritizes exploring into dead ends first like mockup)
    int dr[4] = {1, 0, -1, 0};
    int dc[4] = {0, 1, 0, -1};
    int wallMask[4] = {WALL_TOP, WALL_RIGHT, WALL_BOTTOM, WALL_LEFT};

    for (int i = 0; i < 4; i++) {
        if (!(walls[curr.r][curr.c] & wallMask[i])) {
            int nr = curr.r + dr[i];
            int nc = curr.c + dc[i];
            if (nr >= 0 && nr < GRID_SIZE && nc >= 0 && nc < GRID_SIZE) {
                if (state[nr][nc] == UNVISITED) {
                    Point next = {nr, nc};
                    push(&pathStack, next);
                    state[nr][nc] = VISITED;
                    totalMoves++;
                    lastActionWasPop = false;
                    snprintf(statusBanner, sizeof(statusBanner), "PUSH (%d,%d): moving", nr, nc);

                    if (nr == exitCell.r && nc == exitCell.c) {
                        isSolved = true;
                        snprintf(statusBanner, sizeof(statusBanner), "SUCCESS! Spider is Free!");
                    }
                    return;
                }
            }
        }
    }

    // Dead end: no unvisited neighbors -> POP cell
    Point popped;
    pop(&pathStack, &popped);
    state[popped.r][popped.c] = POPPED;
    deadEnds++;
    totalMoves++;
    lastActionWasPop = true;
    snprintf(statusBanner, sizeof(statusBanner), "POP (%d,%d): dead end", popped.r, popped.c);
}

// Draw cute cartoon spider
void DrawSpider(float x, float y) {
    // 8 legs
    for (int side = -1; side <= 1; side += 2) {
        for (int i = -1; i <= 1; i++) {
            float startX = x + side * 10;
            float startY = y + i * 5;
            float midX   = x + side * 22;
            float midY   = y + i * 10 - 6;
            float endX   = x + side * 26;
            float endY   = y + i * 12 + 4;
            DrawLineEx((Vector2){startX, startY}, (Vector2){midX, midY}, 3.0f, (Color){25, 28, 45, 255});
            DrawLineEx((Vector2){midX, midY}, (Vector2){endX, endY}, 3.0f, (Color){25, 28, 45, 255});
        }
    }
    // Body & head
    DrawCircle((int)x, (int)y + 2, 13, (Color){25, 28, 45, 255});
    DrawCircle((int)x, (int)y - 10, 9, (Color){25, 28, 45, 255});
    // Eyes
    DrawCircle((int)x - 3, (int)y - 11, 2.5f, WHITE);
    DrawCircle((int)x + 3, (int)y - 11, 2.5f, WHITE);
    DrawCircle((int)x - 3, (int)y - 11, 1.2f, BLACK);
    DrawCircle((int)x + 3, (int)y - 11, 1.2f, BLACK);
}

// Draw dashed line between two points
void DrawDashedLine(Vector2 p1, Vector2 p2, float thick, Color color) {
    float dist = hypotf(p2.x - p1.x, p2.y - p1.y);
    int segments = (int)(dist / 12.0f);
    if (segments < 1) segments = 1;
    for (int i = 0; i < segments; i += 2) {
        float t1 = (float)i / segments;
        float t2 = (float)(i + 1) / segments;
        if (t2 > 1.0f) t2 = 1.0f;
        Vector2 a = {p1.x + (p2.x - p1.x) * t1, p1.y + (p2.y - p1.y) * t1};
        Vector2 b = {p1.x + (p2.x - p1.x) * t2, p1.y + (p2.y - p1.y) * t2};
        DrawLineEx(a, b, thick, color);
    }
}

int main(void) {
    const int screenWidth = 920;
    const int screenHeight = 660;

    InitWindow(screenWidth, screenHeight, "Freedox (Free the Spider) - Stack DFS & Backtracking");
    SetTargetFPS(60);

    InitMaze();

    // UI Button Rectangles
    Rectangle btnReset = {60, 32, 130, 38};
    Rectangle btnMode  = {720, 32, 140, 38};
    Rectangle btnPush  = {605, 545, 115, 42};
    Rectangle btnPop   = {735, 545, 115, 42};

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        Vector2 mouse = GetMousePosition();

        // Handle UI clicks
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            if (CheckCollisionPointRec(mouse, btnReset)) {
                InitMaze();
            } else if (CheckCollisionPointRec(mouse, btnMode)) {
                autoPlay = !autoPlay;
            } else if (!autoPlay && !isSolved) {
                if (CheckCollisionPointRec(mouse, btnPush) || CheckCollisionPointRec(mouse, btnPop)) {
                    StepDFS();
                }
            }
        }

        // Keyboard shortcuts
        if (IsKeyPressed(KEY_R)) InitMaze();
        if (IsKeyPressed(KEY_P)) autoPlay = !autoPlay;
        if (IsKeyPressed(KEY_SPACE) && !isSolved) StepDFS();

        // Automatic animation timer
        if (autoPlay && !isSolved) {
            stepTimer += dt;
            if (stepTimer >= stepDelay) {
                stepTimer = 0.0f;
                StepDFS();
            }
        }

        // Smoothly interpolate spider toward top of stack
        if (!isEmpty(&pathStack)) {
            Point top = peek(&pathStack);
            Vector2 target = GetCellCenter(top.r, top.c);
            spiderDrawX += (target.x - spiderDrawX) * 12.0f * dt;
            spiderDrawY += (target.y - spiderDrawY) * 12.0f * dt;
        }

        // ---------------- DRAWING ----------------
        BeginDrawing();
        ClearBackground((Color){126, 232, 168, 255}); // Mint outer frame

        // Outer dark border
        DrawRectangleRoundedLines((Rectangle){15, 15, screenWidth - 30, screenHeight - 30}, 0.04f, 12, 4, (Color){25, 35, 55, 255});

        // Header Title Banner ("FREEDOX")
        Rectangle titleBox = {240, 22, 440, 56};
        DrawRectangleRounded(titleBox, 0.35f, 12, (Color){245, 108, 18, 255});
        DrawRectangleRoundedLines(titleBox, 0.35f, 12, 4, (Color){25, 35, 55, 255});
        DrawText("FREEDOX", 385, 35, 32, WHITE);

        // Reset & Auto/Manual Buttons
        DrawRectangleRounded(btnReset, 0.4f, 10, WHITE);
        DrawRectangleRoundedLines(btnReset, 0.4f, 10, 3, (Color){25, 35, 55, 255});
        DrawText("RESET [R]", 80, 43, 16, (Color){25, 35, 55, 255});

        DrawRectangleRounded(btnMode, 0.4f, 10, autoPlay ? (Color){255, 214, 51, 255} : WHITE);
        DrawRectangleRoundedLines(btnMode, 0.4f, 10, 3, (Color){25, 35, 55, 255});
        DrawText(autoPlay ? "AUTO: ON" : "MANUAL STEP", 740, 43, 15, (Color){25, 35, 55, 255});

        // Maze Wooden Frame
        Rectangle mazeFrame = {MAZE_X - 14, MAZE_Y - 14, GRID_SIZE * CELL_SIZE + 28, GRID_SIZE * CELL_SIZE + 28};
        DrawRectangleRounded(mazeFrame, 0.04f, 10, (Color){145, 85, 28, 255});
        DrawRectangleRoundedLines(mazeFrame, 0.04f, 10, 4, (Color){25, 35, 55, 255});

        // Maze Floor
        DrawRectangle(MAZE_X, MAZE_Y, GRID_SIZE * CELL_SIZE, GRID_SIZE * CELL_SIZE, (Color){252, 240, 198, 255});

        // Draw Grid Cells & Popped Dead Ends
        for (int r = 0; r < GRID_SIZE; r++) {
            for (int c = 0; c < GRID_SIZE; c++) {
                int cx = MAZE_X + c * CELL_SIZE;
                int cy = MAZE_Y + (GRID_SIZE - 1 - r) * CELL_SIZE;

                // Subtle grid lines
                DrawRectangleLines(cx, cy, CELL_SIZE, CELL_SIZE, (Color){230, 215, 170, 255});

                // Red/Pink highlight + X for POPPED dead-end cells
                if (state[r][c] == POPPED) {
                    DrawRectangle(cx + 6, cy + 6, CELL_SIZE - 12, CELL_SIZE - 12, (Color){250, 195, 200, 255});
                    Vector2 center = GetCellCenter(r, c);
                    DrawLineEx((Vector2){center.x - 14, center.y - 18}, (Vector2){center.x + 14, center.y + 8}, 5.0f, (Color){235, 64, 64, 255});
                    DrawLineEx((Vector2){center.x + 14, center.y - 18}, (Vector2){center.x - 14, center.y + 8}, 5.0f, (Color){235, 64, 64, 255});
                    DrawText("POPPED", cx + 16, cy + CELL_SIZE - 20, 12, (Color){215, 50, 50, 255});
                }
            }
        }

        // Draw Current Stack Path (Orange dashed line; solid green when solved)
        for (int i = 0; i < pathStack.top; i++) {
            Vector2 p1 = GetCellCenter(pathStack.items[i].r, pathStack.items[i].c);
            Vector2 p2 = GetCellCenter(pathStack.items[i + 1].r, pathStack.items[i + 1].c);
            if (isSolved) {
                DrawLineEx(p1, p2, 6.0f, (Color){40, 185, 95, 255});
            } else {
                DrawDashedLine(p1, p2, 5.0f, (Color){245, 115, 25, 255});
            }
        }

        // Draw Maze Walls
        Color wallColor = (Color){115, 48, 18, 255};
        float wallThick = 7.0f;
        for (int r = 0; r < GRID_SIZE; r++) {
            for (int c = 0; c < GRID_SIZE; c++) {
                float x1 = MAZE_X + c * CELL_SIZE;
                float y1 = MAZE_Y + (GRID_SIZE - 1 - r) * CELL_SIZE;
                float x2 = x1 + CELL_SIZE;
                float y2 = y1 + CELL_SIZE;

                if (walls[r][c] & WALL_TOP)    DrawLineEx((Vector2){x1, y1}, (Vector2){x2, y1}, wallThick, wallColor);
                if (walls[r][c] & WALL_BOTTOM) DrawLineEx((Vector2){x1, y2}, (Vector2){x2, y2}, wallThick, wallColor);
                if (walls[r][c] & WALL_LEFT)   DrawLineEx((Vector2){x1, y1}, (Vector2){x1, y2}, wallThick, wallColor);
                if (walls[r][c] & WALL_RIGHT)  DrawLineEx((Vector2){x2, y1}, (Vector2){x2, y2}, wallThick, wallColor);
            }
        }

        // Draw Start Marker 'A'
        Vector2 posA = GetCellCenter(startCell.r, startCell.c);
        DrawCircleV(posA, 18, (Color){230, 65, 65, 255});
        DrawCircleLines((int)posA.x, (int)posA.y, 18, (Color){25, 35, 55, 255});
        DrawText("A", (int)posA.x - 6, (int)posA.y - 9, 20, WHITE);

        // Draw Exit Marker 'B'
        Vector2 posB = GetCellCenter(exitCell.r, exitCell.c);
        DrawCircleV(posB, 19, (Color){38, 185, 95, 255});
        DrawCircleLines((int)posB.x, (int)posB.y, 19, (Color){25, 35, 55, 255});
        DrawText("B", (int)posB.x - 6, (int)posB.y - 9, 20, WHITE);

        // Draw Animated Spider
        DrawSpider(spiderDrawX, spiderDrawY);

        // ---------------- RIGHT SIDE PANEL (STACK) ----------------
        Rectangle panel = {585, 110, 285, 495};
        DrawRectangleRounded(panel, 0.06f, 10, (Color){252, 245, 230, 255});
        DrawRectangleRoundedLines(panel, 0.06f, 10, 4, (Color){25, 35, 55, 255});

        // Stack Header
        Rectangle stackHeader = {605, 95, 245, 34};
        DrawRectangleRounded(stackHeader, 0.4f, 10, (Color){245, 108, 18, 255});
        DrawRectangleRoundedLines(stackHeader, 0.4f, 10, 3, (Color){25, 35, 55, 255});
        DrawText("STACK", 695, 103, 20, WHITE);

        // Live Operation Status Pill (PUSH / POP notification)
        Rectangle statusPill = {605, 142, 245, 30};
        Color pillColor = isSolved ? (Color){38, 175, 90, 255}
                        : (lastActionWasPop ? (Color){215, 45, 55, 255} : (Color){45, 130, 215, 255});
        DrawRectangleRounded(statusPill, 0.5f, 10, pillColor);
        DrawText(statusBanner, 620, 149, 15, WHITE);

        // Render Stack Items from bottom to top
        int maxVisible = 8;
        int startIdx = (pathStack.top >= maxVisible) ? (pathStack.top - maxVisible + 1) : 0;
        int slot = 0;

        for (int i = startIdx; i <= pathStack.top; i++) {
            float itemY = 485 - slot * 40;
            Rectangle itemBox = {615, itemY, 185, 34};
            bool isTop = (i == pathStack.top);

            Color boxColor = isTop ? (Color){255, 212, 38, 255} : (Color){215, 165, 105, 255};
            DrawRectangleRounded(itemBox, 0.25f, 8, boxColor);
            DrawRectangleRoundedLines(itemBox, 0.25f, 8, 2, (Color){60, 40, 25, 255});

            char label[32];
            if (i == 0) {
                snprintf(label, sizeof(label), "A (%d,%d)", pathStack.items[i].r, pathStack.items[i].c);
            } else {
                snprintf(label, sizeof(label), "(%d,%d)", pathStack.items[i].r, pathStack.items[i].c);
            }
            DrawText(label, 680, (int)itemY + 9, 16, (Color){35, 25, 20, 255});

            if (isTop) {
                DrawText("TOP", 810, (int)itemY + 10, 14, (Color){225, 65, 65, 255});
            }
            slot++;
        }

        // PUSH & POP Interactive Buttons
        DrawRectangleRounded(btnPush, 0.35f, 10, (Color){38, 185, 95, 255});
        DrawRectangleRoundedLines(btnPush, 0.35f, 10, 3, (Color){25, 35, 55, 255});
        DrawText("PUSH", 638, 557, 18, WHITE);

        DrawRectangleRounded(btnPop, 0.35f, 10, (Color){230, 65, 75, 255});
        DrawRectangleRoundedLines(btnPop, 0.35f, 10, 3, (Color){25, 35, 55, 255});
        DrawText("POP", 774, 557, 18, WHITE);

        // ---------------- END SUMMARY OVERLAY ----------------
        if (isSolved) {
            DrawRectangle(MAZE_X + 20, MAZE_Y + 145, 440, 185, (Color){25, 35, 55, 235});
            DrawRectangleLines(MAZE_X + 20, MAZE_Y + 145, 440, 185, (Color){255, 212, 38, 255});

            DrawText("SPIDER IS FREE!", MAZE_X + 125, MAZE_Y + 162, 24, (Color){126, 232, 168, 255});

            char stats[128];
            snprintf(stats, sizeof(stats), "Total Moves: %d   |   Dead Ends Popped: %d", totalMoves, deadEnds);
            DrawText(stats, MAZE_X + 55, MAZE_Y + 202, 16, WHITE);

            snprintf(stats, sizeof(stats), "Final Path Length (Stack Size): %d cells", pathStack.top + 1);
            DrawText(stats, MAZE_X + 75, MAZE_Y + 230, 16, (Color){255, 212, 38, 255});

            DrawText("Press [R] or click RESET to play again", MAZE_X + 95, MAZE_Y + 285, 15, LIGHTGRAY);
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}