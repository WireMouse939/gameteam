#pragma once

#include <vector>

#include "../core/GameTypes.h"

// Member C - start menu, game screen, pause layer, result panel, input and
// animation.  The view never changes the game state, history, stats, or
// ranking files.  A owns all of those and passes a read-only ViewState in.
//
// Lifecycle:
//   openView()        -> creates and shows the window
//   draw(game, view)  -> redraws the page selected by view.screen
//   readAction()      -> waits for one action valid on the current page
//   closeView()       -> destroys the window and releases GDI resources
//
// Hints and animations:
//   showHint()        -> highlights two cells and the expected first-round count
//   animateSwap()     -> adjacent swap, with bounce-back when accepted is false
//   animateCascade()  -> shrink removed gems, then play falls/refills
//   animateReshuffle()-> show the no-move notice, then switch to the new board
//
// Rankings:
//   showRanking() caches top scores by initialMoves.  Menu pages use
//   view.selectedMoves; game pages use game.initialMoves.  C never saves scores.
//
// Notices:
//   showNotice() displays a modal, acknowledgeable message from A (for example
//   when saving a score failed).  It blocks until the player confirms; a window
//   close during the notice is kept as the next readAction() result (Quit).

// Opens the game window.  Returns true when the window is ready.
bool openView();

// Transitional interface retained for the old two-argument main loop.  It
// synthesizes a ViewState (Playing, or Result when movesLeft is zero).
void draw(const Game& game);

// Draws the page selected by view.screen.  The view never modifies game or view.
void draw(const Game& game, const ViewState& view);

// Waits for the next action valid on the current page and returns it to A.
// Menu: SelectMode / ChangeMode / Start / Quit.
// Playing: Swap / Hint / Undo / Pause / Restart / ChangeMode / Quit.
// Paused: Resume / Restart / BackToMenu (Confirmation is handled inside C).
// Result: Undo / Restart / BackToMenu / ChangeMode / Quit.
// Coordinates in Swap are (row, column).  A still verifies the swap rules.
Action readAction();

// Destroys the window and releases fonts/other GDI resources.
void closeView();

// Highlights a recommended swap and displays the expected first-round count.
// The default count is for the transitional call that has no count yet; the
// phase-three A passes findHint's firstCount explicitly.
void showHint(Pos a, Pos b, int firstCount = 0);

// Plays an adjacent swap using the old board.  accepted true moves the gems
// to each other's cells; false moves them across and then bounces them back.
// Non-adjacent coordinates are ignored.
void animateSwap(const Board& before, Pos a, Pos b, bool accepted);

// Plays one elimination round: removed gems shrink, then falls/refills are
// animated.  The round ends on round.after.  A calls draw(game, view) after all
// rounds have been played.
void animateCascade(const CascadeRound& round, int roundNumber);

// Shows the no-valid-move message, then switches from before to after.  C does
// not call matching, elimination, or random functions here.
void animateReshuffle(const Board& before, const Board& after);

// Stores the saved top-five scores for one step count.  The current page reads
// the list matching its selected/current step count.
void showRanking(int initialMoves, const std::vector<int>& scores);

// Shows a modal notice with the supplied text.  Blocks until the player clicks
// the confirm button (or closes the window).  showNotice() must not be called
// from inside another C callback.
void showNotice(const wchar_t* text);
