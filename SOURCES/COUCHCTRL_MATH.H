#ifndef COUCHCTRL_MATH_H
#define COUCHCTRL_MATH_H

#include <SYSTEM/ADELINE_TYPES.H>

/* The mode choice of couch controls (COUCHCTRL.H), pure so a host test can
 * reach it without the engine. Behaviour numbers are COMMON.H's C_*. */

#define COUCH_C_NORMAL 0
#define COUCH_C_SPORTIF 1
#define COUCH_C_AGRESSIF 2
#define COUCH_C_DISCRET 3

#define COUCH_HELD_NONE 0
#define COUCH_HELD_RUN 1   /* the right trigger */
#define COUCH_HELD_FIGHT 2 /* the left trigger */

/* Which trigger has the say: the one pressed last while both are down, the one
 * still down when one is let go, none when neither is. `prev` is the previous
 * frame's answer. */
static inline S32 Couch_HeldMode(S32 run, S32 fight, S32 runWas, S32 fightWas, S32 prev) {
    if (run && fight) {
        if (run && !runWas)
            return COUCH_HELD_RUN;
        if (fight && !fightWas)
            return COUCH_HELD_FIGHT;
        return (prev != COUCH_HELD_NONE) ? prev : COUCH_HELD_FIGHT;
    }
    if (run)
        return COUCH_HELD_RUN;
    if (fight)
        return COUCH_HELD_FIGHT;
    return COUCH_HELD_NONE;
}

/* Running with pad_couch_run at 1 (toggle): a press of the right trigger
 * starts or stops it, and it stops by itself when he stops walking (the stick
 * back at centre) or when the left trigger is pressed to fight. Returns whether
 * he runs this frame; `latched` is the last frame's answer. */
static inline S32 Couch_RunLatch(S32 latched, S32 runPressed, S32 moving, S32 fightPressed) {
    if (runPressed)
        latched = !latched;
    if (!moving || fightPressed)
        latched = 0;
    return latched;
}

/* The behaviour a frame asks for: a held trigger's, else the home mode. */
static inline S32 Couch_TargetBehaviour(S32 held, S32 discreetHome) {
    if (held == COUCH_HELD_RUN)
        return COUCH_C_SPORTIF;
    if (held == COUCH_HELD_FIGHT)
        return COUCH_C_AGRESSIF;
    return discreetHome ? COUCH_C_DISCRET : COUCH_C_NORMAL;
}

/* The behaviour button pressed in Normal, with no trigger held: a jump, as
 * Sporty's button does. Normal's own button only does what the action button
 * (A) does anyway, so nothing is lost. Discreet keeps its button for hiding. */
static inline S32 Couch_WantsHop(S32 actionPressed, S32 held, S32 discreetHome, S32 comportement) {
    return actionPressed && held == COUCH_HELD_NONE && !discreetHome && comportement == COUCH_C_NORMAL;
}

/* Couch controls only move between the four everyday behaviours; the suits,
 * the jetpacks, the horn and the buggy are left to the game. */
static inline S32 Couch_IsEveryday(S32 comportement) {
    return comportement >= COUCH_C_NORMAL && comportement <= COUCH_C_DISCRET;
}

#endif /* COUCHCTRL_MATH_H */
