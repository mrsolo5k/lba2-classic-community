/* Host test for stick steering's angle arithmetic (SOURCES/STICKSTEER_MATH.H).
 * Header-only: no engine sources to link, runs anywhere with no retail data.
 *
 * What a player notices is whether the hero walks the way the stick points on screen, so the
 * mapping is checked against the projections themselves: the isometric formula of
 * LongProjectPointIso, and the follow camera's BetaCam relationship of FOLLOWCAM_MATH.H.
 */
#include "FOLLOWCAM_MATH.H"
#include "STICKSTEER_MATH.H"
#include "test_harness.h"

#include <math.h>
#include <stdlib.h>

#define TURN 4096
#define PI_F 3.14159265358979f

/* The world step a heading walks, as Rotate(0, d, beta) gives it. */
static void Forward(S32 beta, float *wx, float *wz) {
    float a = (float)beta * (2.0f * PI_F / (float)TURN);
    *wx = sinf(a);
    *wz = cosf(a);
}

/* The screen-angle (radians, 0 = right, counter-clockwise, y up) of a world step through
 * LongProjectPointIso's linear part: 3(x - z)/64 across, 6(x + z)/256 down. */
static float IsoScreenAngle(float wx, float wz) {
    float across = 3.0f * (wx - wz) / 64.0f;
    float down = 6.0f * (wx + wz) / 256.0f;
    return atan2f(-down, across);
}

static float AngleGap(float a, float b) {
    float d = fmodf(a - b, 2.0f * PI_F);
    if (d > PI_F)
        d -= 2.0f * PI_F;
    if (d < -PI_F)
        d += 2.0f * PI_F;
    return fabsf(d);
}

/* Every stick direction indoors walks the hero the way it points on the isometric screen, to
 * within the rounding of one angle unit. */
static void test_iso_heading_walks_where_the_stick_points(void) {
    S32 deg;
    float worst = 0.0f;

    for (deg = 0; deg < 360; deg++) {
        float a = (float)deg * PI_F / 180.0f;
        float wx, wz;
        S32 h = StickSteer_IsoHeading(cosf(a), sinf(a));
        Forward(h, &wx, &wz);
        float gap = AngleGap(IsoScreenAngle(wx, wz), a);
        if (gap > worst)
            worst = gap;
    }
    /* One unit of heading is 0.088 degrees of world angle; the flattened projection can at most
     * double that on screen. Half a degree is generous and still catches any swapped axis. */
    ASSERT_TRUE(worst < 0.5f * PI_F / 180.0f);
}

/* Up on the stick indoors is up the screen, and right is right: the two a player tries first. */
static void test_iso_cardinals(void) {
    float wx, wz;

    Forward(StickSteer_IsoHeading(0.0f, 1.0f), &wx, &wz);
    ASSERT_TRUE(wx < -0.5f && wz < -0.5f); /* world (-1, -1): screen up */
    Forward(StickSteer_IsoHeading(1.0f, 0.0f), &wx, &wz);
    ASSERT_TRUE(wx > 0.5f && wz < -0.5f); /* world (1, -1): screen right */
}

/* Outdoors, stick up walks the way the camera looks, for every camera angle: the hero the follow
 * camera sits behind is the one facing that way. */
static void test_camera_up_walks_where_the_camera_looks(void) {
    S32 hero, bad = 0;

    for (hero = 0; hero < TURN; hero++) {
        S32 betaCam = FollowCamTargetBetaFor(0, hero);
        S32 forward = StickSteer_CameraForward(betaCam);
        if (forward != hero || StickSteer_CameraHeading(forward, 0.0f, 1.0f) != hero) {
            bad = 1;
            break;
        }
    }
    ASSERT_EQ_INT(0, bad);
}

/* Left on the stick is a quarter-turn to the left, which is the way I_LEFT turns him (a larger
 * heading); right is the other way and down is behind. */
static void test_camera_sides(void) {
    ASSERT_EQ_INT(1024, StickSteer_CameraHeading(0, -1.0f, 0.0f));
    ASSERT_EQ_INT(3072, StickSteer_CameraHeading(0, 1.0f, 0.0f));
    ASSERT_EQ_INT(2048, StickSteer_CameraHeading(0, 0.0f, -1.0f));
    ASSERT_EQ_INT(512, StickSteer_CameraHeading(0, -1.0f, 1.0f));
    ASSERT_EQ_INT((100 + 1024) & 4095, StickSteer_CameraHeading(100, -1.0f, 0.0f));
}

/* The turn takes the short way, stops on the target, and never overshoots. */
static void test_turn_toward(void) {
    S32 from, bad = 0;

    ASSERT_EQ_INT(100, StickSteer_TurnToward(4090, 100, 2048));
    ASSERT_EQ_INT((4090 + 50) & 4095, StickSteer_TurnToward(4090, 100, 50));
    ASSERT_EQ_INT(4040, StickSteer_TurnToward(4090, 3000, 50));

    for (from = 0; from < TURN && !bad; from += 7) {
        S32 target = (from * 13 + 5) & 4095;
        S32 beta = from;
        S32 steps = 0;
        while (beta != target && steps < 100) {
            S32 before = abs(StickSteer_Diff(beta, target));
            beta = StickSteer_TurnToward(beta, target, 112);
            if (abs(StickSteer_Diff(beta, target)) >= before)
                bad = 1;
            steps++;
        }
        if (beta != target || steps > 2048 / 112 + 1)
            bad = 1;
    }
    ASSERT_EQ_INT(0, bad);
}

static void test_diff_range(void) {
    ASSERT_EQ_INT(0, StickSteer_Diff(5, 5));
    ASSERT_EQ_INT(-2048, StickSteer_Diff(0, 2048));
    ASSERT_EQ_INT(2047, StickSteer_Diff(0, 2047));
    ASSERT_EQ_INT(-1, StickSteer_Diff(0, 4095));
    ASSERT_EQ_INT(10, StickSteer_Diff(4090, 4));
}

static void test_a_centred_stick_has_no_heading(void) {
    ASSERT_EQ_INT(0, StickSteer_HeadingFromWorld(0.0f, 0.0f));
}

int main(void) {
    RUN_TEST(test_iso_heading_walks_where_the_stick_points);
    RUN_TEST(test_iso_cardinals);
    RUN_TEST(test_camera_up_walks_where_the_camera_looks);
    RUN_TEST(test_camera_sides);
    RUN_TEST(test_turn_toward);
    RUN_TEST(test_diff_range);
    RUN_TEST(test_a_centred_stick_has_no_heading);
    TEST_SUMMARY();
    return test_failures != 0;
}
