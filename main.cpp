#define RAYGUI_IMPLEMENTATION   // in exactly ONE .cpp file
#include "raygui.h"
#include "raylib.h"
#include "board.h"
#include "game.h"
#include "render.h"
#include "save.h"
#include <cstring>

// Controls (demo only, no rules/costs enforced yet):
//   left click corner : settlement for current player, click again -> city
//   left click edge   : road for current player
//   left click tile   : move robber
//   SPACE             : roll dice + hand out resources
//   TAB               : next player
//   D                 : toggle index labels (matches board_indexing.png)

int main() {
    const int screenW = 1300, screenH = 820;
    InitWindow(screenW, screenH, "Settlers");
    SetTargetFPS(60);

    Board board;
    board.generateBoardStartingState();

    Game game;
    for (int i = 0; i < 4; i++) { game.players[i].id = i; game.players[i].name = TextFormat("Player %d", i + 1); }

    BoardLayout layout = computeLayout({430, screenH / 2.f}, 72);

    const Vector2 resourceBtnOrigin = {860, 610}; 
    bool showIndices = false;
    int lastRoll = 0;

    // ---------------- start screen: new game or load ----------------
    {
        std::vector<std::string> saves = listSaves();
        std::string listText;                                  // raygui list: entries separated by ';'
        for (size_t i = 0; i < saves.size(); i++) listText += (i ? ";" : "") + saves[i];
        int scroll = 0, selected = -1;
        bool started = false;

        while (!WindowShouldClose() && !started) {
            BeginDrawing();
            ClearBackground({22, 30, 40, 255});
            const char* title = "SETTLERS";
            DrawText(title, (screenW - MeasureText(title, 60)) / 2, 120, 60, RAYWHITE);

            if (GuiButton({screenW / 2.f - 150, 240, 300, 50}, "New game")) {
                game.phase = Phase::Setup;
                game.createSetupPhasePlacingOrder();
                game.createDevDeck();
                game.currentPlayer = game.setupPlacingOrder[0];
                started = true;
            }

            DrawText("Saved games", screenW / 2 - 150, 320, 20, LIGHTGRAY);
            if (saves.empty()) {
                DrawText("(no saves yet)", screenW / 2 - 150, 350, 18, GRAY);
            } else {
                GuiListView({screenW / 2.f - 150, 350, 300, 260}, listText.c_str(), &scroll, &selected);
                if (selected < 0 || selected >= (int)saves.size()) GuiDisable();
                if (GuiButton({screenW / 2.f - 150, 625, 300, 44}, "Load selected")) {
                    if (loadGame(game, board, lastRoll, saves[selected], game.errorMessage)) {
                        game.computeVictoryPoints(board);
                        started = true;
                    } else {
                        game.showError = true;
                    }
                }
                GuiEnable();
            }

            if (game.showError) {
                int btn = -1;
                if (GuiMessageBox({450, 330, 400, 140}, "Error", game.errorMessage.c_str(), "OK", &btn) == RESULT_PRESSED)
                    game.showError = false;
            }
            EndDrawing();
        }
    }

    // ---------------- save button + name dialog (used in setup and main loop) ----------------
    const Rectangle saveBtn = {10, 10, 100, 32};
    bool askSaveName = false;
    char saveNameBuf[64] = "";
    double savedToastUntil = 0;
    auto doSave = [&](const std::string& name) {
        if (saveGame(game, board, lastRoll, name, game.errorMessage)) {
            game.saveName = sanitizeSaveName(name);
            savedToastUntil = GetTime() + 2.0;
            askSaveName = false;
        } else {
            game.showError = true;
        }
    };
    // draws the button/dialog; call between BeginDrawing/EndDrawing, after everything else
    auto drawSaveUi = [&]() {
        if (GuiButton(saveBtn, "#2#Save")) {               // #2# = raygui floppy icon
            if (game.saveName.empty()) {                              // first save: ask for a name
                askSaveName = true;
                saveNameBuf[0] = '\0';
            } else {
                doSave(game.saveName);                                // later saves: overwrite
            }
        }
        if (GetTime() < savedToastUntil)
            DrawText(TextFormat("Saved as \"%s\"", game.saveName.c_str()), 120, 18, 18, GREEN);

        if (askSaveName) {
            DrawRectangle(0, 0, screenW, screenH, {0, 0, 0, 120});
            Rectangle win = {screenW / 2.f - 200, screenH / 2.f - 80, 400, 160};
            if (GuiWindowBox(win, "Save game")) askSaveName = false;
            GuiLabel({win.x + 20, win.y + 34, 360, 20}, "Name of the save file:");
            GuiTextBox({win.x + 20, win.y + 58, 360, 32}, saveNameBuf, sizeof(saveNameBuf), true);
            bool confirm = GuiButton({win.x + 20, win.y + 106, 170, 34}, "Save") || IsKeyPressed(KEY_ENTER);
            if (GuiButton({win.x + 210, win.y + 106, 170, 34}, "Cancel")) askSaveName = false;
            else if (confirm) doSave(saveNameBuf);
        }
    };

    const bool startedInSetup = (game.phase == Phase::Setup);

    while (!WindowShouldClose() && game.phase == Phase::Setup) {
        if (IsKeyPressed(KEY_D) && !askSaveName)   showIndices = !showIndices;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !askSaveName && !game.showError
            && !CheckCollisionPointRec(GetMousePosition(), saveBtn)) {
            Vector2 m = GetMousePosition();
            game.handleSetupClick(layout, board, m);
        }

        BeginDrawing();
        ClearBackground({22, 30, 40, 255});
        drawBoard(board, layout, showIndices);

        // hover highlight
        Vector2 m = GetMousePosition();
        if (int c = cornerAt(layout, m); c != NONE)  DrawCircleLinesV(layout.corners[c], layout.hexSize * 0.25f, YELLOW);
        else if (int r = roadAt(layout, m); r != NONE)
            DrawLineEx(layout.corners[ROAD_LINKS[r].corners[0]], layout.corners[ROAD_LINKS[r].corners[1]], 4, YELLOW);

        drawSetupSideboard(game);
        DrawText("D indices", 20, screenH - 30, 18, GRAY);
        drawSaveUi();
        if (game.showError) {
            int btn = -1;
            if (GuiMessageBox({375, 330, 400, 140}, "Error", game.errorMessage.c_str(), "OK", &btn) == RESULT_PRESSED)
                game.showError = false;   // OK (btn = 1) or X (btn = 0)
        }
        EndDrawing();
    }

    if (startedInSetup && game.phase == Phase::Main) {        // first roll only after a fresh setup, not after loading
        lastRoll = game.rollDice();
        game.computeResourceProductions(board, lastRoll);
    }

    while (!WindowShouldClose() && game.phase == Phase::Main) {
        // ---- input ----
        if (askSaveName) goto skipInput;                           // typing a save name: no hotkeys/clicks
        if (IsKeyPressed(KEY_D))   showIndices = !showIndices;
        if (IsKeyPressed(KEY_T)) {
            game.tradeActive = !game.tradeActive;
            game.playerTrade = false;
            game.tradeTargetPlayer = -1;
            game.tradeRequestResource = Resource::None;
            game.tradeOfferResource = Resource::None;
        }
        if (IsKeyPressed(KEY_TAB)) {
            game.endTurnDevCards();
            game.robberyActive = false;
            game.robberMoved = false;
            game.tradeActive = false;
            game.playerTrade = false;
            game.tradeTargetPlayer = -1;
            game.tradeRequestResource = Resource::None;
            game.tradeOfferResource = Resource::None;
            game.currentPlayer = (game.currentPlayer + 1) % 4;
            game.computeLongestRoad(board);
            game.computeVictoryPoints(board);
            for (int p = 0; p < 4; p++) {
                if (game.players[p].points >= 10) {
                    game.winningPlayer = p;
                    goto gameOver;
                }
            }
            lastRoll = game.rollDice();
            game.computeResourceProductions(board, lastRoll);
            if (lastRoll == 7) {
                for (int p = 0; p < 4; p++) {
                    Player& pl = game.players[p];
                    int totalCards = 0;
                    for (const auto& [res, n] : pl.resources) totalCards += n;
                    if (totalCards > 7) {
                        for (const auto& [res, n] : pl.resources) {
                            if (n > 0) pl.resources[res] = (pl.resources[res] + 1) / 2;
                        }
                    }
                }
            }
        }
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !game.showError && !game.devDialogOpen()
            && !CheckCollisionPointRec(GetMousePosition(), saveBtn)) {
            Vector2 m = GetMousePosition();
            Player& me = game.players[game.currentPlayer];
            if (buyDevCardAt(game.currentPlayer, m)) {
                game.buyDevCard();
            } else if (devCardsAt(game.currentPlayer, m) && !(me.devCards.empty() && me.newDevCards.empty())) {
                game.showDevCardsDialog = true;
            } else if (game.tradeActive) {
                game.handleTradeClick(resourceBtnOrigin, m);
            } else {
                game.handleGameClick(layout, board, m, lastRoll);
            }
        }
        skipInput:

        // ---- draw ----
        BeginDrawing();
        ClearBackground({22, 30, 40, 255});
        drawBoard(board, layout, showIndices);
        if (game.tradeActive) {
            drawResourceButtons(resourceBtnOrigin);
        }

        // hover highlight
        Vector2 m = GetMousePosition();
        if (int c = cornerAt(layout, m); c != NONE)  DrawCircleLinesV(layout.corners[c], layout.hexSize * 0.25f, YELLOW);
        else if (int r = roadAt(layout, m); r != NONE)
            DrawLineEx(layout.corners[ROAD_LINKS[r].corners[0]], layout.corners[ROAD_LINKS[r].corners[1]], 4, YELLOW);

        drawGameSideboard(game, lastRoll);

        // ---- development card dialogs ----
        if (game.showBoughtCard && drawBoughtCardDialog(game.lastBoughtCard))
            game.showBoughtCard = false;
        if (game.showDevCardsDialog) {
            int res = drawDevCardsDialog(game.players[game.currentPlayer], game.devCardPlayedThisTurn);
            if (res == DEV_DIALOG_CLOSED) game.showDevCardsDialog = false;
            else if (res >= 0) { game.showDevCardsDialog = false; game.playDevCard(static_cast<DevCard>(res)); }
        }
        if (game.pendingChoice != PendingChoice::None) {
            const char* title = game.pendingChoice == PendingChoice::Monopoly
                ? "Monopoly: choose a resource"
                : TextFormat("Year of Plenty: choose a resource (%d left)", game.yearOfPlentyLeft);
            if (Resource r = drawResourceChoiceDialog(title); r != Resource::None) game.resolveResourceChoice(r);
        }
        DrawText("TAB end move  T trade  D indices", 20, screenH - 30, 18, GRAY);
        if (game.tradeActive && game.playerTrade) DrawText("TRADING WITH PLAYER", 860, 680, 24, YELLOW);
        else if (game.tradeActive) DrawText("TRADING", 860, 680, 24, YELLOW);
        drawSaveUi();
        if (game.showError) {
            int btn = -1;
            if (GuiMessageBox({375, 330, 400, 140}, "Error", game.errorMessage.c_str(), "OK", &btn) == RESULT_PRESSED)
                game.showError = false;   // OK (btn = 1) or X (btn = 0)
        }
        EndDrawing();
    }

    gameOver:

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground({22, 30, 40, 255});
        DrawText(TextFormat("%s wins!", game.players[game.winningPlayer].name.c_str()), 860, 30, 24, YELLOW);
        DrawText("Press ESC to exit", 860, 60, 20, GRAY);
        EndDrawing();
    }

    CloseWindow();
}
