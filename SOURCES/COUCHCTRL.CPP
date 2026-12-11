#include "COUCHCTRL.H"
#include "COUCHCTRL_MATH.H"
#include "INPUT.H"
#include "JOYSTICK.H"
#include "SETTINGS.H"
#include "STICKSTEER.H"

#include <SYSTEM/KEYBOARD_KEYS.H>

/* See COUCHCTRL.H. The mode choice is COUCHCTRL_MATH.H's; this is when it
   applies and what it does to the hero. */

S32 CouchControls = 0;
S32 CouchRunToggle = COUCH_RUN_TOGGLE_DEFAULT;
S32 CouchHopSettle = COUCH_HOP_SETTLE_DEFAULT;
S32 CouchJumpHold = COUCH_JUMP_HOLD_DEFAULT;

static S32 s_fight = 0;    /* left trigger, this poll */
static U32 s_padInput = 0; /* the Input bits the couch layout gives other buttons */
static S32 s_run = 0;      /* left stick click (L3), this poll */
static S32 s_fightWas = 0; /* and as the last update saw them */
static S32 s_runWas = 0;
static S32 s_held = COUCH_HELD_NONE;
static S32 s_discreet = 0;    /* the toggle: Discreet is the home mode */
static S32 s_toggle = 0;      /* B, the Discreet toggle, this poll */
static S32 s_toggleWas = 0;   /* and as the last update saw it */
static S32 s_runLatched = 0;  /* pad_couch_run 1: running until he stops */
static S32 s_runEffWas = 0;   /* running, as the last update decided */
static S32 s_pending = -1;    /* a behaviour asked for and not yet set */
static S32 s_pendingIcon = 0; /* it came from the toggle: show the mode icon */
static S32 s_hop = 0;         /* a jump through Sporty: 2 = started this frame, 1 = in the air */
static S32 s_pendingAt = 0;   /* when the pending behaviour was asked for (TimerRefHR) */
static S32 s_movingWas = 0;   /* the left stick out of its deadzone, as the last update saw it */
static S32 s_jump = 0;        /* A, this poll */
static S32 s_jumpWas = 0;     /* and as the last update saw it */
static S32 s_jumpAt = 0;      /* when A went down (TimerRefHR) */
static S32 s_jumpFired = 0;   /* this press of A has jumped */
static S32 s_onFoot = 1;      /* the hero walks in one of the everyday four, as the last update saw him */

static const T_SETTING CouchSettings[] = {
    {"GamepadCouchControls", NULL, "pad_couch", &CouchControls, SETTING_TRUTHY, 0, 0, 1, NULL, NULL, NULL, NULL,
     "With stick steering on, the triggers hold Sporty and Aggressive and the behaviour key toggles Discreet "
     "(0 = the behaviour menu, the original)",
     SETTING_RECORDED, SETTING_BEFORE(0), SETTING_ABSENT_BEFORE},
    {"GamepadCouchRunToggle", NULL, "pad_couch_run", &CouchRunToggle, SETTING_TRUTHY, COUCH_RUN_TOGGLE_DEFAULT, 0, 1,
     NULL, NULL, NULL, NULL,
     "Couch controls: 1 = an L3 click runs until the hero stops, 0 = run while L3 is held",
     SETTING_RECORDED, SETTING_BEFORE_NONE},
    {"GamepadCouchSettle", NULL, "pad_couch_settle", &CouchHopSettle, SETTING_CLAMP, COUCH_HOP_SETTLE_DEFAULT,
     COUCH_HOP_SETTLE_MIN, COUCH_HOP_SETTLE_MAX, NULL, NULL, NULL, NULL,
     "Couch controls: ms the hero stays in his stance after a jump lands, a run ends or a fight is let go, before the home behaviour comes back",
     SETTING_RECORDED, SETTING_BEFORE_NONE},
    {"GamepadCouchJumpHold", NULL, "pad_couch_jump_hold", &CouchJumpHold, SETTING_CLAMP, COUCH_JUMP_HOLD_DEFAULT,
     COUCH_JUMP_HOLD_MIN, COUCH_JUMP_HOLD_MAX, NULL, NULL, NULL, NULL,
     "Couch controls: ms A must be held to jump standing still, so a tap does not jump (moving, it jumps at once)",
     SETTING_RECORDED, SETTING_BEFORE_NONE},
};
#define COUCH_SETTING_COUNT ((S32)(sizeof(CouchSettings) / sizeof(CouchSettings[0])))

/* Without stick steering the default pad walks on the triggers, so taking them
   would leave it no way forward: the triggers stay the bindings' then. */
static S32 CouchSettingOn(void) {
    return CouchControls && StickSteer && JoystickIsPresent();
}

/* The layout's buttons in play. Only on foot in the everyday four: the buggy
   drives on the triggers (RT ahead, LT back), and a suit, a jetpack or the
   horn keep the buttons they have without the setting, but for LB and R3
   (Couch_TakeTriggers). */
static S32 CouchActive(void) {
    return CouchSettingOn() && s_onFoot;
}

void Couch_TakeTriggers(void) {
    S32 dodgeDown;

    s_padInput = 0;
    if (!CouchActive()) {
        s_fight = 0;
        s_run = 0;
        s_jump = 0;
        /* Off foot every button is the bindings' but two, which stay where
           they are on foot so they never move: LB recentres the camera and
           R3 opens the behaviour menu. */
        if (CouchSettingOn()) {
            if (Joystick_TakeKey(K_GAMEPAD_LSHOULDER))
                s_padInput |= I_RETURN;
            if (Joystick_TakeKey(K_GAMEPAD_RSTICK_BTN))
                s_padInput |= I_COMPORTEMENT;
        }
        return;
    }

    /* The couch layout, taken out of the bindings so nothing fires twice:
       LT fights, L3 runs, RT dodges, A jumps, B toggles Discreet, LB
       recentres the camera and R3 opens the behaviour menu (health, magic,
       money). X keeps its binding, each behaviour's own move; RB throws, as
       its binding does here and in every other mode. */
    Joystick_TakeTriggers(&s_fight, &dodgeDown);
    s_run = Joystick_TakeKey(K_GAMEPAD_LSTICK_BTN);
    s_jump = Joystick_TakeKey(K_GAMEPAD_A);
    if (dodgeDown)
        s_padInput |= I_ESQUIVE;
    s_toggle = Joystick_TakeKey(K_GAMEPAD_B);
    if (Joystick_TakeKey(K_GAMEPAD_LSHOULDER))
        s_padInput |= I_RETURN;
    if (Joystick_TakeKey(K_GAMEPAD_RSTICK_BTN))
        s_padInput |= I_COMPORTEMENT;
}

void Couch_AddInput(U32 *input) {
    *input |= s_padInput;
}

void Couch_TakeMenuKeys(S32 inDialogue) {
    if (!CouchSettingOn() || !inDialogue)
        return;
    /* In a conversation B does nothing at all, not even turn the page, so a
       stray press cannot hurry or skip what someone is saying. Only Start
       skips. */
    if (Joystick_TakeKey(K_GAMEPAD_B))
        s_toggleWas = 1; /* held into play, it would toggle Discreet */
}

void Couch_MenuInput(U32 *input, S32 inDialogue) {
    S32 a, b;

    if (!CouchSettingOn())
        return;

    /* Outside play the original's buttons differ from screen to screen: B
       confirms in the menus and uses the item in the inventory, A does
       nothing there, and only Start goes back. With couch controls A is the
       one confirm (I_RETURN, what menus, the inventory, the behaviour menu and
       the holomap take) and B the one back (I_MENUS, as Start). The pad keys
       stay as they are for the screens that read them directly. */
    a = Joystick_KeyDown(K_GAMEPAD_A);
    b = Joystick_KeyDown(K_GAMEPAD_B);
    /* A as I_RETURN alone: the holomap takes its button only when it is the
       one bit down, and no screen outside play wants I_ACTION_ALWAYS (a
       conversation turns its page on any key). */
    if (a) {
        *input &= ~I_ACTION_ALWAYS;
        *input |= I_RETURN;
    }
    if (b) {
        /* In a conversation B was taken before the fold
           (Couch_TakeMenuKeys), so it never gets here. */
        if (!a)
            *input &= ~I_RETURN;
        if (!inDialogue)
            *input |= I_MENUS;
        /* Held into play, it would toggle Discreet the moment the game resumes. */
        s_toggleWas = 1;
    }
}

void Couch_Update(T_COUCH *c) {
    S32 held, toggled, target, run, jumpPressed, moving, moved;

    c->setBehaviour = -1;
    c->showIcon = 0;

    /* Read before the next poll takes the buttons, so getting into the buggy
       hands the triggers back from the next frame on. */
    s_onFoot = c->onFoot && Couch_IsEveryday(c->comportement);

    if (!CouchActive()) {
        /* Back on foot, the layout starts afresh: nothing held, no run. */
        s_held = COUCH_HELD_NONE;
        s_runLatched = 0;
        s_runEffWas = 0;
        s_pending = -1;
        s_hop = 0;
        return;
    }

    {
        S16 lx, ly;
        float fx, fy, dz;

        JoystickGetLeftStick(&lx, &ly);
        fx = (float)lx;
        fy = (float)ly;
        dz = (float)JoystickDeadzone;
        moving = (fx * fx + fy * fy) >= dz * dz;
    }
    moved = moving && !s_movingWas; /* the stick pushed again from centre */
    s_movingWas = moving;

    if (CouchRunToggle) {
        s_runLatched = Couch_RunLatch(s_runLatched, s_run && !s_runWas, moving, s_fight && !s_fightWas);
        run = s_runLatched;
    } else {
        s_runLatched = 0;
        run = s_run;
    }

    held = Couch_HeldMode(run, s_fight, s_runEffWas, s_fightWas, s_held);
    s_runEffWas = run;
    toggled = s_toggle && !s_toggleWas;
    s_toggleWas = s_toggle;
    s_runWas = s_run;
    s_fightWas = s_fight;
    if (s_jump && !s_jumpWas) {
        s_jumpAt = c->timeMs;
        s_jumpFired = 0;
    }
    s_jumpWas = s_jump;
    jumpPressed = Couch_JumpNow(s_jump, s_jumpFired, moving, c->timeMs - s_jumpAt, CouchJumpHold);
    if (jumpPressed)
        s_jumpFired = 1;

    /* Outside the everyday four (a suit, a jetpack, the horn, the buggy) the
       buttons are the bindings' (CouchActive), and nothing is chosen here. */
    if (!Couch_IsEveryday(c->comportement)) {
        s_held = held;
        return;
    }

    /* The conditions the original's direct behaviour keys (F5-F8) are held to. */
    if (!c->canChange) {
        s_held = held;
        return;
    }

    if (toggled)
        s_discreet ^= 1;

    target = Couch_TargetBehaviour(held, s_discreet);
    if (held != s_held || toggled) {
        s_pending = target;
        s_pendingIcon = toggled ? 1 : 0;
        s_pendingAt = c->timeMs;
        s_hop = 0;
    }

    /* A jump outside Sporty goes through Sporty for the jump alone: it is set
       now, standing, and the behaviour button pressed for him this frame jumps
       in OBJECT.CPP. The home behaviour is asked for once he has landed. */
    if (s_hop == 2) {
        s_hop = 1;
    } else if (s_hop == 1 && !c->jumping) {
        s_hop = 0;
        if (s_pending < 0)
            s_pending = target;
        s_pendingAt = c->timeMs; /* the settle counts from the landing */
    }

    if (jumpPressed && c->settled && c->canHop && c->comportement == COUCH_C_SPORTIF) {
        /* Sporty, running or settling after a run or a jump: the jump is his
           own, and the settle starts again once he lands. */
        c->input |= I_ACTION_M;
        if (s_pending >= 0)
            s_hop = 2;
    } else if (jumpPressed && s_pending < 0 && c->settled && c->canHop && Couch_WantsHop(1, c->comportement)) {
        /* A jump ends Discreet: he lands in Normal. */
        s_discreet = 0;
        c->setBehaviour = COUCH_C_SPORTIF;
        c->input |= I_ACTION_M;
        s_hop = 2;
    } else if (s_pending >= 0 && c->settled && !s_hop &&
               (!Couch_Settles(c->comportement, s_pending) || moved ||
                Couch_HopSettled(c->timeMs - s_pendingAt, c->loopStart, CouchHopSettle))) {
        /* SetComportement starts the new behaviour standing, so it waits for a
           jump, a punch or a fall to finish rather than cut it short. Back home
           out of Sporty or Aggressive (a run, a jump, a fight let go) it also
           waits pad_couch_settle ms and his stance loop's first frame, so the
           home stance does not pop in, unless the stick is pushed again from
           centre: then he walks off in it at once. */
        if (s_pending != c->comportement) {
            c->setBehaviour = s_pending;
            c->showIcon = s_pendingIcon;
        }
        s_pending = -1;
        s_pendingIcon = 0;
    }

    s_held = held;
}

void Couch_ReadConfig(void) {
    Settings_ReadConfig(CouchSettings, COUCH_SETTING_COUNT);
}

void Couch_WriteConfig(void) {
    Settings_WriteConfig(CouchSettings, COUCH_SETTING_COUNT);
}

void Couch_RegisterCvars(void) {
    Settings_RegisterCvars(CouchSettings, COUCH_SETTING_COUNT);
}

const T_SETTING *Couch_Settings(S32 *count) {
    *count = COUCH_SETTING_COUNT;
    return CouchSettings;
}
