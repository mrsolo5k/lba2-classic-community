# Controller and camera

How the manual camera works and which input sources drive it.

## Menu navigation

UI navigation uses fixed controls, independent of gameplay movement: the left stick and D-pad navigate menus, save lists, inventory, memo pages, the behaviour selector and holomap. RT/LT remain gameplay forward/backward and do not navigate these screens. Confirm, back and item-use buttons retain their existing bindings.

Keyboard navigation uses arrows and keypad 8/2/4/6. These UI controls are not configurable and have no binding editor or config entries; Options → Controls edits gameplay bindings only. See [MENU.md](MENU.md#navigation).

## Stick steering

Off by default, the original steers like a tank: up walks forward, left and right
turn the hero where he stands. Options → Controls → **Left stick: Steer** (cfg
`GamepadStickSteer`, cvar `pad_steer`) makes the left stick point the way the hero
walks instead. A push past the deadzone names a direction on screen; he turns
toward it, on the spot first if it is more than a quarter-turn and a half behind
him, and walks there. The code is [SOURCES/STICKSTEER.CPP](../SOURCES/STICKSTEER.CPP),
its angle arithmetic [SOURCES/STICKSTEER_MATH.H](../SOURCES/STICKSTEER_MATH.H), host
tested in `tests/stick_steer`.

- **Indoors** the isometric screen has one fixed orientation, so stick up walks up
  the screen and right walks right, with the projection's flattened diagonals
  taken into account.
- **Outdoors** the direction is relative to where the camera looks. The camera's
  heading is taken when the stick is pushed and held until it returns to centre,
  the right stick orbits the camera, or the scene changes, so the Auto camera
  swinging round behind the hero does not change what the stick means mid-stride.
- **Speed** is still the behaviour's: the walk is the animation's, as in the
  original, and the stick only chooses the direction. There is no walking
  backwards; down walks toward the camera.
- **Where it does not apply:** ladders (up climbs, down descends), mid-jump and
  while an animation owns the hero's rotation (he keeps his heading), the buggy,
  and the menus. The keyboard, the D-pad and the triggers keep their bindings.
- **Recording:** a session recording does not carry the left stick's axes, so a
  replay of a steered session diverges.

| Key | Default | Description |
|-----|---------|-------------|
| `GamepadStickSteer` | 0 | 1 = left stick points the way the hero walks; 0 = tank turning, the original |
| `GamepadStickSteerTurn` | 112 | how fast he turns toward the stick, in angle units a step (4096 to the turn, 16-1024) |

## Couch controls

Off by default, the original changes behaviour (Normal, Sporty, Aggressive,
Discreet) from the behaviour menu or with F5-F8, and the behaviour button does
the current behaviour's move. Options → Controls → **Behaviour: Triggers** (cfg
`GamepadCouchControls`, cvar `pad_couch`) lets the pad choose it directly. It
works together with [stick steering](#stick-steering) and does nothing while
steering is off, because the default pad walks on the triggers. The code is
[SOURCES/COUCHCTRL.CPP](../SOURCES/COUCHCTRL.CPP), its choice
[SOURCES/COUCHCTRL_MATH.H](../SOURCES/COUCHCTRL_MATH.H), host tested in
`tests/couch_controls`.

| Input | Behaviour |
|-------|-----------|
| Left stick click (L3) | Sporty: he runs, the behaviour button jumps. A click runs until he stops walking (Run: Toggle, the default); with Run: Hold, only while held |
| Left trigger held | Aggressive: the behaviour button punches |
| B | switches Discreet on and off; it stays on |
| Neither L3 nor the left trigger | the home behaviour: Discreet when it is on, Normal otherwise. Out of a run, a jump or a fight it comes back after `pad_couch_settle` ms (800) on his stance loop's first frame, so it does not pop in; pushing the stick again from centre in that pause brings it back at once |
| A | jump, in all four (a jump from Discreet switches Discreet off). Moving, at once; standing, A must be held `pad_couch_jump_hold` ms (500) first, so a tap does not jump. Outside Sporty it goes through Sporty for the jump alone, and the home behaviour comes back once he has landed and his stance loop comes round (at least `pad_couch_settle` ms, 800 by default, and at most 0.9 s past that) |
| Behaviour button (X) | each behaviour's own move, as in the original: search and talk in Normal, jump in Sporty, punch in Aggressive, hide in Discreet |
| RB | throw: the magic ball, or the weapon in hand, as in the buggy and every other mode (its binding) |
| Right trigger | dodge roll |
| LB | recentre the camera |
| R3 | the behaviour key: opens the behaviour menu, where health, magic and money show, in every mode (Ctrl on the keyboard too) |

- **Run: Toggle / Run: Hold** (cfg `GamepadCouchRunToggle`, cvar `pad_couch_run`, 1 by
  default): with Toggle, running ends when the stick returns to centre or the left trigger
  is pressed. The left trigger is always held, never toggled.
- With L3's run and the left trigger both on, the one pressed last has the say.
- The triggers, L3, A, B, LB and R3 are taken from the bindings while Twinsen walks in one
  of the four everyday behaviours, so what they are bound to does not fire as
  well. Menus still see them. Anywhere else in play (the buggy, a suit, a
  jetpack, the horn) every button is the bindings' again, so RT and LT drive
  the buggy and RB shoots from it; only LB (recentre) and R3 (behaviour menu)
  stay as on foot, so they never move. L3 dodges there.
- **Outside play** (menus, inventory, behaviour menu, holomap, dialogue) A
  confirms and B goes back on every screen. The original's buttons differ by
  screen: B confirms in the menus and uses the item in the inventory, A does
  nothing there, and only Start goes back. Start still goes back, and X still
  does what it did. In a conversation B does nothing, not even turn the page;
  only Start skips.
- A's jump outside Sporty switches to Sporty for the jump alone, standing, so it
  is a standing jump; a running jump wants L3 first. Talking and searching are
  X in Normal: in Sporty, Aggressive and Discreet, X does their own move, and
  A jumps.
- A change waits for a jump, a punch or a fall to finish, because a new
  behaviour starts standing. The behaviour icon shows only when the toggle
  changes it.
- A change is made only when the triggers or the toggle change, so a behaviour
  a scene's script sets stands until the player asks for another.
- Only Normal, Sporty, Aggressive and Discreet are chosen this way. In the
  diving suit, with a jetpack, the horn or the buggy, the behaviour button
  opens the menu as in the original, which is how the player leaves them.
- **Recording:** a session recording does not carry the triggers, so a replay
  of such a session diverges.

## Manual camera (Auto camera mode)

In exterior scenes with Auto camera (`FollowCamera`) on, the player can orbit,
tilt, and zoom the follow camera. Every manual source feeds one shared routine,
`ApplyManualCameraNudge` in [SOURCES/EXTFUNC.CPP](../SOURCES/EXTFUNC.CPP), which
applies and clamps three axes and re-engages the auto-follow grace period:

| Axis | Variable | Bound |
|------|----------|-------|
| Horizontal orbit | `AddBetaCam` | wraps mod 4096 |
| Elevation | `AlphaCam` | `FOLLOW_CAM_ALPHA_MIN..MAX` |
| Zoom (dolly) | `FollowCamBaseDist` | `FOLLOW_CAM_DIST_MIN..MAX` |

Only horizontal orbit raises `ManualCameraOrbitActive`, which switches
[PERSO.CPP](../SOURCES/PERSO.CPP) to a tight rotation lerp for a responsive feel
while the player is actively turning. On release the camera drifts back behind
the hero after `FOLLOW_CAM_REENGAGE_FRAMES` (tunables in
[FOLLOWCAM_CFG.H](../SOURCES/FOLLOWCAM_CFG.H)).

Manual camera is exterior plus Auto camera only. Interior scenes and the classic
fixed cameras have no orbit to drive.

## Input sources

### Keyboard

`[` / `]` orbit, numpad `+` / `-` (or Page Up / Page Down) tilt elevation, numpad
`*` / `/` zoom. All are handled in `GereExtKeys`, but by two different routes:

- **Elevation** arrives as the Camera-level input action, so it honours whatever
  the player set in Options → Keyboard. Numpad `+` / `-` and Page Up / Page Down
  are just its two default bindings.
- **Orbit and zoom** read their scancodes directly through `CheckKey`, so they
  are fixed. On a keyboard without a numpad there is no way to zoom from the
  keys at all, which is what the mouse wheel is for.

### Mouse

Right-drag (or free move) orbits and tilts, the wheel zooms, and middle-click
recenters behind the hero. Tunables in `lba2.cfg`:

| Key | Default | Description |
|-----|---------|-------------|
| `MouseCamera` | 1 | enable (0 = off) |
| `MouseCameraDrag` | 1 | 1 = right-drag to orbit, 0 = free orbit on move |
| `MouseSensitivityX` | 4 | horizontal orbit speed (1-10) |
| `MouseSensitivityY` | 4 | elevation speed (1-10) |
| `MouseInvertY` | 0 | invert elevation axis |
| `MouseCameraDivisor` | 4 | pixel-to-angle scaling (lower = faster, 1-16) |
| `MouseCameraSmoothing` | 2 | orbit lerp (1 = snap, higher = laggier, 1-16) |
| `MouseConfine` | 1 | keep the cursor inside the window: 0 never, 1 in fullscreen, 2 always |

The pointer is invisible in play, so between drags a click could land on
another monitor and take the focus away, which pauses the game. With
`MouseConfine` the cursor stays inside the window; switching apps (Alt-Tab,
Cmd-Tab) still works, and the window lets go while it is not focused. During
an orbit, or all the time with free orbit, the mouse is in relative mode
instead, which ends on the second frame the camera stops asking for it: a
menu, an interior or a cutscene ends it without doing anything. A gameplay
frame that runs no game step, which is most of them above 60 frames a second,
keeps the request of the step before it.
`mouse_capture` in the console shows which of the three the window is in.

### Gamepad right stick

In exterior Auto camera scenes the right stick orbits and tilts the camera
through the same `ApplyManualCameraNudge` routine as the mouse. While it owns the
stick, `UpdateJoystick` ([SOURCES/JOYSTICK.CPP](../SOURCES/JOYSTICK.CPP)) stops
emitting the digital `RSTICK_*` scancodes so the analog path and the bindings
never double-drive. Outside Auto camera (the classic fixed cameras) the stick
falls back to the digital bindings: left/right cycle the camera (`I_CAMERA`),
up/down change the camera preset (`I_CAMERA_LEVEL`). The orbit is gated on a pad
being present, which the console `stick` command and a session replay both report
on their own behalf, so neither needs a device plugged in
([CONTROL.md](CONTROL.md), [RECORDING.md](RECORDING.md)). Tunables in `lba2.cfg`:

| Key | Default | Description |
|-----|---------|-------------|
| `GamepadCameraAnalog` | 1 | analog right-stick camera in Auto cam (0 = digital bindings only) |
| `GamepadCameraSensX` | 5 | orbit sensitivity (1-10) |
| `GamepadCameraSensY` | 5 | elevation sensitivity (1-10) |
| `GamepadCameraInvertY` | 0 | invert elevation axis |

The deadzone is shared with the rest of the gamepad (`GamepadDeadzone`). There is
no stick zoom: the triggers are movement and the remaining buttons are bound, so
zoom stays on the keyboard and mouse.

## Live tuning (console cvars)

Open the console (default `F12`) to tune the camera live. `name` shows a value
(bools toggle), `name value` sets it. A value is clamped to the same range the
cfg allows, and changes persist to `lba2.cfg` on exit. `varlist` lists them; tab
completes names.

| cvar | setting |
|------|---------|
| `cam_stick_x` / `cam_stick_y` | right-stick orbit / elevation sensitivity (1-10) |
| `cam_stick_invert` | invert right-stick elevation |
| `cam_stick_analog` | analog right-stick camera in Auto cam (off = digital bindings) |
| `cam_stick_max_x` / `cam_stick_max_y` | right-stick orbit / elevation speed ceiling (at sens 10) |
| `pad_deadzone` | gamepad stick deadzone (SDL units) |
| `pad_steer` / `pad_steer_turn` | stick steering on/off / its turn speed (see [Stick steering](#stick-steering)) |
| `pad_couch` / `pad_couch_run` | couch controls on/off / run toggles (1) or holds (0) (see [Couch controls](#couch-controls)) |
| `pad_couch_jump_hold` | ms A must be held to jump standing still (0-2000, 500) |
| `pad_couch_settle` | ms after a jump lands, a run ends or a fight is let go before Normal or Discreet comes back (0-3000, 800) |
| `cam_mouse` / `cam_mouse_drag` | mouse camera enable / right-drag vs free orbit |
| `mouse_confine` | keep the cursor in the window: 0 never, 1 fullscreen, 2 always |
| `cam_mouse_x` / `cam_mouse_y` | mouse orbit / elevation sensitivity (1-10) |
| `cam_mouse_invert` / `cam_mouse_div` | invert mouse elevation / pixel-to-angle divisor |
| `cam_smooth` | manual orbit lerp (1 = snap, higher = laggier) |
| `cam_recenter_delay` | frames before Auto cam re-centers after a manual pan |
| `cam_recenter_drift` | re-center drift divisor (higher = gentler) |

The `cam_stick_max_*` ceilings, `cam_recenter_delay`, and `cam_recenter_drift`
were the constants that previously needed a recompile to tune; they are now live.
