#ifndef TITLE_H
#define TITLE_H
/* Shows the cover art and waits for START (or A).  Returns 1 when the player chose to continue a saved
 * game, 0 for a new game.  Returns with the display off. */
unsigned char title_run(void);
#endif
