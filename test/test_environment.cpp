#include <gtest/gtest.h>

#include <array>
#include <string>
#include <vector>

#include "header/AsciiArt.h"
#include "header/environment.h"
#include "header/terminal.h"

namespace
{
const std::string kBody = TerminalControl::tc_color(35, 125, 235);
const std::string kBumper = TerminalControl::tc_color(225, 215, 65);
const std::string kTyre = TerminalControl::tc_color(220, 220, 225);

std::array<EnvironmentObject, 4> make_environment_objects()
{
    return {{
        {{"A1", "A2"}, 2, 4},
        {{"B1", "B2", "B3"}, 3, 4},
        {{"C1", "C2"}, 2, 4},
        {{"D1", "D2", "D3"}, 3, 4},
    }};
}
} // namespace

TEST(CollectorDefaults, HasExpectedResourceValuesAndInactiveState)
{
    Collector collector;

    EXPECT_EQ(collector.Value, 150);
    EXPECT_EQ(collector.Height, 3);
    EXPECT_EQ(collector.Width, 3);
    EXPECT_FALSE(collector.isActive);
}

TEST(CollectorReset, PlacesCollectorAtTopOfRequestedLane)
{
    Collector collector;
    const Screen odd_screen{40, 101};
    const int center_x = (odd_screen.Col - collector.Width) / 2; // (101 - 3) / 2 = 49
    const int expected_x[3] = {center_x - 12, center_x, center_x + 12};

    for (int lane = 0; lane < 3; ++lane)
    {
        collector.xPosition = 0;
        collector.yPosition = 99;
        collector.reset_collector(odd_screen, lane);

        EXPECT_EQ(collector.xPosition, expected_x[lane]);
        EXPECT_EQ(collector.yPosition, 5);
    }

    // Even width is adjusted to the next odd number (100 -> 101).
    const Screen even_screen{40, 100};
    for (int lane = 0; lane < 3; ++lane)
    {
        collector.reset_collector(even_screen, lane);
        EXPECT_EQ(collector.xPosition, expected_x[lane]);
        EXPECT_EQ(collector.yPosition, 5);
    }
}

TEST(CollectorReset, LeavesActiveFlagUnchanged)
{
    Collector collector;
    const Screen screen{40, 101};

    collector.isActive = false;
    collector.reset_collector(screen, 0);
    EXPECT_FALSE(collector.isActive);

    collector.isActive = true;
    collector.reset_collector(screen, 1);
    EXPECT_TRUE(collector.isActive);
}

TEST(CollectorManage, MovesDownUntilBottomEdgeThenDeactivates)
{
    Collector collector;
    const Screen screen{30, 100}; // deactivates when yPosition + 3 >= 29 (yPosition >= 26)
    collector.isActive = true;
    collector.yPosition = 5;

    collector.manage_collector(screen);
    EXPECT_EQ(collector.yPosition, 6);
    EXPECT_TRUE(collector.isActive);

    collector.yPosition = 25;
    collector.manage_collector(screen); // 25 + 3 = 28 < 29 -> still moves and stays active
    EXPECT_EQ(collector.yPosition, 26);
    EXPECT_TRUE(collector.isActive);

    collector.manage_collector(screen); // 26 + 3 = 29 >= 29 -> deactivates
    EXPECT_FALSE(collector.isActive);
    EXPECT_EQ(collector.yPosition, 26);
}

TEST(CollectorCollision, DetectsOverlapWithPlayerBounds)
{
    Collector collector;
    collector.xPosition = 50; // width 3 -> 50..53
    collector.yPosition = 20; // height 3 -> 20..23

    Cars player(kBody, kBumper, kTyre); // width 9, height 7

    player.xPosition = 50;
    player.yPosition = 20;
    EXPECT_TRUE(collector.collision(player));

    // Horizontal touching and separation using player width (9) and collector width (3).
    player.xPosition = 41; // 41 + 9 == 50
    player.yPosition = 20;
    EXPECT_TRUE(collector.collision(player));

    player.xPosition = 40; // 40 + 9 == 49 < 50
    EXPECT_FALSE(collector.collision(player));

    player.xPosition = 53; // 53 == collector right edge
    EXPECT_TRUE(collector.collision(player));

    player.xPosition = 54;
    EXPECT_FALSE(collector.collision(player));
}

TEST(CollectorCollision, RespectsVerticalBounds)
{
    Collector collector;
    collector.xPosition = 50;
    collector.yPosition = 20;

    Cars player(kBody, kBumper, kTyre);
    player.xPosition = 50;

    player.yPosition = 13; // 13 + 7 == 20
    EXPECT_TRUE(collector.collision(player));

    player.yPosition = 12; // 12 + 7 == 19 < 20
    EXPECT_FALSE(collector.collision(player));

    player.yPosition = 23;
    EXPECT_TRUE(collector.collision(player));

    player.yPosition = 24;
    EXPECT_FALSE(collector.collision(player));
}

TEST(CollectorRender, SpawnCollectorDrawsThreeRowsAtCursorPositions)
{
    Collector collector;
    collector.Model = fuel_collector;
    collector.xPosition = 37;
    collector.yPosition = 12;

    const std::string expected =
        TerminalControl::move_cursor(12, 37) + fuel_collector[0] +
        TerminalControl::move_cursor(13, 37) + fuel_collector[1] +
        TerminalControl::move_cursor(14, 37) + fuel_collector[2];

    EXPECT_EQ(collector.spawn_collector(), expected);
}

TEST(GroundSystemRender, DrawsVisibleBlocksOnBothSidesOfTrackWithinScreen)
{
    auto objects = make_environment_objects();
    GroundSystem ground(objects.data());

    const Track track{30, 12, 17, 100};
    const Screen screen{40, 120};

    const int width = 4;
    const int center_offset = (track.GroundSize - width) / 2; // (17 - 4) / 2 = 6
    const int left_x = (track.TrackStart + 2) + center_offset;
    const int right_x = track.TrackEnd - (track.GroundSize - center_offset);

    const std::string output = ground.render(track, screen);
    ASSERT_FALSE(output.empty());

    // First pattern block starting at y == 0 is objects[0] ("A1", "A2").
    EXPECT_NE(output.find(TerminalControl::move_cursor(0, left_x) + "A1"), std::string::npos);
    EXPECT_NE(output.find(TerminalControl::move_cursor(1, left_x) + "A2"), std::string::npos);
    EXPECT_NE(output.find(TerminalControl::move_cursor(0, right_x) + "A1"), std::string::npos);
    EXPECT_NE(output.find(TerminalControl::move_cursor(1, right_x) + "A2"), std::string::npos);

    // No off-screen negative row coordinates should be emitted.
    EXPECT_EQ(output.find("\033[-"), std::string::npos);
}

TEST(GroundSystemRender, ClampsCenterOffsetWhenArtIsWiderThanGround)
{
    std::array<EnvironmentObject, 4> wide_objects;
    for (int i = 0; i < 4; ++i)
    {
        wide_objects[i] = {{"W1W1", "W2W2"}, 2, 25}; // Width 25 > GroundSize 17
    }

    GroundSystem ground(wide_objects.data());
    const Track track{30, 12, 17, 100};
    const Screen screen{40, 120};

    // center_offset is clamped to 0.
    const int left_x = track.TrackStart + 2;
    const int right_x = track.TrackEnd - track.GroundSize;

    const std::string output = ground.render(track, screen);
    EXPECT_NE(output.find(TerminalControl::move_cursor(0, left_x) + "W1W1"), std::string::npos);
    EXPECT_NE(output.find(TerminalControl::move_cursor(0, right_x) + "W1W1"), std::string::npos);
}

TEST(GroundSystemUpdate, ScrollsBlocksDownBySpeed)
{
    auto objects = make_environment_objects();
    GroundSystem ground(objects.data());

    const Track track{30, 12, 17, 100};
    const Screen screen{40, 120};
    const int center_offset = (track.GroundSize - 4) / 2;
    const int left_x = (track.TrackStart + 2) + center_offset;

    EXPECT_EQ(ground.render(track, screen), ground.render(track, screen));

    ground.update(0);
    EXPECT_NE(ground.render(track, screen).find(TerminalControl::move_cursor(0, left_x) + "A1"), std::string::npos);

    ground.update(3);
    const std::string after_scroll = ground.render(track, screen);
    EXPECT_NE(after_scroll.find(TerminalControl::move_cursor(3, left_x) + "A1"), std::string::npos);
    EXPECT_NE(after_scroll.find(TerminalControl::move_cursor(4, left_x) + "A2"), std::string::npos);
    EXPECT_EQ(after_scroll.find(TerminalControl::move_cursor(0, left_x) + "A1"), std::string::npos);
}

TEST(GroundSystemUpdate, RecyclesBlocksOverLongRunsWithoutLosingContent)
{
    auto objects = make_environment_objects();
    GroundSystem ground(objects.data());

    const Track track{30, 12, 17, 100};
    const Screen screen{40, 120};

    const size_t initial_size = ground.render(track, screen).size();
    ASSERT_GT(initial_size, 0u);

    for (int step = 0; step < 600; ++step)
    {
        ground.update(5);
        const std::string frame = ground.render(track, screen);

        ASSERT_FALSE(frame.empty()) << "Ground became empty at step " << step;
        // Belt size is fixed, so output size must remain bounded (no unbounded growth).
        ASSERT_LT(frame.size(), initial_size * 3);
    }
}
