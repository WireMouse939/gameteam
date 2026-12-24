#pragma once

#include <vector>

#include "../core/GameTypes.h"

// Member C - window, rendering, animation, and player interaction.
//
// Lifecycle:
//   openView()        -> creates and shows the window
//   draw(game)        -> redraws from a read-only snapshot of the game state
//   readAction()      -> waits for one player action and returns it to A
//   closeView()       -> destroys the window and releases GDI resources
//
// Hints and animations:
//   A calls showHint() after finding a recommended move.
//   A calls animateSwap() / animateCascade() while playing a move.  These
//   functions pump window messages so the window keeps repainting and can be
//   closed while an animation is running.
//
// Rankings:
//   A calls showRanking() whenever a mode's saved scores are (re)loaded.  The
//   view caches the list by initialMoves and displays the list matching the
//   current Game::initialMoves, so changing modes switches the visible list.
//
// The view never changes the board, score, movesLeft, or history.  It only
// reports what the player did.  A remains responsible for all game rules,
// including verifying swaps and deciding whether a mode change is allowed.

// Opens the game window.  Returns true when the window is ready.
bool openView();

// Redraws the window from game.  The argument is const because the view
// must not modify game.  A calls this after every state change.
void draw(const Game& game);

// Waits for the next recognized player action:
//   - the first click on a gem highlights it;
//   - the second click on another gem returns Swap with both coordinates;
//   - H returns Hint and M returns ChangeMode;
//   - the on-screen buttons return Undo / Restart / Quit;
//   - clicking the window close button also returns Quit.
// Coordinates are (row, column), with row taken from mouse y and column
// taken from mouse x.  Adjacency and swap legality are checked by A.
Action readAction();

// Destroys the window and releases fonts/other GDI resources.
void closeView();

// Highlights the two cells of a recommended swap.  The hint is stored
// separately from the player's own selected cell.  It is cleared by the next
// click, Undo, Restart, ChangeMode, Quit, or by a new hint request; pressing H
// does not clear the player's selected cell.  Passing an out-of-board cell
// clears the hint.
void showHint(Pos a, Pos b);

// Plays the swap of two adjacent cells for the old board snapshot before.
// accepted == true: the gems move to each other's cells.
// accepted == false: the gems move across and then bounce back.
// Non-adjacent coordinate pairs are ignored.  The function does not change any
// game state; A calls draw(game) after the animation sequence.
void animateSwap(const Board& before, Pos a, Pos b, bool accepted);

// Plays one cascade round: shrinking removed gems, then falling/refilled gems.
// The incoming round data comes from B through A.  The animation ends on
// round.after and shows the round number with round.points.  A calls
// draw(game) after all rounds have been played.
void animateCascade(const CascadeRound& round, int roundNumber);

// Supplies the saved ranking for one initialMoves mode.  The view stores the
// list by mode and displays it when the current Game uses that initialMoves.
// At most the first five entries are displayed; an empty list shows
// "No scores yet".
void showRanking(int initialMoves, const std::vector<int>& scores);
