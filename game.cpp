// Rush Hour
// Areeb Abid (260201015), Ch Muhammad Nabeel Sadiq (260201074)

#include "util.h"
#include <iostream>
#include <cstdlib>
#include <string>
#include <cmath>
#include <fstream>
#include <algorithm>

using namespace std;

const int ROWS = 20, COLS = 20, CELL = 40;
const int BOARD_X = 20, BOARD_Y = 20;
const int VIEW_W = 1020, VIEW_H = 840;
const int NUM_BLOCKED = ROWS * COLS * 28 / 100;
const int TREE_CHANCE = 40;

int board[ROWS][COLS]; // 0 road, 1 building, 2 tree
int taxiRow = 0, taxiCol = 0;
int score = 0, drops = 0, ticks = 0;
int screen = 0; // 0 menu, 1 scores, 2 taxi, 3 name, 4 game, 5 over
string playerName = "";
bool isYellowTaxi = true;
string topNames[5];
int topScores[5];
int topCount = 0;
bool hasPassenger = false;
int destRow = -1, destCol = -1;
const int NUM_PASS = 4;
int passRow[NUM_PASS], passCol[NUM_PASS];
bool passAlive[NUM_PASS];

int numCars = 0;
int *carRow = nullptr, *carCol = nullptr, *carDir = nullptr;
const int DIR_ROW[4] = {-1, 0, 1, 0};
const int DIR_COL[4] = {0, -1, 0, 1};

bool isPassenger(int r, int c, int count = NUM_PASS);

// Returns the x pixel of the left edge of column c.
int colToX(int c)
{
    return BOARD_X + c * CELL;
}

// Returns the y pixel of the bottom edge of row r.
// Row 0 is at the top, but OpenGL's y starts at the bottom, so it is flipped.
int rowToY(int r)
{
    return BOARD_Y + (ROWS - 1 - r) * CELL;
}

// True if (r, c) is inside the board and is road (value 0).
bool isRoad(int r, int c)
{
    return r >= 0 && r < ROWS && c >= 0 && c < COLS && board[r][c] == 0;
}

// True if (r, c) is inside the board and is a tree (value 2).
bool isTree(int r, int c)
{
    return r >= 0 && r < ROWS && c >= 0 && c < COLS && board[r][c] == 2;
}

// Builds a random map (0 = road, 1 = building, 2 = tree):
//   1. randomly varies the sizes of a 3x3 grid of building blocks,
//   2. places the blocks with 2-cell wide roads between them,
//   3. adds short buildings along the four edges,
//   4. opens random cells next to roads until only NUM_BLOCKED are blocked,
//   5. turns some of the blocked cells into trees.
void generateBoard()
{
    int height[3] = {3, 4, 3};  // heights of the 3 rows of blocks
    int width[3] = {3, 4, 3};   // widths of the 3 columns of blocks
    for (int k = 0; k < 2; k++) // shuffle the sizes twice
    {
        int a = rand() % 3, b = rand() % 3; // pick two blocks
        if (height[a] < 5 && height[b] > 2) // keep sizes between 2 and 5
        {
            height[a]++; // one gets taller
            height[b]--; // the other gets shorter, total stays the same
        }
        a = rand() % 3;
        b = rand() % 3;
        if (width[a] < 5 && width[b] > 2) // same idea for widths
        {
            width[a]++;
            width[b]--;
        }
    }

    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            board[r][c] = 0; // turn it into road

    int blocked = 0; // counts non-road cells
    int top = 3;     // first block starts at row 3
    for (int i = 0; i < 3; i++)
    {
        int left = 3; // first block starts at column 3
        for (int j = 0; j < 3; j++)
        {
            for (int r = top; r < top + height[i]; r++)
            {
                for (int c = left; c < left + width[j]; c++)
                {
                    board[r][c] = 1; // place a building
                    blocked++;
                }
            }
            left += width[j] + 2; // skip the block plus a 2-cell road
        }
        top += height[i] + 2; // move down past the block and road
    }

    for (int side = 0; side < 4; side++) // 0 top, 1 bottom, 2 left, 3 right
    {
        int pos = 2; // position along that edge
        while (pos < COLS - 2)
        {
            int length = 1 + rand() % 3; // building strip of 1 to 3 cells
            for (int k = 0; k < length && pos < COLS - 2; k++, pos++)
            {
                int r = (side == 0) ? 0 : (side == 1) ? ROWS - 1
                                                      : pos;
                int c = (side == 2) ? 0 : (side == 3) ? COLS - 1
                                                      : pos;
                board[r][c] = 1; // place a building
                blocked++;
            }
            pos += 2 + rand() % 2; // gap of 2 or 3 cells
        }
    }

    while (blocked > NUM_BLOCKED) // open cells until the target is reached
    {
        int r = 1 + rand() % (ROWS - 2); // random cell, not on the edge
        int c = 1 + rand() % (COLS - 2);
        bool opensUp = false;                   // will it join an existing road?
        for (int dr = -1; dr <= 1; dr += 2)     // check above and below
            for (int dc = -1; dc <= 1; dc += 2) // check left and right
                if (isRoad(r + dr, c) && isRoad(r, c + dc) && isRoad(r + dr, c + dc))
                    opensUp = true; // it would connect to the road network

        if (board[r][c] != 0 && opensUp) // only open blocked, connected cells
        {
            board[r][c] = 0; // turn it into road
            blocked--;       // one fewer blocked cell
        }
    }

    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (board[r][c] != 0 && rand() % 100 < TREE_CHANCE) // random blocked cells
                board[r][c] = 2;                                // become trees
}

// Grows a dynamic int array by one: makes a bigger array, copies the old values,
// deletes the old array and points arr to the new one.
void growArray(int *&arr, int size)
{
    int *bigger = new int[size + 1]; // new array with one extra slot
    for (int i = 0; i < size; i++)
        bigger[i] = arr[i]; // copy old values
    delete[] arr;           // free the old memory
    arr = bigger;           // point to the new array
}

// True if any of the first 'count' cars is at (r, c).
bool isCar(int r, int c, int count)
{
    for (int i = 0; i < count; i++) // check each car
    {
        if (carRow[i] == r && carCol[i] == c)
        {
            return true;
        }
    }
    return false; // no car on this cell
}

// True if any of the first 'count' passengers is still waiting at (r, c).
bool isPassenger(int r, int c, int count)
{
    for (int i = 0; i < count; i++) // check each passenger slot
    {
        if (passAlive[i] && passRow[i] == r && passCol[i] == c)
        {
            return true;
        }
    }
    return false; // nobody waiting here
}

void pickFreeRoad(int &r, int &c)
{
    do
    {
        r = rand() % ROWS;
        c = rand() % COLS;
    } while (!isRoad(r, c) || (r == 0 && c == 0) || isCar(r, c, numCars));
}

void addCar()
{
    int r, c;
    pickFreeRoad(r, c);
    growArray(carRow, numCars);
    growArray(carCol, numCars);
    growArray(carDir, numCars);
    carRow[numCars] = r;
    carCol[numCars] = c;
    carDir[numCars] = rand() % 4;
    numCars++;
}

// cars jump one cell at a time for now (TODO: smooth movement)
void moveCars()
{
    for (int i = 0; i < numCars; i++)
    {
        int r = carRow[i] + DIR_ROW[carDir[i]];
        int c = carCol[i] + DIR_COL[carDir[i]];
        if (r == taxiRow && c == taxiCol)
        {
            score -= 2;
            carDir[i] = (carDir[i] + 2) % 4;
        }
        else if (isRoad(r, c) && !isPassenger(r, c))
        {
            carRow[i] = r;
            carCol[i] = c;
        }
        else
            carDir[i] = rand() % 4;
    }
}

// Reads up to 5 "name score" pairs from highscores.txt.
// If the file does not exist, the list stays empty.
void loadScores()
{
    topCount = 0;                                                            // start with an empty list
    ifstream fin("highscores.txt");                                          // open the score file
    while (topCount < 5 && fin >> topNames[topCount] >> topScores[topCount]) // read until 5 entries or end of file
    {
        topCount++; // one more entry read
    }
    fin.close(); // close the file
}

// Adds the current score to the list if there is room or it beats the 5th place,
// sorts the list from highest to lowest, and writes it back to the file.
void saveScore()
{
    string name = playerName == "" ? "Player" : playerName; // default name if left blank

    if (topCount < 5) // list still has space
    {
        topNames[topCount] = name;
        topScores[topCount] = score;
        topCount++;
    }
    else if (score > topScores[4]) // list full: replace last place if beaten
    {
        topNames[4] = name;
        topScores[4] = score;
    }

    for (int i = 0; i < topCount; i++) // go through the list
    {
        for (int j = i + 1; j < topCount; j++) // compare with the entries after it
        {
            if (topScores[j] > topScores[i]) // bigger score should be higher
            {
                swap(topScores[i], topScores[j]); // swap the scores
                swap(topNames[i], topNames[j]);   // keep names matched to scores
            }
        }
    }

    ofstream fout("highscores.txt");   // overwrite the file
    for (int i = 0; i < topCount; i++) // go through the list
    {
        fout << topNames[i] << " " << topScores[i] << "\n";
    }
    fout.close(); // save and close
}

void startNewGame()
{
    generateBoard();
    score = drops = ticks = 0;
    taxiRow = taxiCol = 0;
    hasPassenger = false;
    numCars = 0; // FIXME: leaks the old arrays
    for (int i = 0; i < NUM_PASS; i++)
    {
        pickFreeRoad(passRow[i], passCol[i]);
        passAlive[i] = true;
    }
    for (int i = 0; i < 4; i++)
        addCar();
}

void Timer(int unused)
{
    if (screen == 4)
    {
        if (++ticks % 4 == 0)
            moveCars();
        if (ticks >= 1800)
        {
            saveScore();
            screen = 5;
        }
    }
    glutPostRedisplay();
    glutTimerFunc(100, Timer, 0);
}

void drawGame()
{
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            DrawSquare(colToX(c), rowToY(r), CELL - 1,
                       colors[board[r][c] == 0 ? GRAY : board[r][c] == 1 ? BLUE : DARK_GREEN]);
    if (hasPassenger)
        DrawSquare(colToX(destCol), rowToY(destRow), CELL - 1, colors[LIME_GREEN]);
    for (int i = 0; i < NUM_PASS; i++)
        if (passAlive[i])
            DrawSquare(colToX(passCol[i]) + 10, rowToY(passRow[i]) + 10, CELL - 20, colors[RED]);
    for (int i = 0; i < numCars; i++)
        DrawSquare(colToX(carCol[i]) + 6, rowToY(carRow[i]) + 6, CELL - 12, colors[ORANGE]);
    DrawSquare(colToX(taxiCol) + 4, rowToY(taxiRow) + 4, CELL - 8, colors[YELLOW]);
    DrawString(840, 760, "Score: " + to_string(score), colors[GREEN]);
    DrawString(840, 720, "Drops: " + to_string(drops), colors[WHITE]);
}

void GameDisplay()
{
    glClear(GL_COLOR_BUFFER_BIT);
    if (screen == 0) // main menu
    {
        DrawString(380, 550, "RUSH HOUR", colors[YELLOW]);
        DrawString(350, 480, "1. Start Game", colors[WHITE]);
        DrawString(350, 430, "2. Leaderboard", colors[WHITE]);
        DrawString(350, 380, "ESC. Exit", colors[WHITE]);
    }
    else if (screen == 1) // leaderboard
    {
        DrawString(380, 620, "TOP 5 SCORES", colors[YELLOW]);
        for (int i = 0; i < topCount; i++)
        {
            DrawString(360, 550 - i * 40,
                       to_string(i + 1) + ". " + topNames[i] + " - " + to_string(topScores[i]),
                       colors[WHITE]);
        }
        DrawString(350, 300, "Press B for Menu", colors[CYAN]);
    }
    else if (screen == 2) // taxi choice
    {
        DrawString(360, 550, "CHOOSE TAXI", colors[YELLOW]);
        DrawString(360, 490, "1. Yellow (Faster)", colors[YELLOW]);
        DrawString(360, 440, "2. Red", colors[RED]);
        DrawString(360, 390, "3. Random", colors[CYAN]);
    }
    else if (screen == 3) // name entry
    {
        DrawString(360, 550, "ENTER NAME: " + playerName + "_", colors[WHITE]);
        DrawString(360, 480, "Press ENTER to start", colors[CYAN]);
    }
    else if (screen == 4)
        drawGame();
    else
    {
        DrawString(380, 550, score >= 100 ? "YOU WIN!" : "GAME OVER", colors[YELLOW]);
        DrawString(380, 490, "Score: " + to_string(score), colors[WHITE]);
        DrawString(380, 430, "Press M for Menu", colors[CYAN]);
    }
    glutSwapBuffers();
}

void NonPrintableKeys(int key, int x, int y)
{
    if (screen != 4)
        return;
    int r = taxiRow, c = taxiCol;
    if (key == GLUT_KEY_UP) r--;
    if (key == GLUT_KEY_DOWN) r++;
    if (key == GLUT_KEY_LEFT) c--;
    if (key == GLUT_KEY_RIGHT) c++;
    if (isCar(r, c, numCars))
        score -= 2; // TODO: different penalty per taxi colour
    else if (isRoad(r, c))
    {
        taxiRow = r;
        taxiCol = c;
    }
    glutPostRedisplay();
}

void PrintableKeys(unsigned char key, int x, int y)
{
    if (key == 27)
        exit(0);
    if (screen == 0) // main menu
    {
        if (key == '1')
        {
            screen = 2;
        }
        if (key == '2')
        {
            loadScores(); // refresh before showing
            screen = 1;
        }
    }
    else if (screen == 1 && (key == 'b' || key == 'B')) // leaderboard: back to menu
    {
        screen = 0;
    }
    else if (screen == 2) // taxi selection
    {
        if (key == '1')
        {
            isYellowTaxi = true;
            screen = 3;
        }
        if (key == '2')
        {
            isYellowTaxi = false;
            screen = 3;
        }
        if (key == '3')
        {
            isYellowTaxi = (rand() % 2 == 0); // random: 50/50
            screen = 3;
        }
    }
    else if (screen == 3) // name entry
    {
        if (key == 13) // Enter key
        {
            startNewGame(); // set up and play
            screen = 4;
        }
        else if (key == 8 && !playerName.empty()) // Backspace
        {
            playerName.pop_back(); // delete last letter
        }
        else if (key >= 32 && key <= 126 && playerName.size() < 10) // normal character, max 10
        {
            playerName += key; // add it to the name
        }
    }
    else if (screen == 5 && key == 'm')
        screen = 0;
    else if (screen == 4 && key == ' ' && !hasPassenger)
    {
        for (int i = 0; i < NUM_PASS; i++)
            if (passAlive[i] && abs(passRow[i] - taxiRow) + abs(passCol[i] - taxiCol) <= 1)
            {
                passAlive[i] = false;
                hasPassenger = true;
                pickFreeRoad(destRow, destCol);
                break;
            }
    }
    else if (screen == 4 && key == ' ' && taxiRow == destRow && taxiCol == destCol)
    {
        hasPassenger = false;
        score += 10;
        drops++;
        if (drops % 2 == 0)
            addCar();
        for (int i = 0; i < NUM_PASS; i++)
            if (!passAlive[i])
            {
                pickFreeRoad(passRow[i], passCol[i]);
                passAlive[i] = true;
                break;
            }
    }
    glutPostRedisplay();
}

void SetCanvasSize(int w, int h)
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, w, 0, h, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

int main(int argc, char *argv[])
{
    InitRandomizer();
    loadScores();
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowSize(VIEW_W, VIEW_H);
    glutCreateWindow("Rush Hour");
    SetCanvasSize(VIEW_W, VIEW_H);
    glutDisplayFunc(GameDisplay);
    glutSpecialFunc(NonPrintableKeys);
    glutKeyboardFunc(PrintableKeys);
    glutTimerFunc(100, Timer, 0);
    glutMainLoop();
    return 0;
}
