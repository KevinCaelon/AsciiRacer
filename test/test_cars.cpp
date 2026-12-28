#include <gtest/gtest.h>

#include <string>

#include "header/AsciiArt.h"
#include "header/cars.h"
#include "header/terminal.h"

namespace
{
const std::string kBody = TerminalControl::tc_color(35, 125, 235);
const std::string kBumper = TerminalControl::tc_color(225, 215, 65);
const std::string kTyre = TerminalControl::tc_color(220, 220, 225);

constexpr int kLaneSpacing = 12;
} // namespace

TEST(CarsConstruction, InitializesFullResourcesAndZeroScore)
{
    Cars car(kBody, kBumper, kTyre);

    EXPECT_EQ(car.Fuel, 1000);
    EXPECT_EQ(car.TyreHealth, 1000);
    EXPECT_EQ(car.ChassisHealth, 1000);
    EXPECT_EQ(car.Score, 0);
    EXPECT_EQ(car.Height, 7);
    EXPECT_EQ(car.Width, 9);
}

TEST(CarsConstruction, BuildsColoredSevenRowModel)
{
    Cars car(kBody, kBumper, kTyre);

    ASSERT_EQ(car.Model.size(), 7u);
    EXPECT_EQ(car.Model, AsciiArt::change_car_color(kBody, kBumper, kTyre));
    EXPECT_NE(car.Model[0].find(kBody), std::string::npos);
    EXPECT_NE(car.Model[1].find(kTyre), std::string::npos);
    EXPECT_NE(car.Model[6].find(kBumper), std::string::npos);
}

TEST(CarsMovement, MoveLeftSubtractsStepsWithoutChangingVerticalPosition)
{
    Cars car(kBody, kBumper, kTyre);
    car.xPosition = 50;
    car.yPosition = 22;

    car.move_left(12);
    EXPECT_EQ(car.xPosition, 38);
    EXPECT_EQ(car.yPosition, 22);

    car.move_left(5);
    EXPECT_EQ(car.xPosition, 33);
}

TEST(CarsMovement, MoveRightAddsStepsWithoutChangingVerticalPosition)
{
    Cars car(kBody, kBumper, kTyre);
    car.xPosition = 50;
    car.yPosition = 22;

    car.move_right(12);
    EXPECT_EQ(car.xPosition, 62);
    EXPECT_EQ(car.yPosition, 22);

    car.move_right(3);
    EXPECT_EQ(car.xPosition, 65);
}

TEST(CarsMovement, ZeroStepMovementLeavesPositionUnchanged)
{
    Cars car(kBody, kBumper, kTyre);
    car.xPosition = 45;

    car.move_left(0);
    car.move_right(0);

    EXPECT_EQ(car.xPosition, 45);
}

TEST(CarsReset, RandomLaneResetRestoresStatsAndPicksValidOddWidthLane)
{
    Cars car(kBody, kBumper, kTyre);
    const Screen screen{40, 101}; // center x = (101 - 9) / 2 = 46
    const int center_x = (screen.Col - car.Width) / 2;

    car.Fuel = 120;
    car.TyreHealth = 340;
    car.ChassisHealth = 560;
    car.Score = 900;

    for (int i = 0; i < 100; ++i)
    {
        car.reset_car(screen, 25);

        EXPECT_EQ(car.yPosition, 25);
        EXPECT_TRUE(car.xPosition == center_x - kLaneSpacing ||
                    car.xPosition == center_x ||
                    car.xPosition == center_x + kLaneSpacing);
        EXPECT_EQ(car.Fuel, 1000);
        EXPECT_EQ(car.TyreHealth, 1000);
        EXPECT_EQ(car.ChassisHealth, 1000);
        EXPECT_EQ(car.Score, 0);
    }
}

TEST(CarsReset, RandomLaneResetAdjustsEvenScreenWidthToOdd)
{
    Cars car(kBody, kBumper, kTyre);
    const Screen even_screen{40, 100};
    // Even width is bumped to 101 internally, so lanes match Col == 101.
    const int center_x = (101 - car.Width) / 2;

    for (int i = 0; i < 60; ++i)
    {
        car.reset_car(even_screen, 10);
        EXPECT_TRUE(car.xPosition == center_x - kLaneSpacing ||
                    car.xPosition == center_x ||
                    car.xPosition == center_x + kLaneSpacing);
    }
}

TEST(CarsReset, SpecificLaneResetPlacesCarInRequestedLane)
{
    Cars car(kBody, kBumper, kTyre);
    const Screen screen{40, 101};
    const int center_x = (screen.Col - car.Width) / 2;

    const int expected_x[3] = {
        center_x - kLaneSpacing,
        center_x,
        center_x + kLaneSpacing
    };

    for (int lane = 0; lane < 3; ++lane)
    {
        car.Fuel = 10;
        car.TyreHealth = 20;
        car.ChassisHealth = 30;
        car.Score = 500;

        car.reset_car(screen, 18, lane);

        EXPECT_EQ(car.xPosition, expected_x[lane]);
        EXPECT_EQ(car.yPosition, 18);
        EXPECT_EQ(car.Fuel, 1000);
        EXPECT_EQ(car.TyreHealth, 1000);
        EXPECT_EQ(car.ChassisHealth, 1000);
        EXPECT_EQ(car.Score, 0);
    }
}

TEST(CarsReset, SpecificLaneResetHandlesEvenScreenWidthAndLaneSpacing)
{
    Cars car(kBody, kBumper, kTyre);
    const Screen screen{50, 120}; // adjusted to 121 -> center = (121 - 9) / 2 = 56
    const int center_x = (121 - car.Width) / 2;

    car.reset_car(screen, 5, 0);
    EXPECT_EQ(car.xPosition, center_x - kLaneSpacing);

    car.reset_car(screen, 5, 1);
    EXPECT_EQ(car.xPosition, center_x);
    // Middle lane is horizontally centered on the adjusted screen width.
    EXPECT_EQ(car.xPosition + car.Width / 2, (121 - 1) / 2);

    car.reset_car(screen, 5, 2);
    EXPECT_EQ(car.xPosition, center_x + kLaneSpacing);
}

TEST(EnemyCarsConstruction, SetsIdAndStartsInactive)
{
    EnemyCars enemy(kBody, kBumper, kTyre, 42);

    EXPECT_EQ(enemy.EnemyId, 42);
    EXPECT_FALSE(enemy.isActive);
    EXPECT_EQ(enemy.Fuel, 1000);
    EXPECT_EQ(enemy.TyreHealth, 1000);
    EXPECT_EQ(enemy.ChassisHealth, 1000);
    EXPECT_EQ(enemy.Score, 0);
}

TEST(EnemyCarsModel, UpdateCarModelReplacesSpriteColors)
{
    const std::string old_body = TerminalControl::tc_color(10, 20, 30);
    const std::string old_bumper = TerminalControl::tc_color(40, 50, 60);
    const std::string old_tyre = TerminalControl::tc_color(70, 80, 90);

    EnemyCars enemy(old_body, old_bumper, old_tyre, 1);

    const std::string new_body = TerminalControl::tc_color(200, 10, 10);
    const std::string new_bumper = TerminalControl::tc_color(10, 200, 10);
    const std::string new_tyre = TerminalControl::tc_color(10, 10, 200);

    enemy.update_car_model(new_body, new_bumper, new_tyre);

    ASSERT_EQ(enemy.Model.size(), 7u);
    EXPECT_EQ(enemy.Model, AsciiArt::change_car_color(new_body, new_bumper, new_tyre));
    EXPECT_EQ(enemy.Model[0].find(old_body), std::string::npos);
    EXPECT_EQ(enemy.Model[5].find(old_bumper), std::string::npos);
}

TEST(EnemyCarsCollision, DetectsOverlappingAndTouchingBounds)
{
    EnemyCars enemy(kBody, kBumper, kTyre, 1);
    enemy.xPosition = 50; // width 9 -> 50..59
    enemy.yPosition = 30; // height 7 -> 30..37

    EXPECT_TRUE(enemy.collision(50, 30));
    EXPECT_TRUE(enemy.collision(55, 34));

    // Horizontal edges touching.
    EXPECT_TRUE(enemy.collision(59, 32));
    EXPECT_TRUE(enemy.collision(41, 32)); // 41 + 9 == 50

    // Vertical edges touching.
    EXPECT_TRUE(enemy.collision(52, 37));
    EXPECT_TRUE(enemy.collision(52, 23)); // 23 + 7 == 30
}

TEST(EnemyCarsCollision, ReturnsFalseWhenSeparatedOnEitherAxis)
{
    EnemyCars enemy(kBody, kBumper, kTyre, 1);
    enemy.xPosition = 50;
    enemy.yPosition = 30;

    // One column apart horizontally.
    EXPECT_FALSE(enemy.collision(60, 32));
    EXPECT_FALSE(enemy.collision(40, 32));

    // One row apart vertically.
    EXPECT_FALSE(enemy.collision(52, 38));
    EXPECT_FALSE(enemy.collision(52, 22));

    // Far away and overlapping on only one axis.
    EXPECT_FALSE(enemy.collision(200, 200));
    EXPECT_FALSE(enemy.collision(0, 0));
    EXPECT_FALSE(enemy.collision(100, 31));
    EXPECT_FALSE(enemy.collision(52, 100));
}
