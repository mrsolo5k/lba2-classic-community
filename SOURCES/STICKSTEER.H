#ifndef STICKSTEER_H
#define STICKSTEER_H

#include <SYSTEM/ADELINE_TYPES.H>

struct T_SETTING; /* SETTINGS.H; a pointer to a table needs no more */

/* Stick steering: the gamepad's left stick points the way the hero walks.
 *
 * The original steers like a tank: up walks forward, left and right turn him
 * where he stands. With pad_steer on, a push of the left stick past the
 * deadzone instead names a direction on screen, and the hero turns toward it
 * and walks there. Indoors that is the isometric screen's own direction,
 * outdoors it is relative to where the camera looks. Up walks away from the
 * camera, down toward it; there is no walking backwards.
 *
 * Walking is still the animation's: speed is the behaviour's, as in the
 * original, and the stick only decides the direction. A push more than a
 * quarter-turn and a half behind the hero turns him on the spot before he
 * walks, so a full reversal does not swing him round in a wide arc.
 *
 * Outdoors the camera follows the hero, so steering by where it looks while it
 * turns to look where he walks would chase itself. The camera's direction is
 * therefore taken once when the stick is pushed and held until the stick comes
 * back to centre, the right stick orbits the camera, or the scene changes.
 *
 * Only the left stick is read. The keyboard, the D-pad and the triggers keep
 * their bindings and steer like a tank, and so does the stick wherever it is
 * not the hero walking: ladders (up climbs, down descends), mid-jump, the
 * buggy, the menus. A session recording carries the stick's axes (RECORD.CPP,
 * REC_LSTICK), so a steered session replays.
 *
 * An enhancement: off by default. Off, none of this runs. */

#define STICK_STEER_TURN_DEFAULT 112 /* units a simulation step: a half-turn in about a quarter of a second */
#define STICK_STEER_TURN_MIN 16
#define STICK_STEER_TURN_MAX 1024

/* pad_steer: 1 steers the hero with the left stick. */
extern S32 StickSteer;
/* pad_steer_turn: how fast he turns toward the stick, in angle units a step. */
extern S32 StickSteerTurn;

/* What StickSteer_Apply reads of the hero and the scene, and what it changes.
 * The caller fills it from the game's state and copies beta and input back,
 * so this module needs none of the game's globals. */
typedef struct {
    S32 beta;     /* in/out: the hero's heading, 0..4095 */
    U32 input;    /* in/out: Input */
    S32 cubeMode; /* CubeMode, to notice a scene change */
    S32 interior; /* CubeMode == CUBE_INTERIEUR: the fixed isometric view */
    S32 betaCam;  /* BetaCam, the exterior camera's heading */
    S32 climbing; /* FlagClimbing: on a ladder */
    S32 canTurn;  /* not mid-jump, and no animation owns his rotation */
} T_STICK_STEER;

/* Called from MOVE_MANUAL for the hero (ListObjet[NUM_PERSO]) before it reads
 * Input. With the setting on and the stick pushed, turns him toward the stick
 * and rewrites the direction bits of input to walk him there; otherwise leaves
 * both alone. */
extern void StickSteer_Apply(T_STICK_STEER *st);

/* The cfg keys, the console cvars and the table, for the surfaces that serve
   every setting (CONFIG_FILE.CPP, CONSOLE_CMD.CPP). */
extern void StickSteer_ReadConfig(void);
extern void StickSteer_WriteConfig(void);
extern void StickSteer_RegisterCvars(void);
extern const T_SETTING *StickSteer_Settings(S32 *count);

#endif /* STICKSTEER_H */
