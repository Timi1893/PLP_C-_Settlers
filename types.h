#pragma once

// Shared enums live here so board.h, player.h and game.h can all include them
// without including each other (that caused a circular include before).
enum class Resource { Wood, Brick, Wool, Grain, Ore, Desert, None, Universal };

enum class BuildingType { None, Settlement, City, Road };

enum class DevCard { Knight, RoadBuilding, YearOfPlenty, Monopoly, VictoryPoint };
constexpr int NUM_DEV_CARD_TYPES = 5;
