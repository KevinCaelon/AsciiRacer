#include <gtest/gtest.h>

#include <set>
#include <string>

#include "header/AsciiArt.h"
#include "header/cars.h"
#include "header/environment.h"
#include "header/gameSettings.h"
#include "test_helpers.h"

TEST(GameSettingsData, GameStateDefaultsMatchExpectedStartingValues)
{
    GameState state;

    EXPECT_EQ(state.GameTick, 0u);
    EXPECT_DOUBLE_EQ(state.GameTime, 0.0);
    EXPECT_EQ(state.GameSpeed, 5);
}

TEST(GameSettingsData, ScreenModesAreDistinct)
{
    std::set<ScreenMode> modes = {MainMenu, Gameplay, ScoreBoard, Pause};
    EXPECT_EQ(modes.size(), 4u);
}

TEST(GameSettingsData, TrafficDistributionsAreBinaryAndAlwaysPassable)
{
    // main.cpp selects seeds with random_int(0, 4), so 5 patterns are required.
    ASSERT_EQ(traffic_distributions.size(), 5u);

    for (const auto& dist : traffic_distributions)
    {
        const int* rows[3] = {dist.FirstRow, dist.SecondRow, dist.ThirdRow};

        for (const int* row : rows)
        {
            int occupied_lanes = 0;
            for (int lane = 0; lane < 3; ++lane)
            {
                EXPECT_TRUE(row[lane] == 0 || row[lane] == 1);
                occupied_lanes += row[lane];
            }

            // At least one lane must remain open so traffic never blocks all 3 lanes.
            EXPECT_LE(occupied_lanes, 2);
        }
    }
}

TEST(GameSettingsData, CarDesignsProvideValidColorPalettes)
{
    // main.cpp picks car designs with random_int(0, 5).
    ASSERT_EQ(car_designs.size(), 6u);

    for (const auto& design : car_designs)
    {
        EXPECT_FALSE(design.Body.empty());
        EXPECT_FALSE(design.Bumper.empty());
        EXPECT_FALSE(design.Tyre.empty());

        EXPECT_EQ(design.Body.rfind("\033[38;2;", 0), 0u);
        EXPECT_EQ(design.Bumper.rfind("\033[38;2;", 0), 0u);
        EXPECT_EQ(design.Tyre.rfind("\033[38;2;", 0), 0u);
    }
}

TEST(ArtAssets, CollectorSpritesMatchCollectorHeight)
{
    const Collector collector;

    ASSERT_EQ(fuel_collector.size(), 3u);
    ASSERT_EQ(tyre_collector.size(), 3u);
    EXPECT_EQ(static_cast<int>(fuel_collector.size()), collector.Height);
    EXPECT_EQ(static_cast<int>(tyre_collector.size()), collector.Height);
}

TEST(ArtAssets, FixedScreenArtMatchesDeclaredDimensions)
{
    EXPECT_EQ(game_difficulty.size(), static_cast<size_t>(game_difficulty_rows));
    EXPECT_EQ(upper_infotainment_screen.size(), static_cast<size_t>(upper_infotainment_screen_rows));
    EXPECT_EQ(lower_infotainment_screen.size(), static_cast<size_t>(lower_infotainment_screen_rows));
    EXPECT_EQ(score_title.size(), 3u);
    EXPECT_FALSE(game_menu.empty());
}

TEST(ArtAssets, ChangeCarColorBuildsSevenRowSpriteWithSuppliedPalette)
{
    const std::string body = "<B>";
    const std::string bumper = "<P>";
    const std::string tyre = "<T>";

    const auto model = AsciiArt::change_car_color(body, bumper, tyre);

    ASSERT_EQ(model.size(), 7u);
    EXPECT_EQ(model[0], "<B>    _    ");
    EXPECT_EQ(model[1], " <T>0<B>=[_]=<T>0<B> ");
    EXPECT_EQ(model[2], R"(   /T\   )");
    EXPECT_EQ(model[3], "  |(o)|  ");
    EXPECT_EQ(model[4], R"(<T>[]<B>=\_/=<T>[]<B>)");
    EXPECT_EQ(model[5], "<P>  __<B>V<P>__  ");
    EXPECT_EQ(model[6], "<P> '-----'  ");
}

TEST(ArtAssets, ChangingPalettePreservesVisibleCarShape)
{
    const auto plain = AsciiArt::change_car_color("", "", "");
    const auto colored = AsciiArt::change_car_color(
        TerminalControl::tc_color(220, 40, 55),
        TerminalControl::tc_color(245, 245, 245),
        TerminalControl::tc_color(190, 190, 190));

    ASSERT_EQ(plain.size(), colored.size());

    for (size_t i = 0; i < plain.size(); ++i)
    {
        EXPECT_EQ(strip_ansi(colored[i]), plain[i]);
    }
}
