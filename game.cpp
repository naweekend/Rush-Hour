// Rush Hour
// Areeb Abid (260201015), Ch Muhammad Nabeel Sadiq (260201074)

#include "util.h"
#include <iostream>
#include <cstdlib>

using namespace std;

const int ROWS = 20, COLS = 20, CELL = 40;
const int BOARD_X = 20, BOARD_Y = 20;
const int VIEW_W = 840, VIEW_H = 840;

float taxiX = BOARD_X;
float taxiY = BOARD_Y + (ROWS - 1) * CELL;

void GameDisplay()
{
    glClearColor(0.1, 0.1, 0.1, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            DrawSquare(BOARD_X + c * CELL, BOARD_Y + r * CELL, CELL - 1, colors[GRAY]);
    DrawSquare(taxiX + 4, taxiY + 4, CELL - 8, colors[YELLOW]); // placeholder taxi
    glutSwapBuffers();
}

void NonPrintableKeys(int key, int x, int y)
{
    float nx = taxiX, ny = taxiY;
    if (key == GLUT_KEY_UP)
        ny += CELL;
    if (key == GLUT_KEY_DOWN)
        ny -= CELL;
    if (key == GLUT_KEY_LEFT)
        nx -= CELL;
    if (key == GLUT_KEY_RIGHT)
        nx += CELL;
    if (nx >= BOARD_X && nx < BOARD_X + COLS * CELL && ny >= BOARD_Y && ny < BOARD_Y + ROWS * CELL)
    {
        taxiX = nx;
        taxiY = ny;
    }
    cout << "taxi: " << taxiX << ", " << taxiY << endl; // debug
    glutPostRedisplay();
}

void PrintableKeys(unsigned char key, int x, int y)
{
    if (key == 27)
        exit(0);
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
