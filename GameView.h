#pragma once

#include "GameTypes.h"

// Member C - window, rendering, and mouse interaction.
//
// Lifecycle:
//   openView()  -> creates and shows the window
//   draw(game)  -> redraws from a read-only snapshot of the game state
//   readAction()-> waits for one player action and returns it to A
//   closeView() -> destroys the window and releases GDI resources
//
// The view never changes the board, score, or movesLeft.  It only reports
// what the player clicked.  A remains responsible for checking whether a
// swap is legal and for updating the game state.

// Opens the game window.  Returns true when the window is ready.
bool openView();

// Redraws the window from game.  The argument is const because the view
// must not modify game.  A calls this after every state change.
void draw(const Game& game);

// Waits for the next recognized player action:
//   - the first click on a gem highlights it;
//   - the second click on another gem returns Swap with both coordinates;
//   - the on-screen buttons return Undo / Restart / Quit;
//   - clicking the window close button also returns Quit.
// Coordinates are (row, column), with row taken from mouse y and column
// taken from mouse x.  Adjacency and swap legality are checked by A.
Action readAction();

// Destroys the window and releases fonts/other GDI resources.
void closeView();
