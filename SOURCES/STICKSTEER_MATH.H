#ifndef STICKSTEER_MATH_H
#define STICKSTEER_MATH_H

#include <SYSTEM/ADELINE_TYPES.H>

#include <math.h>

/* The angle arithmetic of stick steering (STICKSTEER.H), pure so a host test
 * can reach it without the engine.
 *
 * Angles are the engine's: 4096 units to the turn, and a heading `b` walks
 * along world (sin b, cos b), the vector Rotate(0, d, b) gives. A larger
 * heading is a turn to the left, the way I_LEFT turns the hero.
 *
 * Stick axes are taken screen-up: x positive to the right, y positive up. The
 * pad reports y positive down, so the caller negates it. */

#define STICK_STEER_TURN 4096

/* The signed shortest turn from `from` to `to`, in -2048..2047. */
static inline S32 StickSteer_Diff(S32 from, S32 to) {
    S32 d = (to - from) & (STICK_STEER_TURN - 1);
    if (d >= STICK_STEER_TURN / 2)
        d -= STICK_STEER_TURN;
    return d;
}

/* Turn `beta` toward `target` by at most `maxStep` units, the short way round. */
static inline S32 StickSteer_TurnToward(S32 beta, S32 target, S32 maxStep) {
    S32 d = StickSteer_Diff(beta, target);
    if (d > maxStep)
        d = maxStep;
    else if (d < -maxStep)
        d = -maxStep;
    return (beta + d) & (STICK_STEER_TURN - 1);
}

/* The heading that walks along world (wx, wz). (0, 0) has none and gives 0. */
static inline S32 StickSteer_HeadingFromWorld(float wx, float wz) {
    if (wx == 0.0f && wz == 0.0f)
        return 0;
    float units = atan2f(wx, wz) * ((float)STICK_STEER_TURN / (2.0f * (float)M_PI));
    S32 h = (S32)floorf(units + 0.5f);
    return h & (STICK_STEER_TURN - 1);
}

/* Isometric rooms. LongProjectPointIso puts world (x, z) on screen at
 * 3(x - z)/64 across and 1.5(x + z)/64 down, so screen up is world (-1, -1)
 * and screen right is (1, -1); scaling the two by the projection's own
 * factors makes a stick push walk the hero the way it points on screen, the
 * flattened diagonals included. The camera has no angle indoors, so this is
 * the whole mapping. */
static inline S32 StickSteer_IsoHeading(float sx, float sy) {
    float wx = sx - 2.0f * sy;
    float wz = -sx - 2.0f * sy;
    return StickSteer_HeadingFromWorld(wx, wz);
}

/* The heading the exterior camera looks along. The follow update puts the
 * camera behind a hero facing `h` at BetaCam = 2048 - h (FOLLOWCAM_MATH.H,
 * FollowCamTargetBetaFor with no pan), so this is its inverse. */
static inline S32 StickSteer_CameraForward(S32 betaCam) {
    return (STICK_STEER_TURN / 2 - betaCam) & (STICK_STEER_TURN - 1);
}

/* Outdoors: stick up walks along `camForward`, and a push to the side turns
 * the heading by the stick's own angle (left is the larger heading). */
static inline S32 StickSteer_CameraHeading(S32 camForward, float sx, float sy) {
    S32 offset = StickSteer_HeadingFromWorld(-sx, sy);
    return (camForward + offset) & (STICK_STEER_TURN - 1);
}

#endif /* STICKSTEER_MATH_H */
