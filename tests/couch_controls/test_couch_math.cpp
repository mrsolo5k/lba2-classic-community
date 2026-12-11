/* Host test for couch controls' mode choice (SOURCES/COUCHCTRL_MATH.H).
 * Header-only: no engine sources to link, runs anywhere with no retail data. */
#include "COUCHCTRL_MATH.H"
#include "test_harness.h"

/* The C_* numbers in COMMON.H, which the header repeats so it stands alone. */
static void test_behaviour_numbers_match_the_game(void) {
    ASSERT_EQ_INT(0, COUCH_C_NORMAL);
    ASSERT_EQ_INT(1, COUCH_C_SPORTIF);
    ASSERT_EQ_INT(2, COUCH_C_AGRESSIF);
    ASSERT_EQ_INT(3, COUCH_C_DISCRET);
}

static void test_one_trigger(void) {
    ASSERT_EQ_INT(COUCH_HELD_NONE, Couch_HeldMode(0, 0, 0, 0, COUCH_HELD_NONE));
    ASSERT_EQ_INT(COUCH_HELD_RUN, Couch_HeldMode(1, 0, 0, 0, COUCH_HELD_NONE));
    ASSERT_EQ_INT(COUCH_HELD_FIGHT, Couch_HeldMode(0, 1, 0, 0, COUCH_HELD_NONE));
    /* Let go: back to none, whatever was held. */
    ASSERT_EQ_INT(COUCH_HELD_NONE, Couch_HeldMode(0, 0, 1, 0, COUCH_HELD_RUN));
}

/* Both down: the one pressed last has the say, and keeps it while both stay down. */
static void test_both_triggers_last_pressed_wins(void) {
    ASSERT_EQ_INT(COUCH_HELD_FIGHT, Couch_HeldMode(1, 1, 1, 0, COUCH_HELD_RUN));
    ASSERT_EQ_INT(COUCH_HELD_RUN, Couch_HeldMode(1, 1, 0, 1, COUCH_HELD_FIGHT));
    ASSERT_EQ_INT(COUCH_HELD_FIGHT, Couch_HeldMode(1, 1, 1, 1, COUCH_HELD_FIGHT));
    ASSERT_EQ_INT(COUCH_HELD_RUN, Couch_HeldMode(1, 1, 1, 1, COUCH_HELD_RUN));
    /* Releasing the winner hands it to the one still down. */
    ASSERT_EQ_INT(COUCH_HELD_RUN, Couch_HeldMode(1, 0, 1, 1, COUCH_HELD_FIGHT));
}

static void test_target_behaviour(void) {
    ASSERT_EQ_INT(COUCH_C_SPORTIF, Couch_TargetBehaviour(COUCH_HELD_RUN, 0));
    ASSERT_EQ_INT(COUCH_C_SPORTIF, Couch_TargetBehaviour(COUCH_HELD_RUN, 1));
    ASSERT_EQ_INT(COUCH_C_AGRESSIF, Couch_TargetBehaviour(COUCH_HELD_FIGHT, 1));
    ASSERT_EQ_INT(COUCH_C_NORMAL, Couch_TargetBehaviour(COUCH_HELD_NONE, 0));
    ASSERT_EQ_INT(COUCH_C_DISCRET, Couch_TargetBehaviour(COUCH_HELD_NONE, 1));
}

/* Toggle running: a press starts and stops it; stopping, or a fight press, ends it. */
static void test_run_latch(void) {
    ASSERT_EQ_INT(1, Couch_RunLatch(0, 1, 1, 0)); /* press while walking: runs */
    ASSERT_EQ_INT(1, Couch_RunLatch(1, 0, 1, 0)); /* keeps running */
    ASSERT_EQ_INT(0, Couch_RunLatch(1, 1, 1, 0)); /* press again: stops */
    ASSERT_EQ_INT(0, Couch_RunLatch(1, 0, 0, 0)); /* stick back at centre: stops */
    ASSERT_EQ_INT(0, Couch_RunLatch(1, 0, 1, 1)); /* fight pressed: stops */
    ASSERT_EQ_INT(0, Couch_RunLatch(0, 1, 0, 0)); /* a press standing still does not stick */
}

static void test_only_the_everyday_four(void) {
    ASSERT_TRUE(Couch_IsEveryday(0) && Couch_IsEveryday(3));
    ASSERT_TRUE(!Couch_IsEveryday(4) && !Couch_IsEveryday(-1));
}

static void test_hop(void) {
    ASSERT_TRUE(Couch_WantsHop(1, COUCH_C_NORMAL));
    ASSERT_TRUE(Couch_WantsHop(1, COUCH_C_AGRESSIF));
    ASSERT_TRUE(Couch_WantsHop(1, COUCH_C_DISCRET));
    ASSERT_TRUE(!Couch_WantsHop(0, COUCH_C_NORMAL));  /* no press */
    ASSERT_TRUE(!Couch_WantsHop(1, COUCH_C_SPORTIF)); /* Sporty jumps itself */
    ASSERT_TRUE(!Couch_WantsHop(1, 4));               /* not one of the four */
}

static void test_hop_settles(void) {
    ASSERT_TRUE(!Couch_HopSettled(0, 1, 800));                             /* just landed */
    ASSERT_TRUE(!Couch_HopSettled(799, 1, 800));                           /* not yet */
    ASSERT_TRUE(!Couch_HopSettled(800, 0, 800));                           /* mid-loop */
    ASSERT_TRUE(Couch_HopSettled(800, 1, 800));                            /* loop comes round */
    ASSERT_TRUE(Couch_HopSettled(800 + COUCH_HOP_SETTLE_LOOP_MS, 0, 800)); /* the cap */
    ASSERT_TRUE(Couch_HopSettled(0, 1, 0));                                /* 0: at once on the loop */
}

static void test_jump_hold(void) {
    ASSERT_TRUE(Couch_JumpNow(1, 0, 1, 0, 500));    /* moving: at once */
    ASSERT_TRUE(!Couch_JumpNow(1, 0, 0, 499, 500)); /* standing: a tap does not jump */
    ASSERT_TRUE(Couch_JumpNow(1, 0, 0, 500, 500));  /* standing: held long enough */
    ASSERT_TRUE(!Couch_JumpNow(1, 1, 1, 900, 500)); /* one jump a press */
    ASSERT_TRUE(!Couch_JumpNow(0, 0, 1, 0, 500));   /* not down */
    ASSERT_TRUE(Couch_JumpNow(1, 0, 0, 0, 0));      /* 0: at once standing too */
}

static void test_settles(void) {
    ASSERT_TRUE(Couch_Settles(COUCH_C_SPORTIF, COUCH_C_NORMAL));
    ASSERT_TRUE(Couch_Settles(COUCH_C_AGRESSIF, COUCH_C_DISCRET));
    ASSERT_TRUE(!Couch_Settles(COUCH_C_NORMAL, COUCH_C_SPORTIF));   /* a run starts at once */
    ASSERT_TRUE(!Couch_Settles(COUCH_C_SPORTIF, COUCH_C_AGRESSIF)); /* a fight starts at once */
    ASSERT_TRUE(!Couch_Settles(COUCH_C_NORMAL, COUCH_C_DISCRET));   /* the toggle is at once */
}

int main(void) {
    RUN_TEST(test_behaviour_numbers_match_the_game);
    RUN_TEST(test_one_trigger);
    RUN_TEST(test_both_triggers_last_pressed_wins);
    RUN_TEST(test_target_behaviour);
    RUN_TEST(test_run_latch);
    RUN_TEST(test_only_the_everyday_four);
    RUN_TEST(test_hop);
    RUN_TEST(test_hop_settles);
    RUN_TEST(test_settles);
    RUN_TEST(test_jump_hold);
    TEST_SUMMARY();
    return test_failures != 0;
}
