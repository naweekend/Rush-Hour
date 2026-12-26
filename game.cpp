// Rush Hour
// Areeb Abid (260201015), Ch Muhammad Nabeel Sadiq (260201074)

#include "util.h"
#include <iostream>
#include <cstdlib>
#include <algorithm>

using namespace std;

const int ROWS = 20, COLS = 20, CELL = 40;
const int BOARD_X = 20, BOARD_Y = 20;
const int VIEW_W = 840, VIEW_H = 840;

int board[ROWS][COLS]; // 0 road, 1 building, 2 tree
int taxiRow = 0, taxiCol = 0;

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

// TEMP: purely random map, can wall the taxi in. Replace with proper blocks.
void generateBoard()
{
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            board[r][c] = (rand() % 100 < 22) ? 1 + rand() % 2 : 0;
    board[0][0] = 0;
}

void GameDisplay()
{
    glClear(GL_COLOR_BUFFER_BIT);
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            DrawSquare(colToX(c), rowToY(r), CELL - 1,
                       colors[board[r][c] == 0 ? GRAY : board[r][c] == 1 ? BLUE
                                                                         : DARK_GREEN]);
    DrawSquare(colToX(taxiCol) + 4, rowToY(taxiRow) + 4, CELL - 8, colors[YELLOW]);
    glutSwapBuffers();
}

void NonPrintableKeys(int key, int x, int y)
{
    int r = taxiRow, c = taxiCol;
    if (key == GLUT_KEY_UP)
        r--;
    if (key == GLUT_KEY_DOWN)
        r++;
    if (key == GLUT_KEY_LEFT)
        c--;
    if (key == GLUT_KEY_RIGHT)
        c++;
    if (isRoad(r, c))
    {
        taxiRow = r;
        taxiCol = c;
    }
    else
        cout << "blocked at " << r << "," << c << endl; // debug
    glutPostRedisplay();
}

void PrintableKeys(unsigned char key, int x, int y)
{
    if (key == 27)
        exit(0);
    if (key == 'r') // testing: new map
    {
        generateBoard();
        taxiRow = taxiCol = 0;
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
    generateBoard();
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowSize(VIEW_W, VIEW_H);
    glutCreateWindow("Rush Hour");
    SetCanvasSize(VIEW_W, VIEW_H);
    glutDisplayFunc(GameDisplay);
    glutSpecialFunc(NonPrintableKeys);
    glutKeyboardFunc(PrintableKeys);
    glutMainLoop();
    return 0;
}
