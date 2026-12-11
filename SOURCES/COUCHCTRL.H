#ifndef COUCHCTRL_H
#define COUCHCTRL_H

#include <SYSTEM/ADELINE_TYPES.H>

struct T_SETTING; /* SETTINGS.H; a pointer to a table needs no more */

/* Couch controls: the gamepad picks Twinsen's behaviour without the menu.
 *
 * The original switches behaviour from a menu (or F5-F8 on the keyboard), and
 * the behaviour button does that behaviour's move. With pad_couch on:
 *
 * - the left stick's click (L3) is Sporty: he runs, and the behaviour button
 *   (X) jumps. By default a click starts it and it ends when he stops
 *   walking; with pad_couch_run at 0 it lasts while L3 is held;
 * - holding the left trigger is Aggressive: the behaviour button punches;
 * - B switches Discreet on and off, and it stays on; LB, the behaviour key,
 *   still opens the behaviour menu, which shows health, magic and money;
 * - letting go of L3 or the left trigger goes back to the home mode, Discreet
 *   when it is on and Normal otherwise;
 * - A jumps in all four, through Sporty for the jump alone, and the behaviour
 *   button (X) does each behaviour's own move: search and talk in Normal,
 *   jump in Sporty, punch in Aggressive, hide in Discreet;
 * - RB throws the magic ball (or the weapon in hand), as it does in the buggy
 *   and every other mode; the right trigger dodges; R3 recentres the camera.
 *
 * The triggers, L3, A, B and R3 are taken from the bindings while the hero walks in one of
 * the four, so whatever they were bound to does not fire too; the menus still
 * see them. Anywhere else in play (the buggy, the wagon, a suit, a jetpack,
 * the horn) they are the bindings' again: RT and LT drive the buggy.
 * The mode icon shows only when Discreet is switched, not on every press.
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
/* pad_couch_run: 1 = an L3 click runs until he stops walking (the
   stick back at centre) or the left trigger is pressed; 0 = runs while held. */
extern S32 CouchRunToggle;
/* pad_couch_settle: ms the hero stays in his stance after a jump lands, a run
   ends or a fight is let go, before the home behaviour comes back on his stance loop's first frame. */
extern S32 CouchHopSettle;

/* The poll's hook, between the pad's poll and the bindings' fold: with the
   setting on, takes the triggers out of the bindings and keeps them here. */
extern void Couch_TakeTriggers(void);
/* After the bindings' fold: adds the Input bits the couch layout gives the
   buttons it took (RT dodges, R3 recentres the camera). */
extern void Couch_AddInput(U32 *input);
/* Before the fold in every other poll: in a conversation (`inDialogue`) takes
   B out of the pad's keys, so it does nothing there. */
extern void Couch_TakeMenuKeys(S32 inDialogue);
/* The same for every other poll (menus, inventory, dialogue, holomap): A
   confirms and B goes back, on every screen but a conversation
   (`inDialogue`), where only Start skips. */
extern void Couch_MenuInput(U32 *input, S32 inDialogue);

/* What Couch_Update reads of the game, and what it asks of it. The caller
   fills it from the game's state and sets the behaviour it names, so this
   module needs none of the game's globals. */
typedef struct {
    U32 input;        /* in/out: Input. A jump adds the behaviour button */
    S32 comportement; /* Comportement */
    S32 canChange;    /* the F5-F8 keys' conditions: CF_COMPORTEMENT, a body,
                         not skating, MOVE_MANUAL */
    S32 settled;      /* no jump, punch or fall running (Jumping & 1023 clear,
                         ANIM_REPEAT, not FALLING): a new behaviour starts standing */
    S32 jumping;      /* Jumping & 1023: in a jump. Sporty's stride flag (1024)
                         is not one */
    S32 canHop;       /* not pushing, not on a ladder */
    S32 onFoot;       /* Move is MOVE_MANUAL: not in the buggy, the wagon or a
                         scripted move */
    S32 timeMs;       /* TimerRefHR */
    S32 loopStart;    /* his looping animation is at its loop's first frame */
    S32 setBehaviour; /* out: the behaviour to set this frame, or -1 */
    S32 showIcon;     /* out: show its icon, the toggle changed it */
} T_COUCH;

/* The main loop's hook, where it handles the behaviour keys. With the setting
   on, says the behaviour the triggers and the toggle ask for. The behaviour
   key (LB, Ctrl) still opens the menu, the one place health, magic and money
   show. */
extern void Couch_Update(T_COUCH *c);

/* After the behaviour menu closes, with what was picked: Normal or Discreet
   becomes the home behaviour (Discreet's toggle follows it), and Sporty or
   Aggressive, which the triggers hold, give way to it. Returns the behaviour
   to set, or -1 to leave the pick (a suit, the protopack, the horn ...). */
extern S32 Couch_MenuPicked(S32 comportement);

/* The cfg key, the console cvar and the table, for the surfaces that serve
   every setting (CONFIG_FILE.CPP, CONSOLE_CMD.CPP). */
extern void Couch_ReadConfig(void);
extern void Couch_WriteConfig(void);
extern void Couch_RegisterCvars(void);
extern const T_SETTING *Couch_Settings(S32 *count);

#endif /* COUCHCTRL_H */
