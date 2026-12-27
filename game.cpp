// Areeb Abid
// 260201015
// CS 07 B

// Ch Muhammad Nabeel Sadiq
// 260201074
// CS 07 A

// course helper library (drawing text, squares, colours)
#include "util.h"
// console output (cout)
#include <iostream>
// reading and writing files
#include <fstream>
// rand() and exit()
#include <cstdlib>
// string type
#include <string>
// floor, fabs, hypot
#include <cmath>
// min, max, swap
#include <algorithm>
// loads picture files
#include <FreeImage.h>
// used to store loaded pictures
#include <map>

using namespace std;

// number of rows on the board
const int ROWS = 20;
// number of columns on the board
const int COLS = 20;
// size of one cell in pixels
const int CELL = 40;
// x of the board's left edge
const int BOARD_X = 20;
// y of the board's bottom edge
const int BOARD_Y = 20;

// drawing area width (board + side panel)
const int VIEW_W = 1020;
// drawing area height
const int VIEW_H = 840;
// starting window height
const int WINDOW_H = 1000;
// width that keeps the same proportions
const int WINDOW_W = WINDOW_H * VIEW_W / VIEW_H;

// the map: 0 road, 1 building, 2 tree
int board[ROWS][COLS];
// 28% of cells are not road
const int NUM_BLOCKED = ROWS * COLS * 28 / 100;
// % chance a blocked cell becomes a tree
const int TREE_CHANCE = 40;

// 0 menu, 1 scores, 2 taxi choice, 3 name, 4 game, 5 game over
int screen = 0;
// name typed by the player
string playerName = "";
// true = yellow taxi, false = red
bool isYellowTaxi = true;
// current score
int score = 0;
// passengers delivered
int drops = 0;
// timer ticks passed (10 per second)
int ticks = 0;

// taxi position in pixels (left edge)
float taxiX = BOARD_X;
// taxi position in pixels (bottom edge)
float taxiY = BOARD_Y + (ROWS - 1) * CELL;
// taxi's current row
int taxiRow = 0;
// taxi's current column
int taxiCol = 0;
// is someone in the taxi?
bool hasPassenger = false;
// where the passenger was picked up (-1 = none)
int pickupRow = -1;
int pickupCol = -1;
// where the passenger wants to go
int destRow = -1;
int destCol = -1;

// number of passenger slots
const int NUM_PASS = 4;
// row of each passenger
int passRow[NUM_PASS];
// column of each passenger
int passCol[NUM_PASS];
// true while the passenger is waiting on the map
bool passAlive[NUM_PASS];
// number of passenger pictures
const int NUM_LOOKS = 5;
// which picture each passenger uses
int passLook[NUM_PASS];
// picture of the passenger in the taxi
int carriedLook = 1;

// how many cars exist (grows during the game)
int numCars = 0;
// target row of each car (dynamic array)
int *carRow = nullptr;
// target column of each car
int *carCol = nullptr;
// pixel x of each car
float *carX = nullptr;
// pixel y of each car
float *carY = nullptr;
// direction while taxi is behind the car (-1 = not)
int *carBehind = nullptr;
// how close two objects must be to collide
const int HIT_SIZE = 22;
// stops one crash being counted many times
bool *carHit = nullptr;
// same, for passengers
bool passHit[NUM_PASS];
// same, for trees
bool touchingTree = false;
// raises car speed as the game goes on
int carLevel = 0;

// row change for up, left, down, right
const int DIR_ROW[4] = {-1, 0, 1, 0};
// column change for up, left, down, right
const int DIR_COL[4] = {0, -1, 0, 1};
// direction of each car (-1 = not moving yet)
int *carDir = nullptr;
// number of car pictures
const int NUM_CAR_LOOKS = 3;
// which picture each car uses
int *carLook = nullptr;
// taxi direction (starts facing right)
int taxiDir = 3;

// leaderboard names
string topNames[5];
// leaderboard scores
int topScores[5];
// how many leaderboard entries are filled
int topCount = 0;

// ----- Coordinate conversion -----
// column number -> x pixel of that cell
int colToX(int c);
// row number -> y pixel of that cell
int rowToY(int r);
// x pixel -> nearest column
int xToCol(float x);
// y pixel -> nearest row
int yToRow(float y);

// ----- Checking what is on a cell -----
// true if the cell is inside the board and is road
bool isRoad(int r, int c);
// true if the cell has a tree
bool isTree(int r, int c);
// true if one of the first 'count' cars is on the cell
bool isCar(int r, int c, int count);
// true if a waiting passenger is on the cell
bool isPassenger(int r, int c, int count = NUM_PASS);
// picks a random empty road cell
void pickFreeRoad(int &r, int &c, bool avoidCars, bool avoidPass, int carCount, int passCount, int exR = -1, int exC = -1);

// ----- High scores -----
// reads the top 5 from the file
void loadScores();
// adds the current score to the top 5 and writes the file
void saveScore();

// ----- Setup and memory -----
// builds a random city map
void generateBoard();
// resets everything for a new round
void startNewGame();
// adds one more car to the game
void addCar();
// makes an int array one element bigger
void growArray(int *&arr, int size);
// makes a float array one element bigger
void growArray(float *&arr, int size);
// makes a bool array one element bigger
void growArray(bool *&arr, int size);
// deletes all car arrays
void freeCars();

// ----- Collisions and scoring -----
// true if two objects overlap
bool isTouching(float x1, float y1, float x2, float y2, int size);
// true if a move gets nearer to (x, y)
bool isCloser(float newX, float newY, float oldX, float oldY, float x, float y);
// applies the penalty for hitting car i
void crashWithCar(int i);
// true if moving the taxi there would hit something
bool taxiCrashes(float nx, float ny);
// lets things be hit again once the taxi moves away
void releaseHits();
// gives a point for passing a car
void checkOvertakes();

// ----- Movement -----
// tries to move the taxi by (dx, dy)
void moveTaxiPixels(float dx, float dy);

// true if a car may drive onto the cell
bool isOpenForCar(int r, int c);
// decides where car i goes next
int chooseCarDirection(int i);
// true if car i would drive into the taxi
bool runsIntoTaxi(int i, int d, float step);
// finds car i a new way after it meets the taxi
bool turnAway(int i, float step);
// moves every car by one step
void moveCars();

// ----- Keyboard input -----
// arrow keys
void NonPrintableKeys(int key, int x, int y);
// normal keys (menus, space, etc.)
void PrintableKeys(unsigned char key, int x, int y);

// ----- Timer and window -----
// game loop, runs every 100 ms
void Timer(int unused);
// sets up 2D drawing coordinates
void SetCanvasSize(int w, int h);
// keeps proportions when the window is resized
void Reshape(int w, int h);

// ----- Drawing -----
// draws car i
void drawCar(int i);
// draws the player's taxi
void drawTaxi();
// draws a tree at a pixel position
void drawTree(int x, int y);
// draws the board and side panel
void drawGame();
// draws whichever screen is active
void GameDisplay();

// -- -- -- -- -- -- -- -- -- -- DO NOT TOUCH -- -- -- -- -- -- -- -- -- --
// LIBARY FUNCTIONS THAT I TOOK FROM THE INTERNET (i asked for permission from sir)
// a loaded image (defined at the bottom)
struct Sprite;
// loads an asset once, then reuses it
Sprite getSprite(const string &name);
// draws an image stretched to w x h
void drawImage(const string &name, float x, float y, float w, float h);
// draws an image without distorting it
void drawImageFit(const string &name, float x, float y, float w, float h, float rotation = 0);
// true if the asset loaded
bool hasImage(const string &name);
// reads an image file into an OpenGL texture
Sprite LoadSprite(const string &path, bool smooth = true);
// draws a sprite at a given size
void DrawSpriteSized(const Sprite &s, float x, float y, float width, float height, float rotation);
// draws a sprite at a scale
void DrawSprite(const Sprite &s, float x, float y, float rotation, float scale);
// same, but takes a file path
void DrawSprite(const string &path, float x, float y, float rotation, float scale);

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

// Returns the column under the centre of an object whose left edge is x.
// The result is clamped so it never goes outside the board.
int xToCol(float x)
{
    int col = (int)floor((x + CELL * 0.5f - BOARD_X) / CELL);
    return max(0, min(COLS - 1, col));
}

// Returns the row under the centre of an object whose bottom edge is y.
// Flipped and clamped like the functions above.
int yToRow(float y)
{
    int row = ROWS - 1 - (int)floor((y + CELL * 0.5f - BOARD_Y) / CELL);
    return max(0, min(ROWS - 1, row));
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

// True if any of the first 'count' cars is at (r, c).
bool isCar(int r, int c, int count)
{
    // check each car
    for (int i = 0; i < count; i++)
    {
        if (carRow[i] == r && carCol[i] == c)
        {
            return true;
        }
    }
    // no car on this cell
    return false;
}

// True if any of the first 'count' passengers is still waiting at (r, c).
bool isPassenger(int r, int c, int count)
{
    // check each passenger slot
    for (int i = 0; i < count; i++)
    {
        if (passAlive[i] && passRow[i] == r && passCol[i] == c)
        {
            return true;
        }
    }
    // nobody waiting here
    return false;
}

// Picks a road cell and returns it through r and c.
// It never picks the start cell (0, 0) or the excluded cell (exR, exC) on random tries,
// and can also avoid cars and passengers.
// If 500 random tries fail, it takes the first road cell that is not excluded.
void pickFreeRoad(int &r, int &c, bool avoidCars, bool avoidPass,
                  int carCount, int passCount, int exR, int exC)
{
    // limited tries, so it can't loop forever
    for (int attempt = 0; attempt < 500; attempt++)
    {
        // random row
        r = rand() % ROWS;
        // random column
        c = rand() % COLS;

        if (!isRoad(r, c) || (r == 0 && c == 0) || (r == exR && c == exC))
        {
            // cell not allowed, try another
            continue;
        }
        if (avoidCars && isCar(r, c, carCount))
        {
            // cell not allowed, try another
            continue;
        }
        if (avoidPass && isPassenger(r, c, passCount))
        {
            // cell not allowed, try another
            continue;
        }
        // found a good cell
        return;
    }

    // backup: scan the whole board
    for (int rr = 0; rr < ROWS; rr++)
    {
        for (int cc = 0; cc < COLS; cc++)
        {
            if (isRoad(rr, cc) && !(rr == exR && cc == exC))
            {
                r = rr;
                c = cc;
                // found a good cell
                return;
            }
        }
    }
}

// Reads up to 5 "name score" pairs from highscores.txt.
// If the file does not exist, the list stays empty.
void loadScores()
{
    // start with an empty list
    topCount = 0;
    // open the score file
    ifstream fin("highscores.txt");
    // read until 5 entries or end of file
    while (topCount < 5 && fin >> topNames[topCount] >> topScores[topCount])
    {
        // one more entry read
        topCount++;
    }
    // close the file
    fin.close();
}

// Adds the current score to the list if there is room or it beats the 5th place,
// sorts the list from highest to lowest, and writes it back to the file.
void saveScore()
{
    // default name if left blank
    string name = playerName == "" ? "Player" : playerName;

    // list still has space
    if (topCount < 5)
    {
        topNames[topCount] = name;
        topScores[topCount] = score;
        topCount++;
    }
    // list full: replace last place if beaten
    else if (score > topScores[4])
    {
        topNames[4] = name;
        topScores[4] = score;
    }

    // go through the list
    for (int i = 0; i < topCount; i++)
    {
        // compare with the entries after it
        for (int j = i + 1; j < topCount; j++)
        {
            // bigger score should be higher
            if (topScores[j] > topScores[i])
            {
                // swap the scores
                swap(topScores[i], topScores[j]);
                // keep names matched to scores
                swap(topNames[i], topNames[j]);
            }
        }
    }

    // overwrite the file
    ofstream fout("highscores.txt");
    // go through the list
    for (int i = 0; i < topCount; i++)
    {
        fout << topNames[i] << " " << topScores[i] << "\n";
    }
    // save and close
    fout.close();
}

// Builds a random map (0 = road, 1 = building, 2 = tree):
//   1. randomly varies the sizes of a 3x3 grid of building blocks,
//   2. places the blocks with 2-cell wide roads between them,
//   3. adds short buildings along the four edges,
//   4. opens random cells next to roads until only NUM_BLOCKED are blocked,
//   5. turns some of the blocked cells into trees.
void generateBoard()
{
    // heights of the 3 rows of blocks
    int height[3] = {3, 4, 3};
    // widths of the 3 columns of blocks
    int width[3] = {3, 4, 3};
    // shuffle the sizes twice
    for (int k = 0; k < 2; k++)
    {
        // pick two blocks
        int a = rand() % 3, b = rand() % 3;
        // keep sizes between 2 and 5
        if (height[a] < 5 && height[b] > 2)
        {
            // one gets taller
            height[a]++;
            // the other gets shorter, total stays the same
            height[b]--;
        }
        a = rand() % 3;
        b = rand() % 3;
        // same idea for widths
        if (width[a] < 5 && width[b] > 2)
        {
            width[a]++;
            width[b]--;
        }
    }

    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            // turn it into road
            board[r][c] = 0;

    // counts non-road cells
    int blocked = 0;
    // first block starts at row 3
    int top = 3;
    for (int i = 0; i < 3; i++)
    {
        // first block starts at column 3
        int left = 3;
        for (int j = 0; j < 3; j++)
        {
            for (int r = top; r < top + height[i]; r++)
            {
                for (int c = left; c < left + width[j]; c++)
                {
                    // place a building
                    board[r][c] = 1;
                    blocked++;
                }
            }
            // skip the block plus a 2-cell road
            left += width[j] + 2;
        }
        // move down past the block and road
        top += height[i] + 2;
    }

    // 0 top, 1 bottom, 2 left, 3 right
    for (int side = 0; side < 4; side++)
    {
        // position along that edge
        int pos = 2;
        while (pos < COLS - 2)
        {
            // building strip of 1 to 3 cells
            int length = 1 + rand() % 3;
            for (int k = 0; k < length && pos < COLS - 2; k++, pos++)
            {
                int r = (side == 0) ? 0 : (side == 1) ? ROWS - 1
                                                      : pos;
                int c = (side == 2) ? 0 : (side == 3) ? COLS - 1
                                                      : pos;
                // place a building
                board[r][c] = 1;
                blocked++;
            }
            // gap of 2 or 3 cells
            pos += 2 + rand() % 2;
        }
    }

    // open cells until the target is reached
    while (blocked > NUM_BLOCKED)
    {
        // random cell, not on the edge
        int r = 1 + rand() % (ROWS - 2);
        int c = 1 + rand() % (COLS - 2);
        // will it join an existing road?
        bool opensUp = false;
        // check above and below
        for (int dr = -1; dr <= 1; dr += 2)
            // check left and right
            for (int dc = -1; dc <= 1; dc += 2)
                if (isRoad(r + dr, c) && isRoad(r, c + dc) && isRoad(r + dr, c + dc))
                    // it would connect to the road network
                    opensUp = true;

        // only open blocked, connected cells
        if (board[r][c] != 0 && opensUp)
        {
            // turn it into road
            board[r][c] = 0;
            // one fewer blocked cell
            blocked--;
        }
    }

    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            // random blocked cells
            if (board[r][c] != 0 && rand() % 100 < TREE_CHANCE)
                // become trees
                board[r][c] = 2;
}

// Grows a dynamic int array by one: makes a bigger array, copies the old values,
// deletes the old array and points arr to the new one.
void growArray(int *&arr, int size)
{
    // new array with one extra slot
    int *bigger = new int[size + 1];
    for (int i = 0; i < size; i++)
        // copy old values
        bigger[i] = arr[i];
    // free the old memory
    delete[] arr;
    // point to the new array
    arr = bigger;
}

// Same as above, for a float array.
void growArray(float *&arr, int size)
{
    // new array with one extra slot
    float *bigger = new float[size + 1];
    for (int i = 0; i < size; i++)
        // copy old values
        bigger[i] = arr[i];
    // free the old memory
    delete[] arr;
    // point to the new array
    arr = bigger;
}

// Same as above, for a bool array.
void growArray(bool *&arr, int size)
{
    // new array with one extra slot
    bool *bigger = new bool[size + 1];
    for (int i = 0; i < size; i++)
        // copy old values
        bigger[i] = arr[i];
    // free the old memory
    delete[] arr;
    // point to the new array
    arr = bigger;
}

// Frees all car arrays, sets the pointers to nullptr and resets the car count.
void freeCars()
{
    // release each dynamic array
    delete[] carRow;
    delete[] carCol;
    delete[] carX;
    delete[] carY;
    delete[] carBehind;
    delete[] carHit;
    delete[] carDir;
    delete[] carLook;
    // avoid dangling pointers
    carRow = carCol = carBehind = carDir = carLook = nullptr;
    carX = carY = nullptr;
    carHit = nullptr;
    // no cars left
    numCars = 0;
}

// Starts a fresh round: new map, score and timer reset, taxi back at the top left,
// 4 new cars and 4 new passengers.
void startNewGame()
{
    // make a new map
    generateBoard();
    for (int i = 0; i < NUM_PASS; i++)
        // remove old passengers
        passAlive[i] = false;

    // reset the counters
    score = 0;
    drops = 0;
    touchingTree = false;
    for (int i = 0; i < NUM_PASS; i++)
        // clear crash flags
        passHit[i] = false;
    ticks = 0;
    taxiRow = 0;
    taxiCol = 0;
    // put the taxi on the top-left cell
    taxiX = (float)colToX(taxiCol);
    taxiY = (float)rowToY(taxiRow);
    // taxi starts empty
    hasPassenger = false;
    pickupRow = -1;
    pickupCol = -1;
    destRow = -1;
    destCol = -1;
    carLevel = 0;
    taxiDir = 3;

    // delete cars from the last game
    freeCars();
    for (int i = 0; i < 4; i++)
        // start with 4 cars
        addCar();

    for (int i = 0; i < NUM_PASS; i++)
    {
        // remove old passengers
        passAlive[i] = false;
        // choose a spot
        pickFreeRoad(passRow[i], passCol[i], true, true, numCars, NUM_PASS);
        // passenger is now waiting
        passAlive[i] = true;
        // random picture
        passLook[i] = rand() % NUM_LOOKS + 1;
    }
}

// Grows every car array by one and sets up the new car on a free road cell
// with a random picture and no direction yet (-1).
void addCar()
{
    // make room in every car array
    growArray(carRow, numCars);
    growArray(carCol, numCars);
    growArray(carX, numCars);
    growArray(carY, numCars);
    growArray(carBehind, numCars);
    growArray(carHit, numCars);
    growArray(carDir, numCars);
    growArray(carLook, numCars);

    // empty spawn cell
    pickFreeRoad(carRow[numCars], carCol[numCars], true, true, numCars, NUM_PASS);
    // convert cell to pixels
    carX[numCars] = (float)colToX(carCol[numCars]);
    carY[numCars] = (float)rowToY(carRow[numCars]);
    // no overtake in progress
    carBehind[numCars] = -1;
    // not crashed
    carHit[numCars] = false;
    // no direction yet
    carDir[numCars] = -1;
    // random picture
    carLook[numCars] = rand() % NUM_CAR_LOOKS + 1;
    // count the new car
    numCars++;
}

// Box collision: true if the two positions are less than 'size' apart in both x and y.
bool isTouching(float x1, float y1, float x2, float y2, int size)
{
    return fabs(x1 - x2) < size && fabs(y1 - y2) < size;
}

// True if the new position is nearer to (x, y) than the old one.
// This lets an object that is already overlapping still move away.
bool isCloser(float newX, float newY, float oldX, float oldY, float x, float y)
{
    return hypot(newX - x, newY - y) < hypot(oldX - x, oldY - y);
}

// Takes points off for hitting car i (yellow: 2, red: 3), only once per contact,
// and cancels any overtake in progress on that car.
void crashWithCar(int i)
{
    // only penalise a new crash
    if (!carHit[i])
    {
        // yellow loses 2, red loses 3
        score -= isYellowTaxi ? 2 : 3;
        // remember it was counted
        carHit[i] = true;
    }
    // crashing cancels the overtake
    carBehind[i] = -1;
}

// Checks whether moving the taxi to (nx, ny) would hit a car or a passenger.
// Applies the penalty (5 for a passenger) and returns true if the move must be stopped.
bool taxiCrashes(float nx, float ny)
{
    // assume the way is clear
    bool crashed = false;

    // check every car
    for (int i = 0; i < numCars; i++)
    {
        if (isTouching(nx, ny, carX[i], carY[i], HIT_SIZE) &&
            isCloser(nx, ny, taxiX, taxiY, carX[i], carY[i]))
        {
            // apply the penalty
            crashWithCar(i);
            // block this move
            crashed = true;
        }
    }

    // check every passenger
    for (int i = 0; i < NUM_PASS; i++)
    {
        float px = (float)colToX(passCol[i]);
        float py = (float)rowToY(passRow[i]);

        if (passAlive[i] && isTouching(nx, ny, px, py, HIT_SIZE) &&
            isCloser(nx, ny, taxiX, taxiY, px, py))
        {
            // only penalise once
            if (!passHit[i])
            {
                // hitting a person costs 5
                score -= 5;
                passHit[i] = true;
            }
            // block this move
            crashed = true;
        }
    }

    return crashed;
}

// Clears the "already hit" flags once the taxi is far enough away,
// so a later crash is penalised again.
void releaseHits()
{
    for (int i = 0; i < numCars; i++)
    {
        if (!isTouching(taxiX, taxiY, carX[i], carY[i], HIT_SIZE + 14))
        {
            // far enough away, can be hit again
            carHit[i] = false;
        }
    }
    for (int i = 0; i < NUM_PASS; i++)
    {
        if (!isTouching(taxiX, taxiY, colToX(passCol[i]), rowToY(passRow[i]), HIT_SIZE + 14))
        {
            // same for the passenger
            passHit[i] = false;
        }
    }
}

// Gives 1 point for overtaking a car. The taxi must first be behind the car,
// facing the same way, and then get in front of it. The attempt is cancelled if
// the car turns, the taxi reverses, or the two get too far apart.
void checkOvertakes()
{
    for (int i = 0; i < numCars; i++)
    {
        // the car's direction
        int d = carDir[i];
        // car has not moved yet
        if (d == -1)
        {
            continue;
        }

        // horizontal distance from car to taxi
        float gapX = taxiX - carX[i];
        // vertical distance from car to taxi
        float gapY = taxiY - carY[i];
        // positive = taxi is in front
        float ahead = gapX * DIR_COL[d] - gapY * DIR_ROW[d];
        // sideways distance
        float side = fabs(gapX * DIR_ROW[d] + gapY * DIR_COL[d]);

        // car changed direction
        bool turned = carBehind[i] != -1 && carBehind[i] != d;
        // taxi going the opposite way
        bool reversing = taxiDir == (d + 2) % 4;

        if (turned || reversing || side > CELL * 1.5f || ahead < -4 * CELL)
        {
            carBehind[i] = -1;
        }
        // step 1: taxi is behind the car
        else if (taxiDir == d && ahead <= -HIT_SIZE)
        {
            carBehind[i] = d;
        }
        // step 2: now in front
        else if (taxiDir == d && ahead >= HIT_SIZE && carBehind[i] == d)
        {
            // overtake complete
            score += 1;
            carBehind[i] = -1;
        }
    }
}

// Tries to move the taxi by (dx, dy). The move is refused if it leaves the board,
// enters a building or tree (trees cost points), or hits a car or passenger.
// Otherwise it updates the position and direction, then checks hits and overtakes.
void moveTaxiPixels(float dx, float dy)
{
    // proposed new x
    float nx = taxiX + dx;
    // proposed new y
    float ny = taxiY + dy;

    // shrinks the hitbox so turning is easier
    float margin = 10.0f;
    float left = nx + margin;
    float right = nx + CELL - margin;
    float bottom = ny + margin;
    float top = ny + CELL - margin;

    // leftmost column touched
    int cMin = max(0, min(COLS - 1, (int)floor((left - BOARD_X) / CELL)));
    // rightmost column touched
    int cMax = max(0, min(COLS - 1, (int)floor((right - BOARD_X) / CELL)));
    // highest row touched
    int rTop = max(0, min(ROWS - 1, ROWS - 1 - (int)floor((top - BOARD_Y) / CELL)));
    // lowest row touched
    int rBot = max(0, min(ROWS - 1, ROWS - 1 - (int)floor((bottom - BOARD_Y) / CELL)));

    // is it off the board?
    bool blocked = left < BOARD_X || right > BOARD_X + COLS * CELL ||
                   bottom < BOARD_Y || top > BOARD_Y + ROWS * CELL;
    for (int r = rTop; r <= rBot && !blocked; r++)
    {
        for (int c = cMin; c <= cMax && !blocked; c++)
        {
            // building or tree in the way
            if (!isRoad(r, c))
            {
                blocked = true;
            }
        }
    }

    if (blocked)
    {
        // trees cost points, buildings don't
        bool hitsTree = false;
        for (int r = rTop; r <= rBot; r++)
            for (int c = cMin; c <= cMax; c++)
                if (isTree(r, c))
                    hitsTree = true;

        // only penalise the first touch
        if (hitsTree && !touchingTree)
        {
            // yellow loses 4, red loses 2
            score -= isYellowTaxi ? 4 : 2;
            touchingTree = true;
        }
        // cancel the move
        return;
    }

    // car or passenger in the way
    if (taxiCrashes(nx, ny))
    {
        // cancel the move
        return;
    }

    // moved freely, reset tree flag
    touchingTree = false;

    // accept the move
    taxiX = nx;
    taxiY = ny;
    // update the cell position
    taxiRow = yToRow(taxiY);
    taxiCol = xToCol(taxiX);

    // work out which way the taxi faces
    if (dy > 0)
        taxiDir = 0;
    else if (dx < 0)
        taxiDir = 1;
    else if (dy < 0)
        taxiDir = 2;
    else
        taxiDir = 3;

    // reset old crash flags
    releaseHits();
    // see if a car was passed
    checkOvertakes();
}

// A car can drive onto a cell if it is road and no passenger is standing there.
bool isOpenForCar(int r, int c)
{
    return isRoad(r, c) && !isPassenger(r, c);
}

// Returns the next direction for car i (0 up, 1 left, 2 down, 3 right, -1 stuck).
// Cars avoid turning back unless there is no other way. Car type is i % 4:
//   0 chases the taxi, 1 aims 4 cells ahead of it, 2 and 3 drive randomly.
// Every so often the two chasing types head to the right-hand corners instead,
// which gives the player a break.
int chooseCarDirection(int i)
{
    // opposite of current direction
    int back = (carDir[i] == -1) ? -1 : (carDir[i] + 2) % 4;
    // directions the car can take
    int options[4];
    // number of options found
    int count = 0;

    // try all 4 directions
    for (int d = 0; d < 4; d++)
    {
        if (d != back && isOpenForCar(carRow[i] + DIR_ROW[d], carCol[i] + DIR_COL[d]))
        {
            // save this direction
            options[count] = d;
            count++;
        }
    }

    // dead end or blocked
    if (count == 0)
    {
        if (back != -1 && isOpenForCar(carRow[i] + DIR_ROW[back], carCol[i] + DIR_COL[back]))
        {
            // turn around
            return back;
        }
        // try all 4 directions
        for (int d = 0; d < 4; d++)
        {
            if (isRoad(carRow[i] + DIR_ROW[d], carCol[i] + DIR_COL[d]))
            {
                // last resort: any road, even with a passenger
                return d;
            }
        }
        // completely stuck
        return -1;
    }

    // which behaviour this car has
    int job = i % 4;
    if (job >= 2)
    {
        // random driver
        return options[rand() % count];
    }

    // chasers aim at the taxi
    int targetRow = taxiRow;
    int targetCol = taxiCol;

    // first 7 s of every 27 s: back off
    if (ticks % 270 < 70)
    {
        // top or bottom corner
        targetRow = (job == 0) ? 0 : ROWS - 1;
        targetCol = COLS - 1;
    }
    // ambusher
    else if (job == 1)
    {
        // aim 4 cells ahead of the taxi
        targetRow += 4 * DIR_ROW[taxiDir];
        targetCol += 4 * DIR_COL[taxiDir];
    }

    // best direction so far
    int best = options[0];
    // starts very large
    int bestDistance = 100000;

    // test each option
    for (int k = 0; k < count; k++)
    {
        int rowGap = carRow[i] + DIR_ROW[options[k]] - targetRow;
        int colGap = carCol[i] + DIR_COL[options[k]] - targetCol;
        // squared distance to the target
        int distance = rowGap * rowGap + colGap * colGap;

        // closer than before?
        if (distance < bestDistance)
        {
            bestDistance = distance;
            best = options[k];
        }
    }
    // direction that gets nearest
    return best;
}

// True if moving car i by 'step' in direction d would push it into the taxi.
bool runsIntoTaxi(int i, int d, float step)
{
    // car's next x
    float nx = carX[i] + DIR_COL[d] * step;
    // car's next y (minus: rows go downward)
    float ny = carY[i] - DIR_ROW[d] * step;
    return isTouching(nx, ny, taxiX, taxiY, HIT_SIZE) &&
           isCloser(nx, ny, carX[i], carY[i], taxiX, taxiY);
}

// Called when the taxi is in car i's way. If the car is between two cells it
// reverses; if it has not left its cell yet it picks another direction.
// Returns false if there is no way to go.
bool turnAway(int i, float step)
{
    // go back to the previous target cell
    carRow[i] -= DIR_ROW[carDir[i]];
    carCol[i] -= DIR_COL[carDir[i]];

    // car is between two cells
    if (carX[i] != colToX(carCol[i]) || carY[i] != rowToY(carRow[i]))
    {
        // reverse
        carDir[i] = (carDir[i] + 2) % 4;
        return true;
    }

    // second try ignores passengers
    for (int attempt = 0; attempt < 2; attempt++)
    {
        for (int d = 0; d < 4; d++)
        {
            // neighbouring cell
            int r = carRow[i] + DIR_ROW[d];
            int c = carCol[i] + DIR_COL[d];
            bool open = (attempt == 0) ? isOpenForCar(r, c) : isRoad(r, c);

            if (d != carDir[i] && open && !runsIntoTaxi(i, d, step))
            {
                // take this new direction
                carDir[i] = d;
                carRow[i] = r;
                carCol[i] = c;
                return true;
            }
        }
    }
    // no way out, car waits
    return false;
}

// Moves every car towards its target cell (carRow, carCol). When it arrives it
// chooses a new direction. Speed depends on the taxi colour and the level.
void moveCars()
{
    // pixels per tick
    float speed = (isYellowTaxi ? 5.0f : 4.0f) + carLevel * 0.5f;

    // move each car
    for (int i = 0; i < numCars; i++)
    {
        // distance left to move this tick
        float step = speed;
        // distance to target cell
        float gap = fabs(colToX(carCol[i]) - carX[i]) + fabs(rowToY(carRow[i]) - carY[i]);

        // car reaches its cell this tick
        if (gap <= step)
        {
            carX[i] = (float)colToX(carCol[i]);
            carY[i] = (float)rowToY(carRow[i]);
            // use up that part of the movement
            step -= gap;

            // decide where to go next
            int next = chooseCarDirection(i);
            if (next == -1)
            {
                continue;
            }
            carDir[i] = next;
            carRow[i] += DIR_ROW[carDir[i]];
            carCol[i] += DIR_COL[carDir[i]];
        }

        // taxi is in the way
        if (runsIntoTaxi(i, carDir[i], step))
        {
            crashWithCar(i);
            // try another direction
            if (!turnAway(i, speed))
            {
                continue;
            }
            // distance to new target
            float left = fabs(colToX(carCol[i]) - carX[i]) + fabs(rowToY(carRow[i]) - carY[i]);
            // don't overshoot it
            step = min(speed, left);
        }

        // move horizontally
        carX[i] += DIR_COL[carDir[i]] * step;
        // move vertically
        carY[i] -= DIR_ROW[carDir[i]] * step;
    }
}

// GLUT callback for the arrow keys. Moves the taxi during gameplay only;
// the yellow taxi moves further per key press.
void NonPrintableKeys(int key, int x, int y)
{
    // arrows only work in the game
    if (screen != 4)
    {
        return;
    }

    // pixels per key press
    float step = isYellowTaxi ? 12.0f : 8.0f;

    if (key == GLUT_KEY_UP)
    {
        moveTaxiPixels(0.0f, step);
    }
    if (key == GLUT_KEY_DOWN)
    {
        moveTaxiPixels(0.0f, -step);
    }
    if (key == GLUT_KEY_LEFT)
    {
        moveTaxiPixels(-step, 0.0f);
    }
    if (key == GLUT_KEY_RIGHT)
    {
        moveTaxiPixels(step, 0.0f);
    }

    // redraw the screen
    glutPostRedisplay();
}

// GLUT callback for normal keys. ESC exits; other keys depend on the screen:
// 0 menu, 1 leaderboard, 2 taxi choice, 3 name entry, 4 game, 5 game over.
// In the game, SPACE picks up a nearby passenger or drops them at the destination.
void PrintableKeys(unsigned char key, int x, int y)
{
    // ESC key
    if (key == 27)
    {
        // close the game
        exit(0);
    }

    // main menu
    if (screen == 0)
    {
        if (key == '1')
        {
            screen = 2;
        }
        if (key == '2')
        {
            // refresh before showing
            loadScores();
            screen = 1;
        }
    }
    // leaderboard: back to menu
    else if (screen == 1 && (key == 'b' || key == 'B'))
    {
        screen = 0;
    }
    // taxi selection
    else if (screen == 2)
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
            // random: 50/50
            isYellowTaxi = (rand() % 2 == 0);
            screen = 3;
        }
    }
    // name entry
    else if (screen == 3)
    {
        // Enter key
        if (key == 13)
        {
            // set up and play
            startNewGame();
            screen = 4;
        }
        // Backspace
        else if (key == 8 && !playerName.empty())
        {
            // delete last letter
            playerName.pop_back();
        }
        // normal character, max 10
        else if (key >= 32 && key <= 126 && playerName.size() < 10)
        {
            // add it to the name
            playerName += key;
        }
    }
    // space in game: pick up / drop
    else if (screen == 4 && key == ' ')
    {
        // middle of the taxi
        float taxiCenterX = taxiX + CELL * 0.5f;
        float taxiCenterY = taxiY + CELL * 0.5f;

        // try to pick someone up
        if (!hasPassenger)
        {
            for (int i = 0; i < NUM_PASS; i++)
            {
                float px = colToX(passCol[i]) + CELL * 0.5f;
                float py = rowToY(passRow[i]) + CELL * 0.5f;
                // distance to passenger
                float dist = hypot(taxiCenterX - px, taxiCenterY - py);

                // close enough
                if (passAlive[i] && dist <= CELL * 1.4f)
                {
                    pickupRow = passRow[i];
                    pickupCol = passCol[i];
                    // remember their picture
                    carriedLook = passLook[i];
                    // remove them from the map
                    passAlive[i] = false;
                    hasPassenger = true;
                    // choose destination
                    pickFreeRoad(destRow, destCol, false, true, numCars, NUM_PASS, pickupRow, pickupCol);
                    // spawn only one
                    break;
                }
            }
        }
        else
        {
            float dx = colToX(destCol) + CELL * 0.5f;
            float dy = rowToY(destRow) + CELL * 0.5f;
            // distance to destination
            float dist = hypot(taxiCenterX - dx, taxiCenterY - dy);

            // close enough to drop off
            if (dist <= CELL * 0.85f)
            {
                hasPassenger = false;
                // reward for delivery
                score += 10;
                drops++;

                // every 2nd delivery gets harder
                if (drops % 2 == 0)
                {
                    // one more car
                    addCar();
                    // and faster cars
                    carLevel++;
                }

                for (int i = 0; i < NUM_PASS; i++)
                {
                    // reuse the empty passenger slot
                    if (!passAlive[i])
                    {
                        pickFreeRoad(passRow[i], passCol[i], true, true, numCars, NUM_PASS,
                                     taxiRow, taxiCol);
                        passAlive[i] = true;
                        passHit[i] = false;
                        passLook[i] = rand() % NUM_LOOKS + 1;
                        // spawn only one
                        break;
                    }
                }
            }
        }
    }
    // game over: back to menu
    else if (screen == 5 && (key == 'm' || key == 'M'))
    {
        screen = 0;
    }

    glutPostRedisplay();
}

// Game loop, called every 100 ms. During gameplay it moves the cars and counts time.
// After 1800 ticks (about 180 s) it saves the score and shows the end screen.
void Timer(int unused)
{
    // only run while playing
    if (screen == 4)
    {
        // count time
        ticks++;

        // update traffic
        moveCars();
        // reset crash flags
        releaseHits();

        // time is up
        if (ticks >= 1800)
        {
            // store the result
            saveScore();
            // show game over
            screen = 5;
        }
    }

    glutPostRedisplay();
    // call again in 100 ms
    glutTimerFunc(100, Timer, 0);
}

// Sets a 2D projection with (0, 0) at the bottom left and size w x h.
void SetCanvasSize(int w, int h)
{
    // edit the projection
    glMatrixMode(GL_PROJECTION);
    // reset it
    glLoadIdentity();
    // 2D view in pixel units
    glOrtho(0, w, 0, h, -1, 1);
    // back to drawing mode
    glMatrixMode(GL_MODELVIEW);
    // reset it
    glLoadIdentity();
}

// Called when the window is resized. Scales the view without stretching it
// and centres it in the window.
void Reshape(int w, int h)
{
    // largest scale that fits
    float scale = min((float)w / VIEW_W, (float)h / VIEW_H);
    int width = (int)(VIEW_W * scale);
    int height = (int)(VIEW_H * scale);

    // centre the picture
    glViewport((w - width) / 2, (h - height) / 2, width, height);
    SetCanvasSize(VIEW_W, VIEW_H);
}

// Draws car i, rotated to face its direction.
void drawCar(int i)
{
    // face up if not moving
    int dir = (carDir[i] == -1) ? 0 : carDir[i];
    drawImageFit("car-" + to_string(carLook[i]) + ".png", carX[i] + 2, carY[i] + 2, CELL - 4, CELL - 4, dir * 90);
}

// Draws the yellow or red taxi, rotated to face its direction.
void drawTaxi()
{
    string image = isYellowTaxi ? "yellow-taxi.png" : "red-taxi.png";
    drawImageFit(image, taxiX + 2, taxiY + 2, CELL - 4, CELL - 4, taxiDir * 90);
}

// Draws one of 3 tree pictures. The choice comes from the position,
// so a tree does not change between frames.
void drawTree(int x, int y)
{
    // picture number 1 to 3
    int look = (x / CELL + y / CELL) % 3 + 1;
    drawImageFit("tree-" + to_string(look) + ".png", x, y, CELL - 2, CELL - 2);
}

// Draws the gameplay screen: map, destination square, passengers, cars, taxi,
// and the side panel with score, time and the current passenger.
void drawGame()
{
    // draw the map row by row
    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            // ground under every cell
            drawImage("sand.png", colToX(c), rowToY(r), CELL, CELL);
            // building
            if (board[r][c] == 1)
            {
                drawImage("building-" + to_string((r + c) % 3 + 1) + ".png",
                          colToX(c), rowToY(r), CELL, CELL);
            }
            // tree
            if (board[r][c] == 2)
            {
                drawTree(colToX(c), rowToY(r));
            }
        }
    }

    // things shown only with a passenger
    if (hasPassenger)
    {
        // destination marker
        DrawSquare(colToX(destCol), rowToY(destRow), CELL - 1, colors[LIME_GREEN]);
    }

    for (int i = 0; i < NUM_PASS; i++)
    {
        // only waiting passengers
        if (passAlive[i])
        {
            drawImageFit("passenger-" + to_string(passLook[i]) + ".png",
                         colToX(passCol[i]), rowToY(passRow[i]), CELL, CELL);
        }
    }

    for (int i = 0; i < numCars; i++)
    {
        // draw each car
        drawCar(i);
    }

    // drawn last so it is on top
    drawTaxi();

    // seconds remaining
    int secLeft = max(0, 180 - ticks / 10);
    DrawString(840, 760, "Score: " + to_string(score), colors[GREEN]);
    DrawString(840, 720, "Time: " + to_string(secLeft) + "s", colors[CYAN]);
    DrawString(840, 680, "Drops: " + to_string(drops), colors[WHITE]);
    DrawString(840, 640, "Cars: " + to_string(numCars), colors[WHITE]);
    DrawString(840, 580, "Pick / Drop:", colors[YELLOW]);
    drawImageFit("space-bar.png", 840, 510, 160, 60);

    // things shown only with a passenger
    if (hasPassenger)
    {
        DrawString(840, 470, "Passenger:", colors[WHITE]);
        drawImageFit("pfp-" + to_string(carriedLook) + ".png", 840, 340, 120, 120);
    }
}

// GLUT display callback. Clears the window and draws the current screen.
// A score of 100 or more counts as a win.
void GameDisplay()
{
    // dark grey background
    glClearColor(0.1, 0.1, 0.1, 1);
    // wipe the last frame
    glClear(GL_COLOR_BUFFER_BIT);

    // main menu
    if (screen == 0)
    {
        DrawString(380, 550, "RUSH HOUR", colors[YELLOW]);
        DrawString(350, 480, "1. Start Game", colors[WHITE]);
        DrawString(350, 430, "2. Leaderboard", colors[WHITE]);
        DrawString(350, 380, "ESC. Exit", colors[WHITE]);
    }
    // leaderboard
    else if (screen == 1)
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
    // taxi choice
    else if (screen == 2)
    {
        DrawString(360, 550, "CHOOSE TAXI", colors[YELLOW]);
        DrawString(360, 490, "1. Yellow (Faster)", colors[YELLOW]);
        DrawString(360, 440, "2. Red", colors[RED]);
        DrawString(360, 390, "3. Random", colors[CYAN]);
        drawImageFit("yellow-taxi.png", 600, 470, 60, 60);
        drawImageFit("red-taxi.png", 600, 410, 60, 60);
    }
    // name entry
    else if (screen == 3)
    {
        DrawString(360, 550, "ENTER NAME: " + playerName + "_", colors[WHITE]);
        DrawString(360, 480, "Press ENTER to start", colors[CYAN]);
    }
    // gameplay
    else if (screen == 4)
    {
        drawGame();
    }
    // game over
    else if (screen == 5)
    {
        DrawString(380, 550, score >= 100 ? "YOU WIN!" : "GAME OVER", colors[YELLOW]);
        DrawString(380, 490, "Score: " + to_string(score), colors[WHITE]);
        DrawString(380, 430, "Press M for Menu", colors[CYAN]);
    }

    // show the finished frame
    glutSwapBuffers();
}

// Program entry point: seeds the random numbers, loads high scores,
// creates the window, registers the callbacks and starts the GLUT loop.
int main(int argc, char *argv[])
{
    // seed random numbers
    InitRandomizer();
    // free memory when the program ends
    atexit(freeCars);
    loadScores();

    // start GLUT
    glutInit(&argc, argv);
    // double buffering, no flicker
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowSize(WINDOW_W, WINDOW_H);
    glutInitWindowPosition(100, 30);
    glutCreateWindow("Rush Hour");

    // drawing function
    glutDisplayFunc(GameDisplay);
    // resize function
    glutReshapeFunc(Reshape);
    // arrow keys
    glutSpecialFunc(NonPrintableKeys);
    // other keys
    glutKeyboardFunc(PrintableKeys);
    // start the game loop
    glutTimerFunc(100, Timer, 0);

    // wait for events forever
    glutMainLoop();
    return 0;
}

// -- -- -- -- -- -- -- -- -- -- -- DO NOT TOUCH -- -- -- -- -- -- -- -- -- --
// LIBARY FUNCTIONS THAT I TOOK FROM THE INTERNET (i asked for permission from sir)

// A loaded image: its OpenGL texture id and its size in pixels.
struct Sprite
{
    unsigned int id = 0;
    int w = 0;
    int h = 0;
};

#ifndef GL_BGRA
#define GL_BGRA 0x80E1
#endif
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
#ifndef GL_GENERATE_MIPMAP
#define GL_GENERATE_MIPMAP 0x8191
#endif
// Loads an image with FreeImage, converts it to 32-bit and uploads it as a texture.
// 'smooth' selects smooth or pixelated scaling. Returns id 0 if loading fails.
Sprite LoadSprite(const string &path, bool smooth)
{
    Sprite s;

    // detect type from contents
    FREE_IMAGE_FORMAT fmt = FreeImage_GetFileType(path.c_str(), 0);
    if (fmt == FIF_UNKNOWN)
        // else guess from the extension
        fmt = FreeImage_GetFIFFromFilename(path.c_str());
    if (fmt == FIF_UNKNOWN || !FreeImage_FIFSupportsReading(fmt))
    {
        cout << "LoadSprite: can't read '" << path << "'" << endl;
        return s;
    }

    // read the file
    FIBITMAP *raw = FreeImage_Load(fmt, path.c_str());
    if (!raw)
    {
        cout << "LoadSprite: failed to load '" << path << "'" << endl;
        return s;
    }
    // add transparency channel
    FIBITMAP *bmp = FreeImage_ConvertTo32Bits(raw);
    // free the original
    FreeImage_Unload(raw);

    s.w = FreeImage_GetWidth(bmp);
    s.h = FreeImage_GetHeight(bmp);

    // create a texture
    glGenTextures(1, &s.id);
    // select it
    glBindTexture(GL_TEXTURE_2D, s.id);

    if (smooth)
    {
        glTexParameteri(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, GL_TRUE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
    else
    {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // pixel rows are tightly packed
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    // send pixels to the graphics card
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, s.w, s.h, 0,
                 GL_BGRA, GL_UNSIGNED_BYTE, FreeImage_GetBits(bmp));

    // no longer needed in memory
    FreeImage_Unload(bmp);
    glBindTexture(GL_TEXTURE_2D, 0);
    return s;
}

// Draws a textured rectangle centred at (x, y) with the given size and rotation
// (in degrees). Does nothing if the sprite failed to load.
void DrawSpriteSized(const Sprite &s, float x, float y,
                     float width, float height, float rotation)
{
    if (s.id == 0)
        return;

    // snap to whole pixels (sharper)
    float px = floorf(x + 0.5f);
    float py = floorf(y + 0.5f);
    if (((int)width & 1) && rotation == 0)
        px += 0.5f;
    if (((int)height & 1) && rotation == 0)
        py += 0.5f;

    // half width
    float hw = width / 2.0f;
    float hh = height / 2.0f;

    // turn textures on
    glEnable(GL_TEXTURE_2D);
    // allow transparency
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBindTexture(GL_TEXTURE_2D, s.id);
    glColor4f(1, 1, 1, 1);

    // save current transform
    glPushMatrix();
    // move to the sprite's centre
    glTranslatef(px, py, 0);
    // rotate it
    glRotatef(rotation, 0, 0, 1);
    // draw a rectangle with the image
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0);
    glVertex2f(-hw, -hh);
    glTexCoord2f(1, 0);
    glVertex2f(hw, -hh);
    glTexCoord2f(1, 1);
    glVertex2f(hw, hh);
    glTexCoord2f(0, 1);
    glVertex2f(-hw, hh);
    glEnd();
    // restore transform
    glPopMatrix();

    glBindTexture(GL_TEXTURE_2D, 0);
    // turn textures off again
    glDisable(GL_TEXTURE_2D);
}

// Draws a sprite at its original size multiplied by 'scale'.
void DrawSprite(const Sprite &s, float x, float y, float rotation, float scale)
{
    DrawSpriteSized(s, x, y, s.w * scale, s.h * scale, rotation);
}

// Same, but takes a file path. Each file is loaded once and kept in a cache.
void DrawSprite(const string &path, float x, float y, float rotation, float scale)
{
    static map<string, Sprite> cache;
    auto it = cache.find(path);
    if (it == cache.end())
        it = cache.insert({path, LoadSprite(path)}).first;
    DrawSprite(it->second, x, y, rotation, scale);
}

// Returns the sprite for a file in ./assets/final/, loading it only the first time.
Sprite getSprite(const string &name)
{
    static map<string, Sprite> cache;
    if (cache.find(name) == cache.end())
    {
        cache[name] = LoadSprite("./assets/final/" + name, true);
    }
    return cache[name];
}

// Draws an asset stretched to fill the box whose bottom left corner is (x, y).
void drawImage(const string &name, float x, float y, float w, float h)
{
    DrawSpriteSized(getSprite(name), x + w / 2, y + h / 2, w, h, 0);
}

// Draws an asset centred in the box, scaled to fit without distortion.
void drawImageFit(const string &name, float x, float y, float w, float h, float rotation)
{
    Sprite s = getSprite(name);
    if (s.w == 0 || s.h == 0)
    {
        return;
    }
    float scale = min(w / s.w, h / s.h);
    DrawSpriteSized(s, x + w / 2, y + h / 2, s.w * scale, s.h * scale, rotation);
}

// True if the asset was loaded successfully.
bool hasImage(const string &name)
{
    return getSprite(name).id != 0;
}
