#include <gtest/gtest.h>

#include <set>
#include <string>

#include "header/terminal.h"

using TC = TerminalControl;

TEST(TerminalColor, ForegroundBuildsTrueColorSequence)
{
    EXPECT_EQ(TC::tc_color(35, 125, 235), "\033[38;2;35;125;235m");
    EXPECT_EQ(TC::tc_color(0, 0, 0), "\033[38;2;0;0;0m");
    EXPECT_EQ(TC::tc_color(255, 255, 255), "\033[38;2;255;255;255m");
}

TEST(TerminalColor, BackgroundBuildsTrueColorSequence)
{
    EXPECT_EQ(TC::tc_background(12, 34, 56), "\033[48;2;12;34;56m");
    EXPECT_EQ(TC::tc_background(0, 0, 0), "\033[48;2;0;0;0m");
    EXPECT_EQ(TC::tc_background(255, 255, 255), "\033[48;2;255;255;255m");
}

TEST(TerminalCursor, MoveCursorBuildsPositionSequence)
{
    EXPECT_EQ(TC::move_cursor(1, 1), "\033[1;1H");
    EXPECT_EQ(TC::move_cursor(24, 80), "\033[24;80H");
    EXPECT_EQ(TC::move_cursor(10, 5), "\033[10;5H");
}

TEST(TerminalScreen, ClearTerminalReturnsClearSequence)
{
    EXPECT_EQ(TC::clear_terminal({40, 120}), "\033[2J");
    EXPECT_EQ(TC::clear_terminal({0, 0}), "\033[2J");
}

TEST(TerminalScreen, ToggleFreezeReturnsSynchronizedOutputSequences)
{
    EXPECT_EQ(TC::toggle_terminal_freeze(true), "\033[?2026h");
    EXPECT_EQ(TC::toggle_terminal_freeze(false), "\033[?2026l");
}

TEST(TerminalScreen, NewWindowWritesAlternateScreenSequence)
{
    testing::internal::CaptureStdout();
    TC::new_window();
    EXPECT_EQ(testing::internal::GetCapturedStdout(), "\033[?1049h");
}

TEST(TerminalScreen, MainWindowWritesPrimaryScreenSequence)
{
    testing::internal::CaptureStdout();
    TC::main_window();
    EXPECT_EQ(testing::internal::GetCapturedStdout(), "\033[?1049l");
}

TEST(TerminalCursor, HideCursorWritesAnsiSequence)
{
    testing::internal::CaptureStdout();
    TC::hide_cursor();
    EXPECT_EQ(testing::internal::GetCapturedStdout(), "\033[?25l");
}

TEST(TerminalCursor, ShowCursorWritesAnsiSequence)
{
    testing::internal::CaptureStdout();
    TC::show_cursor();
    EXPECT_EQ(testing::internal::GetCapturedStdout(), "\033[?25h");
}

TEST(TerminalRandom, StaysInsideInclusiveBounds)
{
    const int ranges[][2] = {
        {0, 2}, {0, 4}, {0, 5}, {-10, 10}, {-50, -20}, {1, 100}
    };

    for (const auto& range : ranges)
    {
        for (int i = 0; i < 300; ++i)
        {
            const int value = TC::random_int(range[0], range[1]);
            EXPECT_GE(value, range[0]);
            EXPECT_LE(value, range[1]);
        }
    }
}

TEST(TerminalRandom, SingleValueRangeAlwaysReturnsThatValue)
{
    for (int i = 0; i < 25; ++i)
    {
        EXPECT_EQ(TC::random_int(7, 7), 7);
        EXPECT_EQ(TC::random_int(0, 0), 0);
        EXPECT_EQ(TC::random_int(-3, -3), -3);
    }
}

TEST(TerminalRandom, ProducesMultipleDistinctValuesForWideRange)
{
    std::set<int> seen;
    for (int i = 0; i < 300; ++i)
    {
        seen.insert(TC::random_int(0, 5));
    }

    // With 300 draws from 6 values, seeing only 1 value is practically impossible.
    EXPECT_GT(seen.size(), 1u);
}
