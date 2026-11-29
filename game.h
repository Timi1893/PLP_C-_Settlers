#pragma once
#include <array>
#include <random>
#include <string>
#include <vector>
#include "raylib.h"
#include "board.h"
#include "player.h"

struct BoardLayout;


enum class Phase { Setup, Main };
enum class SetupStep { PlaceHouse, PlaceRoad };
enum class PendingChoice { None, YearOfPlenty, Monopoly };


class Game {
public:
    std::array<Player, 4> players;
    std::vector<int> setupPlacingOrder;
    int currentPlayer;
    int winningPlayer = -1;
    int playerWithLongestRoad = -1;
    int playerWithLargestArmy = -1;
    Phase phase = Phase::Setup;
    SetupStep setupStep = SetupStep::PlaceHouse;
    int setupTurn = 0;               
    int lastHouse = -1; 
    bool robberyActive = false;
    bool robberMoved = false;
    bool tradeActive = false;
    bool playerTrade = false;
    int tradeTargetPlayer = -1;

    std::string saveName;                  // empty until first save/load; later saves overwrite it

    bool showError = false; 
    std::string errorMessage;

    Resource tradeRequestResource = Resource::None;
    Resource tradeOfferResource = Resource::None;

    // ---- development cards ----
    std::vector<DevCard> devDeck;
    DevCard lastBoughtCard = DevCard::Knight;
    bool showBoughtCard = false;           // "you bought X" dialog
    bool showDevCardsDialog = false;       // "your cards" dialog
    bool devCardPlayedThisTurn = false;
    bool knightRobber = false;             // Knight played: robber must be moved
    int freeRoads = 0;                     // Road Building
    PendingChoice pendingChoice = PendingChoice::None;
    int yearOfPlentyLeft = 0;



    int rollDice();
    void computeResourceProductions(const Board& board, int roll);
    void createSetupPhasePlacingOrder();
    void handleSetupClick(BoardLayout& layout, Board& board, Vector2 p);
    void handleGameClick(BoardLayout& layout, Board& board, Vector2 p, int lastRoll);
    void handleTradeClick(Vector2 o, Vector2 p);
    void computeVictoryPoints(Board& board);
    void computeLongestRoad(Board& board);

    void createDevDeck();
    void buyDevCard();
    void playDevCard(DevCard card);
    void resolveResourceChoice(Resource r);
    void endTurnDevCards();
    void computeLargestArmy();
    bool devDialogOpen() const { return showBoughtCard || showDevCardsDialog || pendingChoice != PendingChoice::None; }

private:
    std::mt19937 rng{std::random_device{}()};
};
