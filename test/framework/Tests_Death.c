#include "TestFramework.h"
#include "Globals.h"
#include "GlobalsBase.h"

static creature *monst;
static item *theItem;

static void death_setup(void) {
    clearMonsters();
    clearArena();
    // Death tests must not inherit wizard-mode starting gear (notably the
    // reflection armor, which would bounce bolts back and prevent the death).
    clearPack();
    setPlayerHealth(1);
    revealCell(getPlayerPos());
}

static creature *spawn_test_monster(enum monsterTypes monstTyp, short xOffset) {
    monst = spawnMonster(monstTyp, posOffset(getPlayerPos(), xOffset, 0));
    makeMonsterHostile(monst);
    revealCell(monsterPosition(monst));
    return monst;
}

static boolean wait_until_dead_step(void) {
    if (!isPlayerDead() && turnNumber() < 1000) {
        restOneTurn();
        return true; // Keep going
    }
    return false; // Done
}

static boolean death_verify(void) {
    TEST_ASSERT(isPlayerDead() && turnNumber() < 1000, "player should have died");
    return !testFailed;
}

// BR10001 — killed by monster melee
static void melee_death_setup(void) {
    death_setup();
    spawn_test_monster(MK_TROLL, 1);
    applyStatusToPlayer(STATUS_PARALYZED, 100);
}

static boolean melee_death_verify(void) {
    TEST_ASSERT(isPlayerDead() && turnNumber() < 1000, "player should have died");
    TEST_ASSERT(playerDeathWasAttributedTo("troll"),
                "death should be attributed to the troll whose melee attack killed the player");
    return !testFailed;
}

// BR10005 — starvation
static void starve_setup(void) {
    death_setup();
    setPlayerNutrition(0);
}

static boolean starvation_death_verify(void) {
    TEST_ASSERT(isPlayerDead() && turnNumber() < 1000, "player should have died");
    TEST_ASSERT(playerDeathWasAttributedTo("Starved to death"),
                "death should be attributed to starvation");
    return !testFailed;
}

// BR10006 — poison
static void poison_death_setup(void) {
    death_setup();
    poisonPlayer(10, 100);
}

static boolean poison_death_verify(void) {
    TEST_ASSERT(isPlayerDead() && turnNumber() < 1000, "player should have died");
    TEST_ASSERT(playerDeathWasAttributedTo("Died from poison"),
                "death should be attributed to poison");
    return !testFailed;
}

// BR10007 — burning
static void burn_death_setup(void) {
    death_setup();
    applyStatusToPlayer(STATUS_BURNING, 10);
}

static boolean burning_death_verify(void) {
    TEST_ASSERT(isPlayerDead() && turnNumber() < 1000, "player should have died");
    TEST_ASSERT(playerDeathWasAttributedTo("Burned to death"),
                "death should be attributed to burning");
    return !testFailed;
}

// BR10008 — lava
static void lava_death_setup(void) {
    death_setup();
    setTerrain(player.loc, LAVA);
}

static boolean lava_death_verify(void) {
    TEST_ASSERT(isPlayerDead() && turnNumber() < 1000, "player should have died");
    TEST_ASSERT(playerDeathWasAttributedTo("Killed by lava"),
                "death should be attributed to lava");
    return !testFailed;
}

// BR10009 — explosive terrain
static void explosive_death_setup(void) {
    death_setup();
    spawn_test_monster(MK_EXPLOSIVE_BLOAT, 1);
}

static boolean explosive_death_verify(void) {
    TEST_ASSERT(isPlayerDead() && turnNumber() < 1000, "player should have died");
    TEST_ASSERT(playerDeathWasAttributedTo("Killed by a violent explosion"),
                "death should be attributed to the explosive bloat's blast");
    return !testFailed;
}

// BR10002 — killed by monster bolt
static void bolt_death_setup(void) {
    death_setup();

    // TODO: Pick random damage-bolt casting monsters to kill the player with.
    spawn_test_monster(MK_SPARK_TURRET, 2);
}

static boolean bolt_death_verify(void) {
    death_verify();
    TEST_ASSERT(playerDeathWasAttributedTo("spark turret"),
                "death should be attributed to the spark turret whose bolt killed the player");
    return !testFailed;
}

// BR10011 — killed by fall
static void fall_death_setup(void) {
    death_setup();
    setTerrain(player.loc, CHASM);
}

static boolean fall_death_verify(void) {
    TEST_ASSERT(isPlayerDead() && turnNumber() < 1000, "player should have died");
    TEST_ASSERT(playerDeathWasAttributedTo("Killed by a fall"),
                "death should be attributed to the fall");
    return !testFailed;
}

// BR10004 — drained by cursed ring
static void cursed_ring_death_setup(void) {
    death_setup();
    spawn_test_monster(MK_KRAKEN, 1);   // Kraken out of water is helpless

    // Cursed ring
    item *ring = givePlayerItem(RING, RING_TRANSFERENCE, -10);
    curseItem(ring);
    TEST_ASSERT(itemIsCursed(ring), "setup: the transference ring should be cursed");
    equip(ring);
}

static boolean cursed_ring_death_step(void) {
    moveRight(); // Attack monster
    if (isPlayerDead()) return false;
    return true;
}

static boolean cursed_ring_death_verify(void) {
    TEST_ASSERT(isPlayerDead() && turnNumber() < 1000, "player should have died");
    TEST_ASSERT(playerDeathWasAttributedTo("Drained by a cursed ring"),
                "death should be attributed to the cursed ring's transference drain");
    return !testFailed;
}

// BR10003 — killed by reflected bolt
static void reflected_bolt_death_setup(void) {
    death_setup();
    // Clear a straight line to the guardian so the bolt reaches it instead of
    // stopping at a wall placed differently by each variant.
    setArenaRadius(6, FLOOR);
    spawn_test_monster(MK_GUARDIAN, 4);

    // TODO: Test different damaging bolts (fire, lightning, etc)
    theItem = givePlayerItem(STAFF, STAFF_LIGHTNING, 10);
    theItem->charges = 100;
}

static boolean reflected_bolt_death_step(void) {
    playerZapsAt(theItem, monst);
    if (isPlayerDead()) return false;
    return true;
}

// BR10010 — damaging terrain
static void damaging_death_setup(void) {
    death_setup();
    setTerrain(player.loc, STEAM);
}

static boolean damaging_death_verify(void) {
    TEST_ASSERT(isPlayerDead() && turnNumber() < 1000, "player should have died");
    TEST_ASSERT(playerDeathWasAttributedTo("Killed by a cloud of scalding steam"),
                "death should be attributed to the damaging terrain");
    return !testFailed;
}

const testCase tests_death[] = {
    { "BR10001_melee_death",          melee_death_setup,          wait_until_dead_step, melee_death_verify },
    { "BR10005_starvation",          starve_setup,               wait_until_dead_step, starvation_death_verify },
    { "BR10006_poison_death",         poison_death_setup,         wait_until_dead_step, poison_death_verify },
    { "BR10007_burning_death",        burn_death_setup,           wait_until_dead_step, burning_death_verify },
    { "BR10008_lava_death",           lava_death_setup,           wait_until_dead_step, lava_death_verify },
    { "BR10009_explosive_death",      explosive_death_setup,      wait_until_dead_step, explosive_death_verify },
    { "BR10002_bolt_death",           bolt_death_setup,           wait_until_dead_step, bolt_death_verify },
    { "BR10011_fall_death",           fall_death_setup,           wait_until_dead_step, fall_death_verify },
    { "BR10004_cursed_ring",          cursed_ring_death_setup,    cursed_ring_death_step, cursed_ring_death_verify },
    { "BR10003_reflected_bolt_death", reflected_bolt_death_setup, reflected_bolt_death_step, death_verify },
    { "BR10010_damaging_death",       damaging_death_setup,       wait_until_dead_step, damaging_death_verify },
    { NULL, NULL, NULL, NULL }
};
