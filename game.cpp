// Areeb Abid
// 260201015
// CS 07 B

// Ch Muhammad Nabeel Sadiq
// 260201074
// CS 07 A

#include "util.h"      // course helper library (drawing text, squares, colours)
#include <iostream>    // console output (cout)
#include <fstream>     // reading and writing files
#include <cstdlib>     // rand() and exit()
#include <string>      // string type
#include <cmath>       // floor, fabs, hypot
#include <algorithm>   // min, max, swap
#include <FreeImage.h> // loads picture files
#include <map>         // used to store loaded pictures

using namespace std;

const int ROWS = 20;    // number of rows on the board
const int COLS = 20;    // number of columns on the board
const int CELL = 40;    // size of one cell in pixels
const int BOARD_X = 20; // x of the board's left edge
const int BOARD_Y = 20; // y of the board's bottom edge

const int VIEW_W = 1020;                         // drawing area width (board + side panel)
const int VIEW_H = 840;                          // drawing area height
const int WINDOW_H = 1000;                       // starting window height
const int WINDOW_W = WINDOW_H * VIEW_W / VIEW_H; // width that keeps the same proportions

int board[ROWS][COLS];                          // the map: 0 road, 1 building, 2 tree
const int NUM_BLOCKED = ROWS * COLS * 28 / 100; // 28% of cells are not road
const int TREE_CHANCE = 40;                     // % chance a blocked cell becomes a tree

int screen = 0;           // 0 menu, 1 scores, 2 taxi choice, 3 name, 4 game, 5 game over
string playerName = "";   // name typed by the player
bool isYellowTaxi = true; // true = yellow taxi, false = red
int score = 0;            // current score
int drops = 0;            // passengers delivered
int ticks = 0;            // timer ticks passed (10 per second)

float taxiX = BOARD_X;                     // taxi position in pixels (left edge)
float taxiY = BOARD_Y + (ROWS - 1) * CELL; // taxi position in pixels (bottom edge)
int taxiRow = 0;                           // taxi's current row
int taxiCol = 0;                           // taxi's current column
bool hasPassenger = false;                 // is someone in the taxi?
int pickupRow = -1;                        // where the passenger was picked up (-1 = none)
int pickupCol = -1;
int destRow = -1; // where the passenger wants to go
int destCol = -1;

const int NUM_PASS = 4;   // number of passenger slots
int passRow[NUM_PASS];    // row of each passenger
int passCol[NUM_PASS];    // column of each passenger
bool passAlive[NUM_PASS]; // true while the passenger is waiting on the map
const int NUM_LOOKS = 5;  // number of passenger pictures
int passLook[NUM_PASS];   // which picture each passenger uses
int carriedLook = 1;      // picture of the passenger in the taxi

int numCars = 0;           // how many cars exist (grows during the game)
int *carRow = nullptr;     // target row of each car (dynamic array)
int *carCol = nullptr;     // target column of each car
float *carX = nullptr;     // pixel x of each car
float *carY = nullptr;     // pixel y of each car
int *carBehind = nullptr;  // direction while taxi is behind the car (-1 = not)
const int HIT_SIZE = 22;   // how close two objects must be to collide
bool *carHit = nullptr;    // stops one crash being counted many times
bool passHit[NUM_PASS];    // same, for passengers
bool touchingTree = false; // same, for trees
int carLevel = 0;          // raises car speed as the game goes on
bool debugNoCrash = false; // TEMP: press G to ignore car crashes

const int DIR_ROW[4] = {-1, 0, 1, 0}; // row change for up, left, down, right
const int DIR_COL[4] = {0, -1, 0, 1}; // column change for up, left, down, right
int *carDir = nullptr;                // direction of each car (-1 = not moving yet)
const int NUM_CAR_LOOKS = 3;          // number of car pictures
int *carLook = nullptr;               // which picture each car uses
int taxiDir = 3;                      // taxi direction (starts facing right)

string topNames[5]; // leaderboard names
int topScores[5];   // leaderboard scores
int topCount = 0;   // how many leaderboard entries are filled

// ----- Coordinate conversion -----
int colToX(int c);   // column number -> x pixel of that cell
int rowToY(int r);   // row number -> y pixel of that cell
int xToCol(float x); // x pixel -> nearest column
int yToRow(float y); // y pixel -> nearest row

// ----- Checking what is on a cell -----
bool isRoad(int r, int c);                                                                                                  // true if the cell is inside the board and is road
bool isTree(int r, int c);                                                                                                  // true if the cell has a tree
bool isCar(int r, int c, int count);                                                                                        // true if one of the first 'count' cars is on the cell
bool isPassenger(int r, int c, int count = NUM_PASS);                                                                       // true if a waiting passenger is on the cell
void pickFreeRoad(int &r, int &c, bool avoidCars, bool avoidPass, int carCount, int passCount, int exR = -1, int exC = -1); // picks a random empty road cell

// ----- High scores -----
void loadScores(); // reads the top 5 from the file
void saveScore();  // adds the current score to the top 5 and writes the file

// ----- Setup and memory -----
void generateBoard();                  // builds a random city map
void startNewGame();                   // resets everything for a new round
void addCar();                         // adds one more car to the game
void growArray(int *&arr, int size);   // makes an int array one element bigger
void growArray(float *&arr, int size); // makes a float array one element bigger
void growArray(bool *&arr, int size);  // makes a bool array one element bigger
void freeCars();                       // deletes all car arrays

// ----- Collisions and scoring -----
bool isTouching(float x1, float y1, float x2, float y2, int size);               // true if two objects overlap
bool isCloser(float newX, float newY, float oldX, float oldY, float x, float y); // true if a move gets nearer to (x, y)
void crashWithCar(int i);                                                        // applies the penalty for hitting car i
bool taxiCrashes(float nx, float ny);                                            // true if moving the taxi there would hit something
void releaseHits();                                                              // lets things be hit again once the taxi moves away
void checkOvertakes();                                                           // gives a point for passing a car

// ----- Movement -----
void moveTaxiPixels(float dx, float dy); // tries to move the taxi by (dx, dy)

bool isOpenForCar(int r, int c);             // true if a car may drive onto the cell
int chooseCarDirection(int i);               // decides where car i goes next
bool runsIntoTaxi(int i, int d, float step); // true if car i would drive into the taxi
bool turnAway(int i, float step);            // finds car i a new way after it meets the taxi
void moveCars();                             // moves every car by one step

// ----- Keyboard input -----
void NonPrintableKeys(int key, int x, int y);        // arrow keys
void PrintableKeys(unsigned char key, int x, int y); // normal keys (menus, space, etc.)

// ----- Timer and window -----
void Timer(int unused);           // game loop, runs every 100 ms
void SetCanvasSize(int w, int h); // sets up 2D drawing coordinates
void Reshape(int w, int h);       // keeps proportions when the window is resized

// ----- Drawing -----
void drawCar(int i);         // draws car i
void drawTaxi();             // draws the player's taxi
void drawTree(int x, int y); // draws a tree at a pixel position
void drawGame();             // draws the board and side panel
void GameDisplay();          // draws whichever screen is active

// -- -- -- -- -- -- -- -- -- -- DO NOT TOUCH -- -- -- -- -- -- -- -- -- --
// LIBARY FUNCTIONS THAT I TOOK FROM THE INTERNET (i asked for permission from sir)
struct Sprite;                                                                                      // a loaded image (defined at the bottom)
Sprite getSprite(const string &name);                                                               // loads an asset once, then reuses it
void drawImage(const string &name, float x, float y, float w, float h);                             // draws an image stretched to w x h
void drawImageFit(const string &name, float x, float y, float w, float h, float rotation = 0);      // draws an image without distorting it
bool hasImage(const string &name);                                                                  // true if the asset loaded
Sprite LoadSprite(const string &path, bool smooth = true);                                          // reads an image file into an OpenGL texture
void DrawSpriteSized(const Sprite &s, float x, float y, float width, float height, float rotation); // draws a sprite at a given size
void DrawSprite(const Sprite &s, float x, float y, float rotation, float scale);                    // draws a sprite at a scale
void DrawSprite(const string &path, float x, float y, float rotation, float scale);                 // same, but takes a file path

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

// Picks a road cell and returns it through r and c.
// It never picks the start cell (0, 0) or the excluded cell (exR, exC) on random tries,
// and can also avoid cars and passengers.
// If 500 random tries fail, it takes the first road cell that is not excluded.
void pickFreeRoad(int &r, int &c, bool avoidCars, bool avoidPass,
                  int carCount, int passCount, int exR, int exC)
{
    for (int attempt = 0; attempt < 500; attempt++) // limited tries, so it can't loop forever
    {
        r = rand() % ROWS; // random row
        c = rand() % COLS; // random column

        if (!isRoad(r, c) || (r == 0 && c == 0) || (r == exR && c == exC))
        {
            continue; // cell not allowed, try another
        }
        if (avoidCars && isCar(r, c, carCount))
        {
            continue; // cell not allowed, try another
        }
        if (avoidPass && isPassenger(r, c, passCount))
        {
            continue; // cell not allowed, try another
        }
        return; // found a good cell
    }

    for (int rr = 0; rr < ROWS; rr++) // backup: scan the whole board
    {
        for (int cc = 0; cc < COLS; cc++)
        {
            if (isRoad(rr, cc) && !(rr == exR && cc == exC))
            {
                r = rr;
                c = cc;
                return; // found a good cell
            }
        }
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

// Same as above, for a float array.
void growArray(float *&arr, int size)
{
    float *bigger = new float[size + 1]; // new array with one extra slot
    for (int i = 0; i < size; i++)
        bigger[i] = arr[i]; // copy old values
    delete[] arr;           // free the old memory
    arr = bigger;           // point to the new array
}

// Same as above, for a bool array.
void growArray(bool *&arr, int size)
{
    bool *bigger = new bool[size + 1]; // new array with one extra slot
    for (int i = 0; i < size; i++)
        bigger[i] = arr[i]; // copy old values
    delete[] arr;           // free the old memory
    arr = bigger;           // point to the new array
}

// Frees all car arrays, sets the pointers to nullptr and resets the car count.
void freeCars()
{
    delete[] carRow; // release each dynamic array
    delete[] carCol;
    delete[] carX;
    delete[] carY;
    delete[] carBehind;
    delete[] carHit;
    delete[] carDir;
    delete[] carLook;
    carRow = carCol = carBehind = carDir = carLook = nullptr; // avoid dangling pointers
    carX = carY = nullptr;
    carHit = nullptr;
    numCars = 0; // no cars left
}

// Starts a fresh round: new map, score and timer reset, taxi back at the top left,
// 4 new cars and 4 new passengers.
void startNewGame()
{
    generateBoard(); // make a new map
    for (int i = 0; i < NUM_PASS; i++)
        passAlive[i] = false; // remove old passengers

    score = 0; // reset the counters
    drops = 0;
    touchingTree = false;
    for (int i = 0; i < NUM_PASS; i++)
        passHit[i] = false; // clear crash flags
    ticks = 0;
    taxiRow = 0;
    taxiCol = 0;
    taxiX = (float)colToX(taxiCol); // put the taxi on the top-left cell
    taxiY = (float)rowToY(taxiRow);
    hasPassenger = false; // taxi starts empty
    pickupRow = -1;
    pickupCol = -1;
    destRow = -1;
    destCol = -1;
    carLevel = 0;
    taxiDir = 3;

    freeCars(); // delete cars from the last game
    for (int i = 0; i < 4; i++)
        addCar(); // start with 4 cars

    for (int i = 0; i < NUM_PASS; i++)
    {
        passAlive[i] = false;                                                // remove old passengers
        pickFreeRoad(passRow[i], passCol[i], true, true, numCars, NUM_PASS); // choose a spot
        passAlive[i] = true;                                                 // passenger is now waiting
        passLook[i] = rand() % NUM_LOOKS + 1;                                // random picture
    }
}

// Grows every car array by one and sets up the new car on a free road cell
// with a random picture and no direction yet (-1).
void addCar()
{
    growArray(carRow, numCars); // make room in every car array
    growArray(carCol, numCars);
    growArray(carX, numCars);
    growArray(carY, numCars);
    growArray(carBehind, numCars);
    growArray(carHit, numCars);
    growArray(carDir, numCars);
    growArray(carLook, numCars);

    pickFreeRoad(carRow[numCars], carCol[numCars], true, true, numCars, NUM_PASS); // empty spawn cell
    carX[numCars] = (float)colToX(carCol[numCars]);                                // convert cell to pixels
    carY[numCars] = (float)rowToY(carRow[numCars]);
    carBehind[numCars] = -1;                       // no overtake in progress
    carHit[numCars] = false;                       // not crashed
    carDir[numCars] = -1;                          // no direction yet
    carLook[numCars] = rand() % NUM_CAR_LOOKS + 1; // random picture
    numCars++;                                     // count the new car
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
    cout << "crash with car " << i << endl; // debug
    if (debugNoCrash)
        return;
    if (!carHit[i]) // only penalise a new crash
    {
        score -= isYellowTaxi ? 2 : 3; // yellow loses 2, red loses 3
        carHit[i] = true;              // remember it was counted
    }
    carBehind[i] = -1; // crashing cancels the overtake
}

// Checks whether moving the taxi to (nx, ny) would hit a car or a passenger.
// Applies the penalty (5 for a passenger) and returns true if the move must be stopped.
bool taxiCrashes(float nx, float ny)
{
    bool crashed = false; // assume the way is clear

    for (int i = 0; i < numCars; i++) // check every car
    {
        if (isTouching(nx, ny, carX[i], carY[i], HIT_SIZE) &&
            isCloser(nx, ny, taxiX, taxiY, carX[i], carY[i]))
        {
            crashWithCar(i); // apply the penalty
            crashed = true;  // block this move
        }
    }

    for (int i = 0; i < NUM_PASS; i++) // check every passenger
    {
        float px = (float)colToX(passCol[i]);
        float py = (float)rowToY(passRow[i]);

        if (passAlive[i] && isTouching(nx, ny, px, py, HIT_SIZE) &&
            isCloser(nx, ny, taxiX, taxiY, px, py))
        {
            if (!passHit[i]) // only penalise once
            {
                score -= 5; // hitting a person costs 5
                passHit[i] = true;
            }
            crashed = true; // block this move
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
            carHit[i] = false; // far enough away, can be hit again
        }
    }
    for (int i = 0; i < NUM_PASS; i++)
    {
        if (!isTouching(taxiX, taxiY, colToX(passCol[i]), rowToY(passRow[i]), HIT_SIZE + 14))
        {
            passHit[i] = false; // same for the passenger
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
        int d = carDir[i]; // the car's direction
        if (d == -1)       // car has not moved yet
        {
            continue;
        }

        float gapX = taxiX - carX[i];                             // horizontal distance from car to taxi
        float gapY = taxiY - carY[i];                             // vertical distance from car to taxi
        float ahead = gapX * DIR_COL[d] - gapY * DIR_ROW[d];      // positive = taxi is in front
        float side = fabs(gapX * DIR_ROW[d] + gapY * DIR_COL[d]); // sideways distance

        bool turned = carBehind[i] != -1 && carBehind[i] != d; // car changed direction
        bool reversing = taxiDir == (d + 2) % 4;               // taxi going the opposite way

        if (turned || reversing || side > CELL * 1.5f || ahead < -4 * CELL)
        {
            carBehind[i] = -1;
        }
        else if (taxiDir == d && ahead <= -HIT_SIZE) // step 1: taxi is behind the car
        {
            carBehind[i] = d;
        }
        else if (taxiDir == d && ahead >= HIT_SIZE && carBehind[i] == d) // step 2: now in front
        {
            score += 1; // overtake complete
            carBehind[i] = -1;
        }
    }
}

// Tries to move the taxi by (dx, dy). The move is refused if it leaves the board,
// enters a building or tree (trees cost points), or hits a car or passenger.
// Otherwise it updates the position and direction, then checks hits and overtakes.
void moveTaxiPixels(float dx, float dy)
{
    float nx = taxiX + dx; // proposed new x
    float ny = taxiY + dy; // proposed new y

    float margin = 10.0f; // shrinks the hitbox so turning is easier
    float left = nx + margin;
    float right = nx + CELL - margin;
    float bottom = ny + margin;
    float top = ny + CELL - margin;

    int cMin = max(0, min(COLS - 1, (int)floor((left - BOARD_X) / CELL)));              // leftmost column touched
    int cMax = max(0, min(COLS - 1, (int)floor((right - BOARD_X) / CELL)));             // rightmost column touched
    int rTop = max(0, min(ROWS - 1, ROWS - 1 - (int)floor((top - BOARD_Y) / CELL)));    // highest row touched
    int rBot = max(0, min(ROWS - 1, ROWS - 1 - (int)floor((bottom - BOARD_Y) / CELL))); // lowest row touched

    bool blocked = left < BOARD_X || right > BOARD_X + COLS * CELL || // is it off the board?
                   bottom < BOARD_Y || top > BOARD_Y + ROWS * CELL;
    for (int r = rTop; r <= rBot && !blocked; r++)
    {
        for (int c = cMin; c <= cMax && !blocked; c++)
        {
            if (!isRoad(r, c)) // building or tree in the way
            {
                blocked = true;
            }
        }
    }

    if (blocked)
    {
        bool hitsTree = false; // trees cost points, buildings don't
        for (int r = rTop; r <= rBot; r++)
            for (int c = cMin; c <= cMax; c++)
                if (isTree(r, c))
                    hitsTree = true;

        if (hitsTree && !touchingTree) // only penalise the first touch
        {
            score -= isYellowTaxi ? 4 : 2; // yellow loses 4, red loses 2
            touchingTree = true;
        }
        return; // cancel the move
    }

    if (taxiCrashes(nx, ny)) // car or passenger in the way
    {
        return; // cancel the move
    }

    touchingTree = false; // moved freely, reset tree flag

    taxiX = nx; // accept the move
    taxiY = ny;
    taxiRow = yToRow(taxiY); // update the cell position
    taxiCol = xToCol(taxiX);

    if (dy > 0) // work out which way the taxi faces
        taxiDir = 0;
    else if (dx < 0)
        taxiDir = 1;
    else if (dy < 0)
        taxiDir = 2;
    else
        taxiDir = 3;

    releaseHits();    // reset old crash flags
    checkOvertakes(); // see if a car was passed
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
    int back = (carDir[i] == -1) ? -1 : (carDir[i] + 2) % 4; // opposite of current direction
    int options[4];                                          // directions the car can take
    int count = 0;                                           // number of options found

    for (int d = 0; d < 4; d++) // try all 4 directions
    {
        if (d != back && isOpenForCar(carRow[i] + DIR_ROW[d], carCol[i] + DIR_COL[d]))
        {
            options[count] = d; // save this direction
            count++;
        }
    }

    if (count == 0) // dead end or blocked
    {
        if (back != -1 && isOpenForCar(carRow[i] + DIR_ROW[back], carCol[i] + DIR_COL[back]))
        {
            return back; // turn around
        }
        for (int d = 0; d < 4; d++) // try all 4 directions
        {
            if (isRoad(carRow[i] + DIR_ROW[d], carCol[i] + DIR_COL[d]))
            {
                return d; // last resort: any road, even with a passenger
            }
        }
        return -1; // completely stuck
    }

    int job = i % 4; // TODO: tune how aggressive chasers are
    if (job >= 2)
    {
        return options[rand() % count]; // random driver
    }

    int targetRow = taxiRow; // chasers aim at the taxi
    int targetCol = taxiCol;

    if (false) // experiment: corner break disabled while testing the chase
    {
        targetRow = (job == 0) ? 0 : ROWS - 1; // top or bottom corner
        targetCol = COLS - 1;
    }
    else if (job == 1) // ambusher
    {
        targetRow += 4 * DIR_ROW[taxiDir]; // aim 4 cells ahead of the taxi
        targetCol += 4 * DIR_COL[taxiDir];
    }

    int best = options[0];     // best direction so far
    int bestDistance = 100000; // starts very large

    for (int k = 0; k < count; k++) // test each option
    {
        int rowGap = carRow[i] + DIR_ROW[options[k]] - targetRow;
        int colGap = carCol[i] + DIR_COL[options[k]] - targetCol;
        int distance = rowGap * rowGap + colGap * colGap; // squared distance to the target

        if (distance < bestDistance) // closer than before?
        {
            bestDistance = distance;
            best = options[k];
        }
    }
    return best; // direction that gets nearest
}

// True if moving car i by 'step' in direction d would push it into the taxi.
bool runsIntoTaxi(int i, int d, float step)
{
    float nx = carX[i] + DIR_COL[d] * step; // car's next x
    float ny = carY[i] - DIR_ROW[d] * step; // car's next y (minus: rows go downward)
    return isTouching(nx, ny, taxiX, taxiY, HIT_SIZE) &&
           isCloser(nx, ny, carX[i], carY[i], taxiX, taxiY);
}

// Called when the taxi is in car i's way. If the car is between two cells it
// reverses; if it has not left its cell yet it picks another direction.
// Returns false if there is no way to go.
bool turnAway(int i, float step)
{
    carRow[i] -= DIR_ROW[carDir[i]]; // go back to the previous target cell
    carCol[i] -= DIR_COL[carDir[i]];

    if (carX[i] != colToX(carCol[i]) || carY[i] != rowToY(carRow[i])) // car is between two cells
    {
        carDir[i] = (carDir[i] + 2) % 4; // reverse
        return true;
    }

    for (int attempt = 0; attempt < 2; attempt++) // second try ignores passengers
    {
        for (int d = 0; d < 4; d++)
        {
            int r = carRow[i] + DIR_ROW[d]; // neighbouring cell
            int c = carCol[i] + DIR_COL[d];
            bool open = (attempt == 0) ? isOpenForCar(r, c) : isRoad(r, c);

            if (d != carDir[i] && open && !runsIntoTaxi(i, d, step))
            {
                carDir[i] = d; // take this new direction
                carRow[i] = r;
                carCol[i] = c;
                return true;
            }
        }
    }
    return false; // no way out, car waits
}

// Moves every car towards its target cell (carRow, carCol). When it arrives it
// chooses a new direction. Speed depends on the taxi colour and the level.
void moveCars()
{
    float speed = (isYellowTaxi ? 5.0f : 4.0f) + carLevel * 0.5f; // pixels per tick

    for (int i = 0; i < numCars; i++) // move each car
    {
        float step = speed;                                                                // distance left to move this tick
        float gap = fabs(colToX(carCol[i]) - carX[i]) + fabs(rowToY(carRow[i]) - carY[i]); // distance to target cell

        if (gap <= step) // car reaches its cell this tick
        {
            carX[i] = (float)colToX(carCol[i]);
            carY[i] = (float)rowToY(carRow[i]);
            step -= gap; // use up that part of the movement

            int next = chooseCarDirection(i); // decide where to go next
            if (next == -1)
            {
                continue;
            }
            carDir[i] = next;
            carRow[i] += DIR_ROW[carDir[i]];
            carCol[i] += DIR_COL[carDir[i]];
        }

        if (runsIntoTaxi(i, carDir[i], step)) // taxi is in the way
        {
            crashWithCar(i);
            if (!turnAway(i, speed)) // try another direction
            {
                continue;
            }
            float left = fabs(colToX(carCol[i]) - carX[i]) + fabs(rowToY(carRow[i]) - carY[i]); // distance to new target
            step = min(speed, left);                                                            // don't overshoot it
        }

        carX[i] += DIR_COL[carDir[i]] * step; // move horizontally
        carY[i] -= DIR_ROW[carDir[i]] * step; // move vertically
    }
}

// GLUT callback for the arrow keys. Moves the taxi during gameplay only;
// the yellow taxi moves further per key press.
void NonPrintableKeys(int key, int x, int y)
{
    if (screen != 4) // arrows only work in the game
    {
        return;
    }

    float step = isYellowTaxi ? 12.0f : 8.0f; // pixels per key press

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

    glutPostRedisplay(); // redraw the screen
}

// GLUT callback for normal keys. ESC exits; other keys depend on the screen:
// 0 menu, 1 leaderboard, 2 taxi choice, 3 name entry, 4 game, 5 game over.
// In the game, SPACE picks up a nearby passenger or drops them at the destination.
void PrintableKeys(unsigned char key, int x, int y)
{
    if (key == 27) // ESC key
    {
        exit(0); // close the game
    }

    if (key == 'g' && screen == 4)
        debugNoCrash = !debugNoCrash; // TEMP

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
    else if (screen == 4 && key == ' ') // space in game: pick up / drop
    {
        float taxiCenterX = taxiX + CELL * 0.5f; // middle of the taxi
        float taxiCenterY = taxiY + CELL * 0.5f;

        if (!hasPassenger) // try to pick someone up
        {
            for (int i = 0; i < NUM_PASS; i++)
            {
                float px = colToX(passCol[i]) + CELL * 0.5f;
                float py = rowToY(passRow[i]) + CELL * 0.5f;
                float dist = hypot(taxiCenterX - px, taxiCenterY - py); // distance to passenger

                if (passAlive[i] && dist <= CELL * 1.4f) // close enough
                {
                    pickupRow = passRow[i];
                    pickupCol = passCol[i];
                    carriedLook = passLook[i]; // remember their picture
                    passAlive[i] = false;      // remove them from the map
                    hasPassenger = true;
                    pickFreeRoad(destRow, destCol, false, true, numCars, NUM_PASS, pickupRow, pickupCol); // choose destination
                    break;                                                                                // spawn only one
                }
            }
        }
        else
        {
            float dx = colToX(destCol) + CELL * 0.5f;
            float dy = rowToY(destRow) + CELL * 0.5f;
            float dist = hypot(taxiCenterX - dx, taxiCenterY - dy); // distance to destination

            if (dist <= CELL * 0.85f) // close enough to drop off
            {
                hasPassenger = false;
                score += 10; // reward for delivery
                drops++;

                if (drops % 2 == 0) // every 2nd delivery gets harder
                {
                    addCar();   // one more car
                    carLevel++; // and faster cars
                }

                for (int i = 0; i < NUM_PASS; i++)
                {
                    if (!passAlive[i]) // reuse the empty passenger slot
                    {
                        pickFreeRoad(passRow[i], passCol[i], true, true, numCars, NUM_PASS,
                                     taxiRow, taxiCol);
                        passAlive[i] = true;
                        passHit[i] = false;
                        passLook[i] = rand() % NUM_LOOKS + 1;
                        break; // spawn only one
                    }
                }
            }
        }
    }
    else if (screen == 5 && (key == 'm' || key == 'M')) // game over: back to menu
    {
        screen = 0;
    }

    glutPostRedisplay();
}

// Game loop, called every 100 ms. During gameplay it moves the cars and counts time.
// After 1800 ticks (about 180 s) it saves the score and shows the end screen.
void Timer(int unused)
{
    if (screen == 4) // only run while playing
    {
        ticks++; // count time

        moveCars();    // update traffic
        releaseHits(); // reset crash flags

        if (ticks >= 1800) // time is up
        {
            saveScore(); // store the result
            screen = 5;  // show game over
        }
    }

    glutPostRedisplay();
    glutTimerFunc(100, Timer, 0); // call again in 100 ms
}

// Sets a 2D projection with (0, 0) at the bottom left and size w x h.
void SetCanvasSize(int w, int h)
{
    glMatrixMode(GL_PROJECTION); // edit the projection
    glLoadIdentity();            // reset it
    glOrtho(0, w, 0, h, -1, 1);  // 2D view in pixel units
    glMatrixMode(GL_MODELVIEW);  // back to drawing mode
    glLoadIdentity();            // reset it
}

// Called when the window is resized. Scales the view without stretching it
// and centres it in the window.
void Reshape(int w, int h)
{
    float scale = min((float)w / VIEW_W, (float)h / VIEW_H); // largest scale that fits
    int width = (int)(VIEW_W * scale);
    int height = (int)(VIEW_H * scale);

    glViewport((w - width) / 2, (h - height) / 2, width, height); // centre the picture
    SetCanvasSize(VIEW_W, VIEW_H);
}

// Draws car i, rotated to face its direction.
void drawCar(int i)
{
    int dir = (carDir[i] == -1) ? 0 : carDir[i]; // face up if not moving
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
    int look = (x / CELL + y / CELL) % 3 + 1; // picture number 1 to 3
    drawImageFit("tree-" + to_string(look) + ".png", x, y, CELL - 2, CELL - 2);
}

// Draws the gameplay screen: map, destination square, passengers, cars, taxi,
// and the side panel with score, time and the current passenger.
void drawGame()
{
    for (int r = 0; r < ROWS; r++) // draw the map row by row
    {
        for (int c = 0; c < COLS; c++)
        {
            drawImage("sand.png", colToX(c), rowToY(r), CELL, CELL); // ground under every cell
            if (board[r][c] == 1)                                    // building
            {
                drawImage("building-" + to_string((r + c) % 3 + 1) + ".png",
                          colToX(c), rowToY(r), CELL, CELL);
            }
            if (board[r][c] == 2) // tree
            {
                drawTree(colToX(c), rowToY(r));
            }
        }
    }

    if (hasPassenger) // things shown only with a passenger
    {
        DrawSquare(colToX(destCol), rowToY(destRow), CELL - 1, colors[LIME_GREEN]); // destination marker
    }

    for (int i = 0; i < NUM_PASS; i++)
    {
        if (passAlive[i]) // only waiting passengers
        {
            drawImageFit("passenger-" + to_string(passLook[i]) + ".png",
                         colToX(passCol[i]), rowToY(passRow[i]), CELL, CELL);
        }
    }

    for (int i = 0; i < numCars; i++)
    {
        drawCar(i); // draw each car
    }

    drawTaxi(); // drawn last so it is on top

    int secLeft = max(0, 180 - ticks / 10); // seconds remaining
    DrawString(840, 760, "Score: " + to_string(score), colors[GREEN]);
    DrawString(840, 720, "Time: " + to_string(secLeft) + "s", colors[CYAN]);
    DrawString(840, 680, "Drops: " + to_string(drops), colors[WHITE]);
    DrawString(840, 640, "Cars: " + to_string(numCars), colors[WHITE]);
    DrawString(840, 580, "Pick / Drop:", colors[YELLOW]);
    drawImageFit("space-bar.png", 840, 510, 160, 60);

    DrawString(840, 300, "ticks " + to_string(ticks), colors[WHITE]); // debug

    if (hasPassenger) // things shown only with a passenger
    {
        DrawString(840, 470, "Passenger:", colors[WHITE]);
        drawImageFit("pfp-" + to_string(carriedLook) + ".png", 840, 340, 120, 120);
    }
}

// GLUT display callback. Clears the window and draws the current screen.
// A score of 100 or more counts as a win.
void GameDisplay()
{
    glClearColor(0.1, 0.1, 0.1, 1); // dark grey background
    glClear(GL_COLOR_BUFFER_BIT);   // wipe the last frame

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
        drawImageFit("yellow-taxi.png", 600, 470, 60, 60);
        drawImageFit("red-taxi.png", 600, 410, 60, 60);
    }
    else if (screen == 3) // name entry
    {
        DrawString(360, 550, "ENTER NAME: " + playerName + "_", colors[WHITE]);
        DrawString(360, 480, "Press ENTER to start", colors[CYAN]);
    }
    else if (screen == 4) // gameplay
    {
        drawGame();
    }
    else if (screen == 5) // game over
    {
        DrawString(380, 550, score >= 100 ? "YOU WIN!" : "GAME OVER", colors[YELLOW]);
        DrawString(380, 490, "Score: " + to_string(score), colors[WHITE]);
        DrawString(380, 430, "Press M for Menu", colors[CYAN]);
    }

    glutSwapBuffers(); // show the finished frame
}

// Program entry point: seeds the random numbers, loads high scores,
// creates the window, registers the callbacks and starts the GLUT loop.
int main(int argc, char *argv[])
{
    InitRandomizer(); // seed random numbers
    atexit(freeCars); // free memory when the program ends
    loadScores();

    glutInit(&argc, argv);                        // start GLUT
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA); // double buffering, no flicker
    glutInitWindowSize(WINDOW_W, WINDOW_H);
    glutInitWindowPosition(100, 30);
    glutCreateWindow("Rush Hour");

    glutDisplayFunc(GameDisplay);      // drawing function
    glutReshapeFunc(Reshape);          // resize function
    glutSpecialFunc(NonPrintableKeys); // arrow keys
    glutKeyboardFunc(PrintableKeys);   // other keys
    glutTimerFunc(100, Timer, 0);      // start the game loop

    glutMainLoop(); // wait for events forever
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

    FREE_IMAGE_FORMAT fmt = FreeImage_GetFileType(path.c_str(), 0); // detect type from contents
    if (fmt == FIF_UNKNOWN)
        fmt = FreeImage_GetFIFFromFilename(path.c_str()); // else guess from the extension
    if (fmt == FIF_UNKNOWN || !FreeImage_FIFSupportsReading(fmt))
    {
        cout << "LoadSprite: can't read '" << path << "'" << endl;
        return s;
    }

    FIBITMAP *raw = FreeImage_Load(fmt, path.c_str()); // read the file
    if (!raw)
    {
        cout << "LoadSprite: failed to load '" << path << "'" << endl;
        return s;
    }
    FIBITMAP *bmp = FreeImage_ConvertTo32Bits(raw); // add transparency channel
    FreeImage_Unload(raw);                          // free the original

    s.w = FreeImage_GetWidth(bmp);
    s.h = FreeImage_GetHeight(bmp);

    glGenTextures(1, &s.id);            // create a texture
    glBindTexture(GL_TEXTURE_2D, s.id); // select it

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

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);               // pixel rows are tightly packed
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, s.w, s.h, 0, // send pixels to the graphics card
                 GL_BGRA, GL_UNSIGNED_BYTE, FreeImage_GetBits(bmp));

    FreeImage_Unload(bmp); // no longer needed in memory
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

    float px = floorf(x + 0.5f); // snap to whole pixels (sharper)
    float py = floorf(y + 0.5f);
    if (((int)width & 1) && rotation == 0)
        px += 0.5f;
    if (((int)height & 1) && rotation == 0)
        py += 0.5f;

    float hw = width / 2.0f; // half width
    float hh = height / 2.0f;

    glEnable(GL_TEXTURE_2D); // turn textures on
    glEnable(GL_BLEND);      // allow transparency
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBindTexture(GL_TEXTURE_2D, s.id);
    glColor4f(1, 1, 1, 1);

    glPushMatrix();               // save current transform
    glTranslatef(px, py, 0);      // move to the sprite's centre
    glRotatef(rotation, 0, 0, 1); // rotate it
    glBegin(GL_QUADS);            // draw a rectangle with the image
    glTexCoord2f(0, 0);
    glVertex2f(-hw, -hh);
    glTexCoord2f(1, 0);
    glVertex2f(hw, -hh);
    glTexCoord2f(1, 1);
    glVertex2f(hw, hh);
    glTexCoord2f(0, 1);
    glVertex2f(-hw, hh);
    glEnd();
    glPopMatrix(); // restore transform

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D); // turn textures off again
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
