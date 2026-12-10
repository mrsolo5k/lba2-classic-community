#ifndef COUCHCTRL_H
#define COUCHCTRL_H

#include <SYSTEM/ADELINE_TYPES.H>

struct T_SETTING; /* SETTINGS.H; a pointer to a table needs no more */

/* Couch controls: the gamepad picks Twinsen's behaviour without the menu.
 *
 * The original switches behaviour from a menu (or F5-F8 on the keyboard), and
 * the behaviour button does that behaviour's move. With pad_couch on:
 *
 * - the right trigger is Sporty: he runs, and the behaviour button jumps.
 *   By default a press starts it and it ends when he stops walking; with
 *   pad_couch_run at 0 it lasts while the trigger is held;
 * - holding the left trigger is Aggressive: the behaviour button punches;
 * - the behaviour-menu button (LB by default) switches Discreet on and off,
 *   and it stays on;
 * - letting go of a trigger goes back to the home mode, Discreet when it is
 *   on and Normal otherwise.
 * - in Normal, the behaviour button jumps as Sporty's does: Normal's own
 *   move is the action button's anyway.
 *
 * With both triggers down, the one pressed last has the say. The triggers are
 * taken from the bindings while the setting is on, so whatever they were bound
 * to (forward and back by default) does not fire too. The mode icon shows
 * only when Discreet is switched, not on every trigger press.
 *
 * A change is made only when the triggers or the toggle change, so a
 * behaviour a scene's script sets stands until the player next asks for one.
 * Only the four everyday behaviours are touched: in the diving suit, with a
 * jetpack, the horn or the buggy, and wherever the game does not let the
 * behaviour change, the buttons do what they do without the setting. A
 * session recording does not carry the triggers, so a replay of such a
 * session diverges.
 *
 * An enhancement: off by default. Off, none of this runs. */

#define COUCH_RUN_TOGGLE_DEFAULT 1

/* pad_couch: 1 picks the behaviour from the triggers and the toggle. */
extern S32 CouchControls;
/* pad_couch_run: 1 = a right-trigger press runs until he stops walking (the
   stick back at centre) or the left trigger is pressed; 0 = runs while held. */
extern S32 CouchRunToggle;

/* The poll's hook, between the pad's poll and the bindings' fold: with the
   setting on, takes the triggers out of the bindings and keeps them here. */
extern void Couch_TakeTriggers(void);

/* The main loop's hook, where it handles the behaviour keys. With the setting
   on, sets the behaviour the triggers and the toggle ask for and returns TRUE,
   so the caller skips the behaviour menu; otherwise does nothing and returns
   FALSE. */
extern S32 Couch_Update(void);

/* The cfg key, the console cvar and the table, for the surfaces that serve
   every setting (CONFIG_FILE.CPP, CONSOLE_CMD.CPP). */
extern void Couch_ReadConfig(void);
extern void Couch_WriteConfig(void);
extern void Couch_RegisterCvars(void);
extern const T_SETTING *Couch_Settings(S32 *count);

#endif /* COUCHCTRL_H */
