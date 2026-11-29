#pragma once
#include <string>
#include <vector>
#include "board.h"
#include "game.h"

// Save files live in ./saves/<name>.json
// All functions return false and fill `error` if something goes wrong.

bool saveGame(const Game& game, const Board& board, int lastRoll, const std::string& name, std::string& error);
bool loadGame(Game& game, Board& board, int& lastRoll, const std::string& name, std::string& error);
std::vector<std::string> listSaves();                 // save names (without .json), sorted
std::string sanitizeSaveName(const std::string& name); // keeps letters, digits, space, - and _
