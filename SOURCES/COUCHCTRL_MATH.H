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
#define COUCH_HELD_RUN 1   /* L3 */
#define COUCH_HELD_FIGHT 2 /* the left trigger */

/* Which of the two has the say: the one pressed last while both are down, the one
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

/* Running with pad_couch_run at 1 (toggle): a click of L3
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

/* The jump button (A) pressed outside Sporty: a jump through Sporty, which
 * owns the jump. In Sporty the behaviour button jumps already, and the jump
 * button only presses it. */
static inline S32 Couch_WantsHop(S32 jumpPressed, S32 comportement) {
    return jumpPressed && comportement >= COUCH_C_NORMAL && comportement <= COUCH_C_DISCRET &&
           comportement != COUCH_C_SPORTIF;
}

/* After a jump lands, a run ends or a fight is let go, the hero stays in his stance for `settleMs` (pad_couch_settle)
 * and goes back when his looping animation comes round to its first frame, so
 * the change of stance does not cut a landing short. A cap keeps a loop that
 * never comes round from holding it for ever. Times in ms since the landing. */
/* Whether a change from `comportement` to `target` waits out the settle:
 * back home (Normal or Discreet) from Sporty or Aggressive. Into Sporty or
 * Aggressive it is at once. */
static inline S32 Couch_Settles(S32 comportement, S32 target) {
    return (comportement == COUCH_C_SPORTIF || comportement == COUCH_C_AGRESSIF) &&
           (target == COUCH_C_NORMAL || target == COUCH_C_DISCRET);
}

/* The jump button: moving, a press jumps at once; standing, it must be held
 * `holdMs` (pad_couch_jump_hold) first, so a quick tap does not jump. One jump
 * a press (`fired`). `heldMs` is how long it has been down. */
#define COUCH_JUMP_HOLD_DEFAULT 500
#define COUCH_JUMP_HOLD_MIN 0
#define COUCH_JUMP_HOLD_MAX 2000
static inline S32 Couch_JumpNow(S32 down, S32 fired, S32 moving, S32 heldMs, S32 holdMs) {
    if (!down || fired)
        return 0;
    return moving || heldMs >= holdMs;
}

#define COUCH_HOP_SETTLE_DEFAULT 800
#define COUCH_HOP_SETTLE_MIN 0
#define COUCH_HOP_SETTLE_MAX 3000
#define COUCH_HOP_SETTLE_LOOP_MS 900 /* how long past settleMs it waits for the loop */
static inline S32 Couch_HopSettled(S32 sinceLanding, S32 loopStart, S32 settleMs) {
    if (sinceLanding >= settleMs + COUCH_HOP_SETTLE_LOOP_MS)
        return 1;
    return sinceLanding >= settleMs && loopStart;
}

/* Couch controls only move between the four everyday behaviours; the suits,
 * the jetpacks, the horn and the buggy are left to the game. */
static inline S32 Couch_IsEveryday(S32 comportement) {
    return comportement >= COUCH_C_NORMAL && comportement <= COUCH_C_DISCRET;
}

#endif /* COUCHCTRL_MATH_H */
