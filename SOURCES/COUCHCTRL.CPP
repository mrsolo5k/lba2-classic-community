#include "C_EXTERN.H"
#include "COMPORTE.H"
#include "COUCHCTRL.H"
#include "COUCHCTRL_MATH.H"
#include "INPUT.H"
#include "JOYSTICK.H"
#include "OBJECT.H"
#include "SETTINGS.H"
#include "STICKSTEER.H"

/* See COUCHCTRL.H. The mode choice is COUCHCTRL_MATH.H's; this is when it
   applies and what it does to the hero. */

S32 CouchControls = 0;

static S32 s_fight = 0;     /* left trigger, this poll */
static S32 s_run = 0;       /* right trigger, this poll */
static S32 s_fightWas = 0;  /* and as the last update saw them */
static S32 s_runWas = 0;
static S32 s_held = COUCH_HELD_NONE;
static S32 s_discreet = 0;  /* the toggle: Discreet is the home mode */
static S32 s_toggleWas = 0; /* the toggle's key, as the last update saw it */
static S32 s_pending = -1; /* a behaviour asked for and not yet set */
static S32 s_pendingIcon = 0; /* it came from the toggle: show the mode icon */

static const T_SETTING CouchSettings[] = {
    {"GamepadCouchControls", NULL, "pad_couch", &CouchControls, SETTING_TRUTHY, 0, 0, 1, NULL, NULL, NULL, NULL,
     "With stick steering on, the triggers hold Sporty and Aggressive and the behaviour key toggles Discreet "
     "(0 = the behaviour menu, the original)",
     SETTING_RECORDED, SETTING_BEFORE(0), SETTING_ABSENT_BEFORE},
};
#define COUCH_SETTING_COUNT ((S32)(sizeof(CouchSettings) / sizeof(CouchSettings[0])))

/* Without stick steering the default pad walks on the triggers, so taking them
   would leave it no way forward: the triggers stay the bindings' then. */
static S32 CouchActive(void) {
    return CouchControls AND StickSteer AND JoystickIsPresent();
}

void Couch_TakeTriggers(void) {
    if (!CouchActive()) {
        s_fight = 0;
        s_run = 0;
        return;
    }
    Joystick_TakeTriggers(&s_fight, &s_run);
}

S32 Couch_Update(void) {
    T_OBJET *ptrobj = &ListObjet[NUM_PERSO];
    S32 held, toggled, target;

    if (!CouchActive())
        return FALSE;

    held = Couch_HeldMode(s_run, s_fight, s_runWas, s_fightWas, s_held);
    toggled = (Input & I_COMPORTEMENT) AND !s_toggleWas;
    s_toggleWas = (Input & I_COMPORTEMENT) ? 1 : 0;
    s_runWas = s_run;
    s_fightWas = s_fight;

    /* Outside the everyday four (a suit, a jetpack, the horn, the buggy) the
       behaviour key keeps its menu, which is how the player leaves them. */
    if (!Couch_IsEveryday(Comportement)) {
        s_held = held;
        return FALSE;
    }

    /* The conditions the original's direct behaviour keys (F5-F8) are held to. */
    if (!(PtrComportement->Flags & CF_COMPORTEMENT) OR ptrobj->Obj.Body.Num == -1 OR(ptrobj->WorkFlags & SKATING)
        OR ptrobj->Move != MOVE_MANUAL) {
        s_held = held;
        return TRUE;
    }

    if (toggled)
        s_discreet ^= 1;

    target = Couch_TargetBehaviour(held, s_discreet);
    if (held != s_held OR toggled) {
        s_pending = target;
        s_pendingIcon = toggled ? 1 : 0;
    }

    /* SetComportement starts the new behaviour standing, so it waits for a
       jump, a punch or a fall to finish rather than cut it short. */
    if (s_pending >= 0 AND !Jumping AND ptrobj->FlagAnim == ANIM_REPEAT AND !(ptrobj->WorkFlags & FALLING)) {
        if (s_pending != Comportement) {
            SaveTimer();
            SetComportement((U8)s_pending);
            if (s_pendingIcon)
                IncrustComportement(Comportement);
            RestoreTimer();
        }
        s_pending = -1;
        s_pendingIcon = 0;
    }
    s_held = held;
    return TRUE;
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
