/*
 * Copyright (C) 2016+ AzerothCore <www.azerothcore.org>, released under GNU AGPL v3 license, you may redistribute it
 * and/or modify it under version 3 of the License, or (at your option), any later version.
 */

// Authored-data lints for the scripted trash pulls of the Temple of Ahn'Qiraj (531). No world state: these pin the
// rows against the spawns and waypoint paths they were measured from.

#include "gtest/gtest.h"

#include <algorithm>
#include <cmath>
#include <iterator>

#include "Ai/Dungeon/DungeonClear/Data/ScriptedPullRegistry.h"
#include "Ai/Dungeon/DungeonClear/Util/DcPatrolGate.h"

namespace
{
    struct Point
    {
        float x, y, z;
    };

    // The two Obsidian Eradicators below Skeram, acore_world.waypoint_data 876520 and 876530.
    Point const kLowerPatrol[] = {
        {-8282.95f, 2093.24f, 118.3f}, {-8273.95f, 2106.07f, 118.3f}, {-8277.97f, 2116.79f, 118.3f},
        {-8292.52f, 2119.10f, 118.3f}, {-8307.77f, 2141.70f, 118.4f}, {-8277.30f, 2070.66f, 118.3f},
    };
    Point const kLoopPatrol[] = {
        {-8325.95f, 2055.94f, 133.1f}, {-8332.79f, 2047.07f, 133.1f}, {-8338.97f, 2041.95f, 136.5f},
        {-8347.22f, 2036.59f, 142.5f}, {-8357.45f, 2041.96f, 144.8f}, {-8368.56f, 2053.30f, 144.8f},
        {-8378.51f, 2073.50f, 144.8f}, {-8383.19f, 2096.75f, 144.8f}, {-8379.47f, 2113.17f, 143.7f},
        {-8368.37f, 2117.77f, 136.2f}, {-8356.40f, 2116.52f, 133.1f}, {-8342.34f, 2116.06f, 133.1f},
        {-8338.46f, 2108.83f, 132.7f}, {-8331.44f, 2092.25f, 125.6f}, {-8323.72f, 2093.62f, 125.6f},
        {-8316.98f, 2095.26f, 122.4f}, {-8311.38f, 2097.50f, 118.9f}, {-8302.85f, 2107.91f, 118.3f},
        {-8292.68f, 2108.07f, 118.3f}, {-8289.84f, 2100.81f, 118.3f}, {-8297.13f, 2093.87f, 118.3f},
        {-8310.04f, 2094.40f, 118.8f}, {-8315.77f, 2092.71f, 122.3f}, {-8322.37f, 2089.84f, 125.6f},
        {-8328.96f, 2085.23f, 125.6f}, {-8326.16f, 2076.21f, 126.8f}, {-8321.34f, 2065.85f, 133.0f},
    };

    float ToSkeram(float x, float y)
    {
        return std::hypot(x + 8346.05f, y - 2080.98f);
    }

    // Vem's path, acore_world.waypoint_data 876030: the part nearest the Brainwasher pack.
    Point const kVemPatrol[] = {
        {-8556.57f, 2155.94f, -5.4f}, {-8548.77f, 2163.43f, -3.6f}, {-8541.42f, 2166.77f, -3.4f},
        {-8555.97f, 2160.38f, -4.6f}, {-8570.55f, 2154.37f, -7.2f}, {-8590.43f, 2156.98f, -6.8f},
    };

    // The third Eradicator's path (waypoints 880740) where it comes down to the pull.
    Point const kThirdPatrolEnd{-8256.74f, 2124.26f, 120.3f};

    ScriptedPullStage const* AhnQirajStage(uint32 bossEntry)
    {
        for (ScriptedPullStage const* s : ScriptedPullRegistry::Rows(531))
            if (s->bossEntry == bossEntry)
                return s;
        return nullptr;
    }

    ScriptedPullStage const* EradicatorStage()
    {
        return AhnQirajStage(15263);
    }
}

TEST(DcTempleOfAhnQirajPullTest, EradicatorStageHoldsBothPatrolsAndNotTheThird)
{
    ScriptedPullStage const* stage = EradicatorStage();
    ASSERT_NE(stage, nullptr);
    EXPECT_TRUE(ScriptedPullRegistry::IsPackEntry(*stage, 15262));

    for (Point const& p : kLowerPatrol)
        EXPECT_TRUE(ScriptedPullRegistry::InPack(*stage, p.x, p.y, p.z)) << p.x << ", " << p.y;
    for (Point const& p : kLoopPatrol)
        EXPECT_TRUE(ScriptedPullRegistry::InPack(*stage, p.x, p.y, p.z)) << p.x << ", " << p.y;

    // Spawn 88074, by the entrance.
    EXPECT_FALSE(ScriptedPullRegistry::InPack(*stage, -8181.45f, 2105.02f, 129.2f));
}

TEST(DcTempleOfAhnQirajPullTest, EradicatorStageCampsAndTagsOutOfSkeramsReach)
{
    ScriptedPullStage const* stage = EradicatorStage();
    ASSERT_NE(stage, nullptr);
    EXPECT_EQ(stage->gateBossEntry, 15263u);
    ASSERT_GT(stage->gateKeepOff, 0.0f);
    ASSERT_TRUE(stage->HasWaitPoint());

    EXPECT_GT(ToSkeram(stage->campX, stage->campY), stage->gateKeepOff);
    EXPECT_GT(ToSkeram(stage->standX, stage->standY), stage->gateKeepOff);
    EXPECT_GT(ToSkeram(stage->waitX, stage->waitY), stage->gateKeepOff);
}

TEST(DcTempleOfAhnQirajPullTest, EradicatorStageArmsPastTheThirdEradicatorsPath)
{
    ScriptedPullStage const* stage = EradicatorStage();
    ASSERT_NE(stage, nullptr);
    ASSERT_TRUE(stage->HasArmAnchor());

    float const toPath = std::hypot(stage->armX - kThirdPatrolEnd.x, stage->armY - kThirdPatrolEnd.y);
    EXPECT_GT(toPath - stage->armRadius, 15.0f);
    // The tank waits on the stand spot with the row latched.
    EXPECT_TRUE(ScriptedPullRegistry::InArmRange(*stage, stage->standX, stage->standY, stage->standZ));
}

TEST(DcTempleOfAhnQirajPullTest, EradicatorStageKeepOffHoldsOnlyWhileTheLoopPassesSkeram)
{
    ScriptedPullStage const* stage = EradicatorStage();
    ASSERT_NE(stage, nullptr);

    auto const holds = [&](Point const& p)
    {
        return DcKeepOffHolds(true, -8346.05f, 2080.98f, p.x, p.y, stage->gateKeepOff, [] { return true; });
    };

    for (Point const& p : kLowerPatrol)
        EXPECT_FALSE(holds(p)) << p.x << ", " << p.y;

    // Waypoints 18-21 of 876530 are the stretch clear of him.
    for (size_t i = 0; i < std::size(kLoopPatrol); ++i)
    {
        bool const clear = i + 1 >= 18 && i + 1 <= 21;
        EXPECT_EQ(holds(kLoopPatrol[i]), !clear) << "waypoint " << i + 1;
    }
}

TEST(DcTempleOfAhnQirajPullTest, KeepOffHoldsAnUnreachablePackOnlyWhileTheBossLives)
{
    auto const holds = [](bool alive, bool reachable)
    { return DcKeepOffHolds(alive, 0.0f, 0.0f, 100.0f, 0.0f, 50.0f, [=] { return reachable; }); };

    EXPECT_TRUE(holds(true, false));
    EXPECT_FALSE(holds(true, true));
    EXPECT_FALSE(holds(false, false));
}

TEST(DcTempleOfAhnQirajPullTest, BrainwasherStageHoldsItsFivePackSpawns)
{
    ScriptedPullStage const* stage = AhnQirajStage(15544);
    ASSERT_NE(stage, nullptr);

    // acore_world.creature, formation 87604.
    Point const kSpawns[] = {
        {-8548.2f, 2130.4f, -2.7f}, {-8551.4f, 2118.2f, -1.7f}, {-8541.6f, 2134.8f, -2.5f},
        {-8550.4f, 2110.0f, -0.9f}, {-8544.8f, 2124.6f, -1.8f},
    };
    for (Point const& p : kSpawns)
        EXPECT_TRUE(ScriptedPullRegistry::InPack(*stage, p.x, p.y, p.z)) << p.x << ", " << p.y;
    EXPECT_TRUE(ScriptedPullRegistry::IsPackEntry(*stage, 15233));
    EXPECT_TRUE(ScriptedPullRegistry::IsPackEntry(*stage, 15247));

    // A tank that reaches the stand spot has one in cast range.
    float nearest = 100.0f;
    for (Point const& p : kSpawns)
        nearest = std::min(nearest, std::hypot(stage->standX - p.x, stage->standY - p.y));
    EXPECT_LT(nearest, 30.0f);
}

TEST(DcTempleOfAhnQirajPullTest, BrainwasherStageFightsOutOfTheBugTriosReach)
{
    ScriptedPullStage const* stage = AhnQirajStage(15544);
    ASSERT_NE(stage, nullptr);

    for (Point const& p : kVemPatrol)
    {
        EXPECT_GT(std::hypot(stage->campX - p.x, stage->campY - p.y), 100.0f);
        EXPECT_GT(std::hypot(stage->standX - p.x, stage->standY - p.y), 60.0f);
    }
}

TEST(DcTempleOfAhnQirajPullTest, BrainwasherStageArmsShortOfTheNeighbouringPacks)
{
    ScriptedPullStage const* stage = AhnQirajStage(15544);
    ASSERT_NE(stage, nullptr);

    // The nearest spawn of formation 87598 and of formation 87606, each 3yd nearer for its wander.
    Point const kNeighbours[] = {{-8586.84f, 1985.70f, -1.5f}, {-8620.17f, 2093.82f, -1.8f}};
    for (Point const& p : kNeighbours)
        EXPECT_GT(std::hypot(stage->campX - p.x, stage->campY - p.y) - 3.0f, stage->armRadius);
    EXPECT_TRUE(ScriptedPullRegistry::InArmRange(*stage, stage->standX, stage->standY, stage->standZ));
}
