#include "C_EXTERN.H"
#include "INPUT.H"
#include "JOYSTICK.H"
#include "SETTINGS.H"
#include "STICKSTEER.H"
#include "STICKSTEER_MATH.H"

/* See STICKSTEER.H. The arithmetic is STICKSTEER_MATH.H's; this is when it
   applies and what it does to the hero. */

S32 StickSteer = 0;
S32 StickSteerTurn = STICK_STEER_TURN_DEFAULT;

/* A push further than this behind the hero turns him on the spot first. */
#define STICK_STEER_WALK_LIMIT 1536

/* The camera's forward heading, taken when the stick is pushed (STICKSTEER.H). */
static S32 s_latched = FALSE;
static S32 s_latchForward = 0;
static S32 s_latchCubeMode = -1;

static const T_SETTING StickSteerSettings[] = {
    {"GamepadStickSteer", NULL, "pad_steer", &StickSteer, SETTING_TRUTHY, 0, 0, 1, NULL, NULL, NULL, NULL,
     "Left stick points the way the hero walks, relative to the screen (0 = turn like a tank, the original)",
     SETTING_RECORDED, SETTING_BEFORE(0), SETTING_ABSENT_BEFORE},
    {"GamepadStickSteerTurn", NULL, "pad_steer_turn", &StickSteerTurn, SETTING_CLAMP, STICK_STEER_TURN_DEFAULT,
     STICK_STEER_TURN_MIN, STICK_STEER_TURN_MAX, NULL, NULL, NULL, NULL,
     "Stick steering: how fast the hero turns toward the stick, in angle units a step (4096 to the turn)",
     SETTING_RECORDED, SETTING_BEFORE_NONE},
};
#define STICK_STEER_SETTING_COUNT ((S32)(sizeof(StickSteerSettings) / sizeof(StickSteerSettings[0])))

static S32 PastDeadzone(S16 x, S16 y) {
    float fx = (float)x;
    float fy = (float)y;
    float dz = (float)JoystickDeadzone;
    return (fx * fx + fy * fy) >= dz * dz;
}

void StickSteer_Apply(void) {
    T_OBJET *ptrobj = &ListObjet[NUM_PERSO];
    S16 lx, ly, rx, ry;
    float sx, sy;
    S32 target, diff;

    if (!StickSteer OR !JoystickIsPresent()) {
        s_latched = FALSE;
        return;
    }

    JoystickGetLeftStick(&lx, &ly);
    if (!PastDeadzone(lx, ly)) {
        s_latched = FALSE;
        return;
    }

    /* Screen-up axes: the pad reports y positive down. */
    sx = (float)lx;
    sy = -(float)ly;

    Input &= ~I_JOY;

    /* A ladder climbs and descends; the stick's vertical half says which. */
    if (FlagClimbing) {
        Input |= (sy >= 0.0f) ? I_UP : I_DOWN;
        return;
    }

    if (CubeMode == CUBE_INTERIEUR) {
        target = StickSteer_IsoHeading(sx, sy);
    } else {
        JoystickGetRightStick(&rx, &ry);
        if (!s_latched OR s_latchCubeMode != CubeMode OR PastDeadzone(rx, ry)) {
            s_latchForward = StickSteer_CameraForward(BetaCam);
            s_latchCubeMode = CubeMode;
            s_latched = TRUE;
        }
        target = StickSteer_CameraHeading(s_latchForward, sx, sy);
    }

    diff = StickSteer_Diff(ptrobj->Obj.Beta, target);

    /* Mid-jump, and while an animation owns his rotation, he keeps his
       heading, as the tank turn's ManualRealAngle has him do. */
    if (!(Jumping & 1023) AND !(ptrobj->WorkFlags & ANIM_MASTER_ROT)) {
        ptrobj->Obj.Beta = StickSteer_TurnToward(ptrobj->Obj.Beta, target, StickSteerTurn);
    }

    if (diff <= STICK_STEER_WALK_LIMIT AND diff >= -STICK_STEER_WALK_LIMIT) {
        Input |= I_UP;
    }
}

void StickSteer_ReadConfig(void) {
    Settings_ReadConfig(StickSteerSettings, STICK_STEER_SETTING_COUNT);
}

void StickSteer_WriteConfig(void) {
    Settings_WriteConfig(StickSteerSettings, STICK_STEER_SETTING_COUNT);
}

void StickSteer_RegisterCvars(void) {
    Settings_RegisterCvars(StickSteerSettings, STICK_STEER_SETTING_COUNT);
}

const T_SETTING *StickSteer_Settings(S32 *count) {
    *count = STICK_STEER_SETTING_COUNT;
    return StickSteerSettings;
}
