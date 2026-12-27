<div align="center">

# 🚕 Rush Hour

**A top-down taxi game written in C++ with OpenGL and GLUT.**<br>
Pick up passengers, drop them off and dodge traffic before the 3 minutes run out.

<img src="assets/final/yellow-taxi.png" height="110" alt="Yellow taxi">&nbsp;&nbsp;&nbsp;
<img src="assets/final/red-taxi.png" height="110" alt="Red taxi">&nbsp;&nbsp;&nbsp;
<img src="assets/final/car-1.png" height="110" alt="Black car">
<img src="assets/final/car-2.png" height="110" alt="Green car">
<img src="assets/final/car-3.png" height="110" alt="Blue car">

</div>

## Screenshot

<p align="center">
  <img src="./screenshot.png" width="600" alt="Rush Hour gameplay">
</p>

## Features

- A new random city map every round
- Two taxis to choose from, or let the game pick
- Traffic that drives randomly, chases you or tries to cut you off
- Difficulty that rises as you deliver more passengers
- Top 5 leaderboard saved between sessions

## How to play

Drive next to a passenger and press **Space** to pick them up. Drive to the green square and press **Space** again to drop them off. Score **100 or more** in **180 seconds** to win.

### Passengers

<p align="center">
  <img src="assets/final/pfp-1.png" width="90" alt="Passenger 1">
  <img src="assets/final/pfp-2.png" width="90" alt="Passenger 2">
  <img src="assets/final/pfp-3.png" width="90" alt="Passenger 3">
  <img src="assets/final/pfp-4.png" width="90" alt="Passenger 4">
  <img src="assets/final/pfp-5.png" width="90" alt="Passenger 5">
</p>

### City

<p align="center">
  <img src="assets/final/building-1.png" width="90" alt="Building 1">
  <img src="assets/final/building-2.png" width="90" alt="Building 2">
  <img src="assets/final/building-3.png" width="90" alt="Building 3">&nbsp;&nbsp;
  <img src="assets/final/tree-1.png" height="60" alt="Cactus">
  <img src="assets/final/tree-3.png" height="60" alt="Flowering cactus">
</p>

## Controls

| Key | Action |
|---|---|
| Arrow keys | Drive |
| Space | Pick up or drop off a passenger |
| 1 / 2 / 3 | Choose menu options |
| Enter | Start the game after typing your name |
| Backspace | Delete a letter in your name |
| B | Leave the leaderboard |
| M | Return to the menu after a game |
| Esc | Quit |

## Scoring

| Event | Yellow taxi | Red taxi |
|---|:---:|:---:|
| Passenger delivered | +10 | +10 |
| Car overtaken | +1 | +1 |
| Hit a car | −2 | −3 |
| Hit a tree (cactus) | −4 | −2 |
| Hit a waiting passenger | −5 | −5 |

The yellow taxi is faster, but traffic is faster too when you drive it. Every second delivery adds a car and speeds up the traffic.

## Build and run

Run the game from the project folder, so that it can find `assets/final/`.

### Linux (Ubuntu / Debian)

```bash
sudo apt-get install g++ make freeglut3-dev libglew-dev libfreeimage-dev
make -f Makefile-linux clean
make -f Makefile-linux
./game
```

### Windows (MinGW-w64)

Install g++, make, freeglut, GLEW and FreeImage, then run:

```bash
mingw32-make clean
mingw32-make
./game.exe
```

## Project structure

```
.
├── game.cpp              # game logic and drawing
├── util.cpp, util.h      # course drawing library
├── CImg.h                # image library used by util
├── assets/final/         # game art
├── Makefile              # Windows build (same as Makefile-windows)
├── Makefile-linux        # Linux build
└── install-libraries.sh  # installs Linux libraries
```

## Authors

| Name | Roll number | Section |
|---|---|---|
| Areeb Abid | 260201015 | CS 07 B |
| Ch Muhammad Nabeel Sadiq | 260201074 | CS 07 A |
