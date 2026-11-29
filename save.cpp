#include "save.h"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include "json.hpp"

namespace fs = std::filesystem;
using json = nlohmann::json;

// ---------- enums as readable strings ----------
NLOHMANN_JSON_SERIALIZE_ENUM(Resource, {
    {Resource::Wood, "Wood"}, {Resource::Brick, "Brick"}, {Resource::Wool, "Wool"},
    {Resource::Grain, "Grain"}, {Resource::Ore, "Ore"}, {Resource::Desert, "Desert"},
    {Resource::None, "None"}, {Resource::Universal, "Universal"},
})
NLOHMANN_JSON_SERIALIZE_ENUM(BuildingType, {
    {BuildingType::None, "None"}, {BuildingType::Settlement, "Settlement"},
    {BuildingType::City, "City"}, {BuildingType::Road, "Road"},
})
NLOHMANN_JSON_SERIALIZE_ENUM(DevCard, {
    {DevCard::Knight, "Knight"}, {DevCard::RoadBuilding, "RoadBuilding"},
    {DevCard::YearOfPlenty, "YearOfPlenty"}, {DevCard::Monopoly, "Monopoly"},
    {DevCard::VictoryPoint, "VictoryPoint"},
})
NLOHMANN_JSON_SERIALIZE_ENUM(Phase, { {Phase::Setup, "Setup"}, {Phase::Main, "Main"} })
NLOHMANN_JSON_SERIALIZE_ENUM(SetupStep, { {SetupStep::PlaceHouse, "PlaceHouse"}, {SetupStep::PlaceRoad, "PlaceRoad"} })

// ---------- structs (WITH_DEFAULT: missing fields keep their default, so old saves still load) ----------
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(TileState,   type, number)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(CornerState, building, owner)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(RoadState,   owner)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Board, tiles, corners, roads, ports, robberTile)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Player, id, name, points, resources, buildings, ports,
                                                devCards, newDevCards, knightsPlayed)

namespace {
const fs::path SAVE_DIR = "saves";
constexpr int SAVE_VERSION = 1;

fs::path savePath(const std::string& name) { return SAVE_DIR / (name + ".json"); }
}

std::string sanitizeSaveName(const std::string& name) {
    std::string out;
    for (char c : name)
        if (std::isalnum((unsigned char)c) || c == ' ' || c == '-' || c == '_') out += c;
    while (!out.empty() && out.back() == ' ') out.pop_back();      // no trailing spaces
    while (!out.empty() && out.front() == ' ') out.erase(0, 1);
    return out;
}

bool saveGame(const Game& game, const Board& board, int lastRoll, const std::string& name, std::string& error) {
    std::string clean = sanitizeSaveName(name);
    if (clean.empty()) { error = "Please enter a name (letters, digits, - or _)."; return false; }

    json j;
    j["version"]               = SAVE_VERSION;
    j["board"]                 = board;
    j["players"]               = game.players;
    j["currentPlayer"]         = game.currentPlayer;
    j["lastRoll"]              = lastRoll;
    j["phase"]                 = game.phase;
    j["setupStep"]             = game.setupStep;
    j["setupTurn"]             = game.setupTurn;
    j["setupPlacingOrder"]     = game.setupPlacingOrder;
    j["lastHouse"]             = game.lastHouse;
    j["playerWithLongestRoad"] = game.playerWithLongestRoad;
    j["playerWithLargestArmy"] = game.playerWithLargestArmy;
    j["robberMoved"]           = game.robberMoved;
    j["robberyActive"]         = game.robberyActive;
    j["knightRobber"]          = game.knightRobber;
    j["devDeck"]               = game.devDeck;
    j["devCardPlayedThisTurn"] = game.devCardPlayedThisTurn;
    j["freeRoads"]             = game.freeRoads;

    try {
        fs::create_directories(SAVE_DIR);
        std::ofstream out(savePath(clean));
        if (!out) { error = "Could not write " + savePath(clean).string(); return false; }
        out << j.dump(2);
    } catch (const std::exception& e) {
        error = e.what();
        return false;
    }
    return true;
}

bool loadGame(Game& game, Board& board, int& lastRoll, const std::string& name, std::string& error) {
    try {
        std::ifstream in(savePath(name));
        if (!in) { error = "Save file not found: " + name; return false; }
        json j = json::parse(in);

        // load into temporaries first, so a broken file doesn't leave the game half-loaded
        Board b = j.at("board").get<Board>();
        auto players = j.at("players").get<std::array<Player, 4>>();

        board = b;
        game.players               = players;
        game.currentPlayer         = j.value("currentPlayer", 0);
        lastRoll                   = j.value("lastRoll", 0);
        game.phase                 = j.value("phase", Phase::Main);
        game.setupStep             = j.value("setupStep", SetupStep::PlaceHouse);
        game.setupTurn             = j.value("setupTurn", 0);
        game.setupPlacingOrder     = j.value("setupPlacingOrder", std::vector<int>{});
        game.lastHouse             = j.value("lastHouse", -1);
        game.playerWithLongestRoad = j.value("playerWithLongestRoad", -1);
        game.playerWithLargestArmy = j.value("playerWithLargestArmy", -1);
        game.robberMoved           = j.value("robberMoved", false);
        game.robberyActive         = j.value("robberyActive", false);
        game.knightRobber          = j.value("knightRobber", false);
        game.devDeck               = j.value("devDeck", std::vector<DevCard>{});
        game.devCardPlayedThisTurn = j.value("devCardPlayedThisTurn", false);
        game.freeRoads             = j.value("freeRoads", 0);
        game.saveName              = name;   // saving again overwrites this file
    } catch (const std::exception& e) {
        error = std::string("Could not load save: ") + e.what();
        return false;
    }
    return true;
}

std::vector<std::string> listSaves() {
    std::vector<std::string> names;
    std::error_code ec;
    if (!fs::exists(SAVE_DIR, ec)) return names;
    for (const auto& entry : fs::directory_iterator(SAVE_DIR, ec))
        if (entry.is_regular_file() && entry.path().extension() == ".json")
            names.push_back(entry.path().stem().string());
    std::sort(names.begin(), names.end());
    return names;
}
