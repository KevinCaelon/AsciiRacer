#include <gtest/gtest.h>

#include <string>

#include "header/AsciiArt.h"
#include "header/render.h"
#include "header/terminal.h"
#include "test_helpers.h"

namespace
{
const std::string kBody = TerminalControl::tc_color(35, 125, 235);
const std::string kBumper = TerminalControl::tc_color(225, 215, 65);
const std::string kTyre = TerminalControl::tc_color(220, 220, 225);

std::string repeat_string(const std::string& s, int times)
{
    std::string out;
    for (int i = 0; i < times; ++i)
    {
        out += s;
    }
    return out;
}

GameplaySettings easy_settings()
{
    return GameplaySettings{12, 11, 5, 7};
}
} // namespace

TEST(RenderMainMenu, AlwaysShowsMenuOptionsAndPrompt)
{
    const std::string small = render::render_main_menu(20, 60);
    EXPECT_NE(small.find("Press the appropriate highlighted key"), std::string::npos);
    for (const auto& line : game_menu)
    {
        if (!line.empty())
        {
            EXPECT_NE(small.find(line), std::string::npos);
        }
    }
}

TEST(RenderMainMenu, SelectsTitleBasedOnTerminalSize)
{
    // Large: col > 140 && row > 40 -> big title.
    const std::string big = render::render_main_menu(45, 150);
    for (const auto& line : game_title_big)
    {
        EXPECT_NE(big.find(line), std::string::npos);
    }
    EXPECT_EQ(big.find(game_title_small[0]), std::string::npos);

    // Medium: col > 70 && row > 22 (but not big) -> small title.
    const std::string medium = render::render_main_menu(30, 80);
    for (const auto& line : game_title_small)
    {
        EXPECT_NE(medium.find(line), std::string::npos);
    }
    EXPECT_EQ(medium.find(game_title_big[0]), std::string::npos);

    // Boundary (col == 140, row == 40) is not strictly greater -> small title.
    const std::string boundary = render::render_main_menu(40, 140);
    EXPECT_NE(boundary.find(game_title_small[0]), std::string::npos);
    EXPECT_EQ(boundary.find(game_title_big[0]), std::string::npos);

    // Small terminal -> no logo title, still has menu.
    const std::string small = render::render_main_menu(20, 60);
    EXPECT_EQ(small.find(game_title_big[0]), std::string::npos);
    EXPECT_EQ(small.find(game_title_small[0]), std::string::npos);
}

TEST(RenderPauseMenu, CentersDifficultyPromptAndOptions)
{
    const Screen screen{40, 120};
    const std::string out = render::render_pause_menu(screen);

    EXPECT_NE(out.find("Select Difficulty"), std::string::npos);
    EXPECT_NE(out.find("Press the appropriate highlighted key"), std::string::npos);
    for (const auto& line : game_difficulty)
    {
        if (!line.empty())
        {
            EXPECT_NE(out.find(line), std::string::npos);
        }
    }

    const int pause_menu_height = game_difficulty_rows + 6;
    const int start_row = (screen.Row - pause_menu_height) / 2; // (40 - 17) / 2 = 11
    const std::string heading = "Select Difficulty";
    EXPECT_NE(out.find(TerminalControl::move_cursor(start_row, (screen.Col - static_cast<int>(heading.size())) / 2) + heading),
              std::string::npos);
    EXPECT_NE(out.find(TerminalControl::move_cursor(start_row + 2, (screen.Col - game_difficulty_cols) / 2) + game_difficulty[0]),
              std::string::npos);
}

TEST(RenderScore, GameOverShowsMessageAndScores)
{
    const Screen screen{40, 120};
    const std::string out = render::render_score(5000, 1234, screen, "Car crashed with incoming traffic");

    EXPECT_NE(out.find("GAME OVER"), std::string::npos);
    EXPECT_NE(out.find("Car crashed with incoming traffic"), std::string::npos);
    EXPECT_NE(out.find("HIGH SCORE: 5000"), std::string::npos);
    EXPECT_NE(out.find("YOUR SCORE: 1234"), std::string::npos);
    EXPECT_NE(out.find("Press [H] for Main Menu"), std::string::npos);
    EXPECT_EQ(out.find("SCOREBOARD"), std::string::npos);
}

TEST(RenderScore, EmptyMessageShowsScoreboardTitle)
{
    const Screen screen{40, 120};
    const std::string out = render::render_score(800, 150, screen, "");

    EXPECT_NE(out.find("SCOREBOARD"), std::string::npos);
    for (const auto& line : score_title)
    {
        EXPECT_NE(out.find(line), std::string::npos);
    }
    EXPECT_EQ(out.find("GAME OVER"), std::string::npos);
    EXPECT_NE(out.find("HIGH SCORE: 800"), std::string::npos);
    EXPECT_NE(out.find("YOUR SCORE: 150"), std::string::npos);
    EXPECT_NE(out.find("Press [H] for Main Menu"), std::string::npos);
}

TEST(RenderCar, PrintRaceCarDrawsEveryModelRowAndResetsColor)
{
    Cars car(kBody, kBumper, kTyre);
    car.xPosition = 44;
    car.yPosition = 12;

    std::string expected;
    int row_offset = 0;
    for (const auto& row : car.Model)
    {
        expected += TerminalControl::move_cursor(car.yPosition + row_offset, car.xPosition) + row + "\n";
        ++row_offset;
    }
    expected += TerminalControl::tc_color(255, 255, 255);

    EXPECT_EQ(render::print_race_car(&car), expected);
}

TEST(RenderGame, RecalculatesTrackGeometryAndDrawsTrackAndTelemetry)
{
    Cars player(kBody, kBumper, kTyre);
    player.xPosition = 80;
    player.yPosition = 30;
    player.HighScore = 777;

    Track track{0, 12, 17, 0};
    const Screen screen{40, 170}; // track_size = 5*12 + 10 = 70 -> start 50, end 120
    GameState state{};
    state.GameTick = 1;
    state.GameTime = 12.75;

    const std::string out = render::render_game(&player, screen, &track, &state, easy_settings());

    EXPECT_EQ(track.TrackStart, 50);
    EXPECT_EQ(track.TrackEnd, 120);

    EXPECT_NE(out.find(TerminalControl::move_cursor(5, 50) + "║║"), std::string::npos);
    EXPECT_NE(out.find(TerminalControl::move_cursor(5, 120) + "║║"), std::string::npos);
    EXPECT_NE(out.find(TerminalControl::move_cursor(5, 67) + "┃"), std::string::npos);
    EXPECT_NE(out.find(TerminalControl::move_cursor(5, 79) + "।"), std::string::npos);
    EXPECT_NE(out.find(TerminalControl::move_cursor(5, 91) + "।"), std::string::npos);
    EXPECT_NE(out.find(TerminalControl::move_cursor(5, 103) + "┃"), std::string::npos);

    EXPECT_NE(out.find("CAR CONTROL"), std::string::npos);
    EXPECT_NE(out.find("VEHICLE STATUS"), std::string::npos);
    EXPECT_NE(out.find("RACE TELEMETRY"), std::string::npos);
    EXPECT_NE(out.find("Chassis"), std::string::npos);
    EXPECT_NE(out.find("Tyre"), std::string::npos);
    EXPECT_NE(out.find("Fuel"), std::string::npos);

    // GameTime 12.75 is truncated to int seconds for display.
    EXPECT_NE(out.find("│   12s"), std::string::npos);

    // Narrow left margin falls back to short guide.
    EXPECT_NE(out.find("Press [A] and [D] for movement"), std::string::npos);
    EXPECT_NE(out.find("Avoid Grass and Collect fuel/tyre"), std::string::npos);
}

TEST(RenderGame, UsesFullGuideWhenLeftMarginIsWideEnough)
{
    Cars player(kBody, kBumper, kTyre);
    player.xPosition = 100;
    Track track{0, 12, 17, 0};
    const Screen wide_screen{45, 220}; // TrackStart = (220 - 70) / 2 = 75 >= 56
    GameState state{};
    state.GameTick = 1;

    const std::string out = render::render_game(&player, wide_screen, &track, &state, easy_settings());
    EXPECT_NE(out.find("Press [A] for moving Left   Press [D] for moving Right"), std::string::npos);
}

TEST(RenderGame, ComputesScoreFromGameTickAndDisplaysTelemetryBeforeScoreUpdate)
{
    Cars player(kBody, kBumper, kTyre);
    player.xPosition = 80; // safely inside the track
    player.Score = 42;
    player.HighScore = 777;

    Track track{0, 12, 17, 0};
    const Screen screen{45, 170};
    GameState state{};
    state.GameTick = 161; // not a multiple of 10 or 60 -> no resource degradation
    state.GameTime = 15.9;

    const std::string out = render::render_game(&player, screen, &track, &state, easy_settings());

    // Telemetry renders previous score and high score; Score field becomes tick * 0.25.
    EXPECT_NE(out.find("│   42"), std::string::npos);
    EXPECT_NE(out.find("│   777"), std::string::npos);
    EXPECT_NE(out.find("│   15s"), std::string::npos);
    EXPECT_EQ(player.Score, static_cast<int>(161 * 0.25)); // 40
}

TEST(RenderGame, DegradesFuelAndTyreEverySixtyTicks)
{
    Cars player(kBody, kBumper, kTyre);
    player.xPosition = 80; // safe lane: TrackStart(50)+GroundSize(17)=67, TrackEnd(120)-GroundSize(17)=103

    Track track{0, 12, 17, 0};
    const Screen screen{45, 170};
    GameState state{};
    const GameplaySettings settings = easy_settings(); // Fuel 11, Tyre 7, Chassis 5

    state.GameTick = 30; // multiple of 10 but not 60, and off ground -> no degradation
    render::render_game(&player, screen, &track, &state, settings);
    EXPECT_EQ(player.Fuel, 1000);
    EXPECT_EQ(player.TyreHealth, 1000);
    EXPECT_EQ(player.ChassisHealth, 1000);

    state.GameTick = 60; // multiple of 60 -> fuel and tyre degrade
    render::render_game(&player, screen, &track, &state, settings);
    EXPECT_EQ(player.Fuel, 1000 - settings.FuelDegradation);
    EXPECT_EQ(player.TyreHealth, 1000 - settings.TyreDegradation);
    EXPECT_EQ(player.ChassisHealth, 1000);
}

TEST(RenderGame, DrivingOnGroundDamagesTyreAndChassisEveryTenTicks)
{
    Cars player(kBody, kBumper, kTyre);
    Track track{0, 12, 17, 0};
    const Screen screen{45, 170}; // ground zones: x <= 67 or x >= 103
    GameState state{};
    state.GameTick = 20; // multiple of 10, not 60
    const GameplaySettings settings = easy_settings();

    // Left ground edge boundary.
    player.xPosition = 67;
    render::render_game(&player, screen, &track, &state, settings);
    EXPECT_EQ(player.TyreHealth, 1000 - settings.TyreDegradation);
    EXPECT_EQ(player.ChassisHealth, 1000 - settings.ChassisDegradation);
    EXPECT_EQ(player.Fuel, 1000);

    // Right ground zone.
    player.reset_car(screen, 30, 1);
    player.xPosition = 105;
    render::render_game(&player, screen, &track, &state, settings);
    EXPECT_EQ(player.TyreHealth, 1000 - settings.TyreDegradation);
    EXPECT_EQ(player.ChassisHealth, 1000 - settings.ChassisDegradation);

    // Just inside safe region (68) -> no ground damage on tick 20.
    player.reset_car(screen, 30, 1);
    player.xPosition = 68;
    render::render_game(&player, screen, &track, &state, settings);
    EXPECT_EQ(player.TyreHealth, 1000);
    EXPECT_EQ(player.ChassisHealth, 1000);
}

TEST(RenderGame, GroundAndPeriodicDamageStackAndMetersReflectPreTickValues)
{
    Cars player(kBody, kBumper, kTyre);
    player.xPosition = 40; // on left ground
    Track track{0, 12, 17, 0};
    const Screen screen{45, 170};
    GameState state{};
    state.GameTick = 0; // 0 % 60 == 0 and 0 % 10 == 0
    const GameplaySettings settings = easy_settings();

    const std::string out = render::render_game(&player, screen, &track, &state, settings);

    EXPECT_EQ(player.Fuel, 1000 - settings.FuelDegradation);
    EXPECT_EQ(player.TyreHealth, 1000 - 2 * settings.TyreDegradation);
    EXPECT_EQ(player.ChassisHealth, 1000 - settings.ChassisDegradation);

    // Infotainment is drawn before degradation, so all three meters start full.
    const std::string full_meter = "[" + repeat_string(block_full, 10) + "]";
    EXPECT_EQ(count_occurrences(out, full_meter), 3u);
}

TEST(RenderGame, MetersReflectPartialAndEmptyCapacities)
{
    Cars player(kBody, kBumper, kTyre);
    player.xPosition = 80; // safe lane, tick 1 -> no degradation
    player.Fuel = 500;
    player.TyreHealth = 0;
    player.ChassisHealth = 1000;

    Track track{0, 12, 17, 0};
    const Screen screen{45, 170};
    GameState state{};
    state.GameTick = 1;

    const std::string out = render::render_game(&player, screen, &track, &state, easy_settings());

    const std::string half_meter = "[" + repeat_string(block_full, 5) + repeat_string(non_block_full, 5) + "]";
    const std::string empty_meter = "[" + repeat_string(non_block_full, 10) + "]";
    const std::string full_meter = "[" + repeat_string(block_full, 10) + "]";

    EXPECT_NE(out.find(half_meter), std::string::npos);
    EXPECT_NE(out.find(empty_meter), std::string::npos);
    EXPECT_NE(out.find(full_meter), std::string::npos);
}
