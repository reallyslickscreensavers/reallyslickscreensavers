/*
 * Tests for the starfield saver.
 *
 * starfield is the only saver that already has a windows.h-free settings header
 * (starfieldSettings.h, tested separately in test_starfieldSettings.cpp), so it
 * is the one place clamping can be checked against the saver's own readRegistry
 * rather than only in isolation. Shared scaffolding lives in
 * support/saver_test_common.h.
 */

#include "support/saver_test_common.h"

// For dFrameRateLimit and registryPath, which the framework declares.
#include <rsWin32Saver/rsWin32Saver.h>

#include <limits>
#include <vector>

#include "resource.h"
#include "starfieldSettings.h"
// The saver's module state, reached through its accessor rather than through
// externs of our own. Task 6 in docs/MAINTENANCE.md: the suite declaring
// "extern int dNumStars;" is itself a cpp:S5421 finding, and starfield is the
// first saver to have somewhere better to reach.
#include "starfieldState.h"

using starfieldState::state;

// starfield.cpp has no header; its contract with the framework is by name.
void setDefaults();
void readRegistry();
void initControls(HWND hdlg);
LONG screenSaverProc(HWND hwnd, UINT msg, WPARAM wpm, LPARAM lpm);
INT_PTR CALLBACK aboutProc(HWND hdlg, UINT msg, WPARAM wpm, LPARAM lpm);
INT_PTR CALLBACK screenSaverConfigureDialog(HWND hdlg, UINT msg, WPARAM wpm, LPARAM lpm);

namespace {

class Starfield : public savertest::SaverFixture {
protected:
    void SetUp() override {
        rsRandGen().seed(savertest::kTestSeed);
        setDefaults();
    }
};

// The settings this saver reads and the ranges its own header declares.
// Built once: both cases below assert against the same list, and writing it
// out twice is what tripped the duplication gate.
std::vector<savertest::RangedSetting> declaredRanges() {
    return {
        savertest::Ranged("dNumStars", state().dNumStars, starfieldSettings::kNumStars),
        savertest::Ranged("dSpeed", state().dSpeed, starfieldSettings::kSpeed),
        savertest::Ranged("dStarSize", state().dStarSize, starfieldSettings::kStarSize),
    };
}

}  // namespace

// --- the harness itself ----------------------------------------------------

TEST(StarfieldHarness, SaverBodyWasActuallyCompiled) {
    // Guards the WIN32-define trap: without it the saver preprocesses away and
    // every other test passes against an empty translation unit.
    setDefaults();
    EXPECT_EQ(state().dNumStars, starfieldSettings::kDefaultNumStars);
    EXPECT_EQ(state().dSpeed, starfieldSettings::kDefaultSpeed);
    EXPECT_EQ(state().dStarSize, starfieldSettings::kDefaultStarSize);
}

TEST(StarfieldHarness, DefaultsSitInsideTheDeclaredRanges) {
    // The header declares the ranges and the saver picks the defaults; nothing
    // else checks that the two agree.
    setDefaults();
    EXPECT_TRUE(savertest::SettingsWithinDeclaredRanges(declaredRanges()));
}

// --- a frame ---------------------------------------------------------------

TEST_F(Starfield, FrameLeavesTheMatrixStackBalanced) {
    start();
    draw();
    EXPECT_TRUE(savertest::MatrixStackBalanced());
}

TEST_F(Starfield, FramePairsBeginAndEnd) {
    start();
    draw();
    EXPECT_TRUE(savertest::PrimitivesPaired());
}

TEST_F(Starfield, PrimitiveVertexCountsAreLegal) {
    start();
    draw();
    EXPECT_TRUE(savertest::VertexCountsLegal());
}

TEST_F(Starfield, DoesNotLeakEnableState) {
    start();
    draw();
    EXPECT_TRUE(savertest::NoEnableStateLeaked());
}

TEST_F(Starfield, DrawsEveryStarOncePerFrame) {
    // starfield buckets its stars by point size and opens one GL_POINTS block
    // per non-empty bucket, so the block count follows how many distinct sizes
    // happen to be on screen - not one, and not one per star. The invariant
    // that does hold is that every star is drawn exactly once.
    state().dNumStars = 200;
    start();
    draw();

    const int blocks = countPrimitives(GL_POINTS);
    EXPECT_GE(blocks, 1);
    EXPECT_LE(blocks, starfieldSettings::kStarSize.hi) << "at most one block per size bucket";
    EXPECT_EQ(glstub::trace().totalVertices(), static_cast<unsigned long long>(state().dNumStars))
        << "one vertex per star, however they are bucketed";
}

TEST_F(Starfield, MoreStarsMeansMoreVertices) {
    state().dNumStars = 150;
    start();
    draw();
    EXPECT_EQ(glstub::trace().totalVertices(), 150u);

    stop();                 // change counts only while nothing is allocated
    state().dNumStars = 1500;
    start();
    draw();
    EXPECT_EQ(glstub::trace().totalVertices(), 1500u);
}

// Added in step 3, before the NaN-guard rewrite (Task 12 in
// docs/MAINTENANCE.md), and expected to pass both before and after it: this is
// not new defect coverage, starfield.cpp already clamps bucket > maxStarSize.
// It exists so the rewrite cannot silently drop that clamp unnoticed.
// readRegistry clamps dStarSize, so this is a backstop on a raw array index
// rather than the primary bound.
TEST_F(Starfield, AnOversizedStarSizeStaysInsideTheSizeBuckets) {
    state().dStarSize = 10000;      // stop-change-start: set before start()
    start();
    draw();

    EXPECT_EQ(glstub::trace().totalVertices(), static_cast<unsigned long long>(state().dNumStars));
    EXPECT_LE(countPrimitives(GL_POINTS), starfieldSettings::kStarSize.hi);
}

// The step-4 guard (Task 12 in docs/MAINTENANCE.md). A NaN frameTime makes
// starZ, and therefore brightness and size, NaN for every star. Both the old
// `size < 1.0f` and `bucket > maxStarSize` tests are comparisons a NaN passes
// through, which is how a NaN size used to reach sizeBuckets[] as a raw,
// out-of-bounds index; the rewritten guard is an is-in-range test, so a NaN
// falls to bucket 1 like everything else that is not in range. Under the
// guard every star lands in that one bucket, so exactly one GL_POINTS batch
// is emitted.
TEST_F(Starfield, NanFrameTimeKeepsStarsInsideTheSizeBuckets) {
    start();
    state().frameTime = std::numeric_limits<float>::quiet_NaN();

    draw();

    EXPECT_EQ(countPrimitives(GL_POINTS), 1);
    EXPECT_EQ(glstub::trace().countCalls("glPointSize"), 1);
    EXPECT_EQ(glstub::trace().totalVertices(), static_cast<unsigned long long>(state().dNumStars));

    state().frameTime = 0.0f;
}

// The Task 12 tripwire (docs/MAINTENANCE.md): the only test that would notice
// a private rsRandi/rsRandf/rsRandGen copy returning to starfield.cpp. If the
// two runs below disagree, the fix is to equalise them - look for an
// asymmetry in frame count, in frameTime at either warm-up, or in generator
// state between the seed and the first start() - never to weaken the
// EXPECT_EQ below. Weakening it would silently discard the only regression
// tripwire the ODR fix has.
TEST_F(Starfield, StarLayoutRepeatsForTheSameSeed) {
    state().dNumStars = 50;
    state().dSpeed = starfieldSettings::kSpeed.hi;  // both set before any start(), stop-change-start

    rsRandGen().seed(savertest::kTestSeed);
    // Immediately before start(): start() draws a warm-up frame it then
    // discards, and draw() is the only consumer of frameTime while idleProc is
    // the only writer, so at zero that frame moves nothing - no star can fail
    // the respawn test at starfield.cpp:124-126, and no rsRandf is drawn. That
    // is what makes both runs below enter their 40-frame loops with identical
    // generator state.
    state().frameTime = 0.0f;
    start();
    const std::vector<float> initialZ = state().starZ;

    for (int f = 0; f < 40; ++f) {
        // frameTime must be set inside the loop, before each draw() - idleProc
        // is otherwise its only writer, and at zero the frame simulates
        // nothing (see tests/test_skyrocket.cpp).
        state().frameTime = 1.0f;
        draw();
    }

    const std::vector<float> expectedZ = state().starZ;
    const std::vector<float> expectedV = state().starV;
    stop();

    rsRandGen().seed(savertest::kTestSeed);
    state().frameTime = 0.0f;
    start();

    for (int f = 0; f < 40; ++f) {
        state().frameTime = 1.0f;
        draw();
    }

    EXPECT_EQ(state().starZ, expectedZ);
    EXPECT_EQ(state().starV, expectedV);

    // Only the respawn block (starfield.cpp:124-131) raises starZ, via
    // farZ - rsRandf(10.0f), so counting stars whose final starZ exceeds their
    // initial entry proves that block ran, rather than assuming it. At
    // dSpeed == kSpeed.hi, baseSpeed == 50 and starV >= 0.15, so every star
    // loses at least 7.5 units of starZ per frame; 40 frames drives every one
    // of them through the respawn block at least once, by arithmetic rather
    // than luck.
    int respawned = 0;
    for (size_t i = 0; i < state().starZ.size(); ++i) {
        if (state().starZ[i] > initialZ[i]) ++respawned;
    }
    EXPECT_GT(respawned, 0);

    state().frameTime = 0.0f;
}

// --- framework entry points ------------------------------------------------

TEST_F(Starfield, IdleProcSkipsDrawingWhenNotReady) {
    start();
    state().readyToDraw = 0;
    glstub::reset();

    idleProc();

    EXPECT_EQ(glstub::trace().totalVertices(), 0u);
    state().readyToDraw = 1;
}

TEST(StarfieldFramework, ScreenSaverProcInitialisesOnCreateAndTearsDownOnDestroy) {
    setDefaults();
    state().readyToDraw = 0;

    screenSaverProc(testsupport::hostWindow(), WM_CREATE, 0, 0);
    EXPECT_EQ(state().readyToDraw, 1);

    screenSaverProc(testsupport::hostWindow(), WM_DESTROY, 0, 0);
    EXPECT_EQ(state().readyToDraw, 0);
}

TEST(StarfieldFramework, ReadRegistryLeavesEverySettingInsideItsDeclaredRange) {
    // The postcondition holds on both paths through readRegistry, but not for
    // the same reason: where a registry key exists, clampToRange enforces it
    // (starfield.cpp:332-338, below the early return at :325-326); where no
    // key exists, it holds only because setDefaults() already picked values
    // inside range, exactly like every other saver.
    state().dNumStars = -1;
    state().dSpeed = 100000;
    state().dStarSize = -50;

    readRegistry();

    EXPECT_TRUE(savertest::SettingsWithinDeclaredRanges(declaredRanges()));
}

// --- dialog procedures -----------------------------------------------------

TEST(StarfieldDialogs, AboutProcColoursTheWebPageLabel) {
    EXPECT_TRUE(savertest::AboutProcColoursTheWebPageLabel(aboutProc));
}

TEST(StarfieldDialogs, AboutProcIgnoresMessagesItDoesNotHandle) {
    EXPECT_TRUE(savertest::IgnoresUnhandledMessages(aboutProc));
}

TEST(StarfieldDialogs, InitControlsRunsWithoutADialog) {
    setDefaults();
    EXPECT_NO_FATAL_FAILURE(initControls(nullptr));
}

TEST(StarfieldDialogs, ConfigureDialogHandlesTheStandardMessages) {
    EXPECT_TRUE(savertest::ConfigureDialogInitialisesAndCancels(screenSaverConfigureDialog));
    EXPECT_TRUE(savertest::IgnoresUnhandledMessages(screenSaverConfigureDialog));
}

TEST(StarfieldDialogs, ConfigureDialogRestoresDefaults) {
    setDefaults();
    const int defaultStars = state().dNumStars;
    state().dNumStars = 7;

    screenSaverConfigureDialog(nullptr, WM_COMMAND, DEFAULTS, 0);

    EXPECT_EQ(state().dNumStars, defaultStars);
}

TEST(StarfieldDefaults, FrameRateLimitStartsAtTheSharedDefault) {
    dFrameRateLimit = 144;
    setDefaults();
    EXPECT_EQ(dFrameRateLimit, rssaver::kDefaultFrameRateLimit);
}
