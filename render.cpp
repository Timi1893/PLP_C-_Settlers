#include "render.h"
#include "raymath.h"
#include "raygui.h"
#include <algorithm>
#include <string>

namespace {

constexpr float H = 0.8660254f;   // sqrt(3)/2

// Tile centres on a simple grid, same numbering as board_indexing.png:
// x step = 1.5 * hexSize, y step = H * hexSize (half a hex height).
constexpr int TILE_GRID[NUM_TILES][2] = {
    { 0,-4}, { 1,-3}, { 2,-2}, { 2, 0}, { 2, 2}, { 1, 3},   // outer ring, tile 1 at the top, clockwise
    { 0, 4}, {-1, 3}, {-2, 2}, {-2, 0}, {-2,-2}, {-1,-3},
    { 0,-2}, { 1,-1}, { 1, 1}, { 0, 2}, {-1, 1}, {-1,-1},   // inner ring
    { 0, 0},                                                // centre
};

// Corner offsets (in units of hexSize) in the same order as TileLinks::corners:
// upper-left, upper-right, right, lower-right, lower-left, left.  (y grows downward in raylib)
constexpr Vector2 CORNER_OFFSET[6] = {
    {-0.5f, -H}, {0.5f, -H}, {1.f, 0.f}, {0.5f, H}, {-0.5f, H}, {-1.f, 0.f},
};

Color resourceColor(Resource r) {
    switch (r) {
        case Resource::Wood:  return {34, 110, 52, 255};
        case Resource::Brick: return {178, 82, 45, 255};
        case Resource::Wool:  return {150, 205, 90, 255};
        case Resource::Grain: return {232, 196, 72, 255};
        case Resource::Ore:   return {128, 130, 140, 255};
        default:              return {218, 198, 150, 255};   // Desert
    }
}

constexpr float BTN_SIZE = 44, BTN_GAP = 8;

Rectangle resourceButtonRect(Vector2 origin, Resource r) {
    return { origin.x + static_cast<int>(r) * (BTN_SIZE + BTN_GAP), origin.y, BTN_SIZE, BTN_SIZE };
}

// ---- side panel layout (shared by drawing and playerAt) ----
constexpr int PANEL_X = 860, PANEL_Y = 30, PANEL_W = 280;
constexpr int HEADER_H = 50;                     // "Last roll" / "Setup turn" line
constexpr int SETUP_ROW_H = 26;                  // setup: name only
constexpr int GAME_BLOCK_H = 26 + 5 * 18 + 14;   // game: name + 5 resources + gap

Rectangle playerBlockRect(int p) {
    return { (float)PANEL_X - 6, (float)(PANEL_Y + HEADER_H + p * GAME_BLOCK_H) - 4,
             (float)PANEL_W, (float)GAME_BLOCK_H - 6 };
}

// left column next to the side panel: card box beside the name, buy box beside the resources
Rectangle devCardsButtonRect(int p) {
    float y = (float)(PANEL_Y + HEADER_H + p * GAME_BLOCK_H);
    return { (float)PANEL_X - 62, y, 48, 22 };
}
Rectangle buyDevCardButtonRect(int p) {
    float y = (float)(PANEL_Y + HEADER_H + p * GAME_BLOCK_H) + 26;
    return { (float)PANEL_X - 62, y, 48, 5 * 18 };
}

const char* devCardDescription(DevCard c) {
    switch (c) {
        case DevCard::Knight:       return "Move the robber to another tile\nand steal 1 card from a player there.\nCounts towards Largest Army.";
        case DevCard::RoadBuilding: return "Build 2 roads for free.";
        case DevCard::YearOfPlenty: return "Take any 2 resources from the bank.";
        case DevCard::Monopoly:     return "Name a resource: every other player\ngives you all of theirs.";
        case DevCard::VictoryPoint: return "Worth 1 victory point.\nCounted automatically.";
    }
    return "";
}

void drawCenteredText(const char* text, Vector2 pos, int fontSize, Color color) {
    int w = MeasureText(text, fontSize);
    DrawText(text, (int)(pos.x - w / 2.f), (int)(pos.y - fontSize / 2.f), fontSize, color);
}

} // namespace

BoardLayout computeLayout(Vector2 boardCenter, float hexSize) {
    BoardLayout layout{};
    layout.hexSize = hexSize;

    for (int t = 0; t < NUM_TILES; t++) {
        Vector2 c = { boardCenter.x + TILE_GRID[t][0] * 1.5f * hexSize,
                      boardCenter.y + TILE_GRID[t][1] * H    * hexSize };
        layout.tileCenters[t] = c;

        // A shared corner gets written by up to 3 tiles, always with the same position.
        for (int k = 0; k < 6; k++) {
            int corner = TILE_LINKS[t].corners[k];
            layout.corners[corner] = { c.x + CORNER_OFFSET[k].x * hexSize,
                                       c.y + CORNER_OFFSET[k].y * hexSize };
        }
    }

    // Ports: push the edge midpoint outward (away from its land tile) into the water
    for (int i = 0; i < NUM_PORTS; i++) {
        Vector2 a = layout.corners[PORT_LINKS[i].corners[0]];
        Vector2 b = layout.corners[PORT_LINKS[i].corners[1]];
        Vector2 mid = Vector2Lerp(a, b, 0.5f);
        Vector2 out = Vector2Normalize(Vector2Subtract(mid, layout.tileCenters[PORT_LINKS[i].tile]));
        layout.ports[i] = Vector2Add(mid, Vector2Scale(out, hexSize * 0.6f));
    }
    return layout;
}

void drawBoard(const Board& board, const BoardLayout& L, bool showIndices) {
    const float s = L.hexSize;

    // Sea background: a big pointy-top hexagon behind the board
    DrawPoly(L.tileCenters[18], 6, s * 5.3f, 30, {40, 105, 170, 255});

    // Tiles
    for (int t = 0; t < NUM_TILES; t++) {
        Vector2 c = L.tileCenters[t];
        DrawPoly(c, 6, s, 0, resourceColor(board.tiles[t].type));           // rotation 0 = flat-top
        DrawPolyLinesEx(c, 6, s, 0, 3, {60, 45, 30, 255});

        int n = board.tiles[t].number;
        if (n > 0) {
            DrawCircleV(c, s * 0.32f, {245, 232, 200, 255});
            Color numColor = (n == 6 || n == 8) ? Color{190, 30, 30, 255} : BLACK;
            drawCenteredText(std::to_string(n).c_str(), c, (int)(s * 0.36f), numColor);
        }
        if (t == board.robberTile)
            DrawCircleV({c.x - s * 0.45f, c.y}, s * 0.16f, {40, 40, 40, 230});
    }

    // Ports
    for (int i = 0; i < NUM_PORTS; i++) {
        Vector2 pc = L.ports[i];
        for (int c : PORT_LINKS[i].corners)                                    // piers to both corners
            DrawLineEx(L.corners[c], pc, s * 0.07f, {120, 85, 50, 255});

        Resource r = board.ports[i];
        bool generic = (r == Resource::Universal);
        DrawCircleV(pc, s * 0.28f, generic ? Color{245, 232, 200, 255} : resourceColor(r));
        DrawCircleLinesV(pc, s * 0.28f, {60, 45, 30, 255});
        drawCenteredText(generic ? "3:1" : "2:1", pc, (int)(s * 0.22f), BLACK);
    }

    // Roads
    for (int r = 0; r < NUM_ROADS; r++) {
        if (board.roads[r].owner == NONE) continue;
        Vector2 a = L.corners[ROAD_LINKS[r].corners[0]];
        Vector2 b = L.corners[ROAD_LINKS[r].corners[1]];
        a = Vector2Lerp(a, b, 0.15f);                    // shorten a bit so buildings stay visible
        b = Vector2Lerp(b, a, 0.15f / 0.85f);
        DrawLineEx(a, b, s * 0.14f, BLACK);
        DrawLineEx(a, b, s * 0.09f, playerColor(board.roads[r].owner));
    }

    // Settlements and cities
    for (int c = 0; c < NUM_CORNERS; c++) {
        const CornerState& cs = board.corners[c];
        if (cs.building == BuildingType::None) continue;
        float size = (cs.building == BuildingType::City ? 0.42f : 0.26f) * s;
        Rectangle rect = {L.corners[c].x - size / 2, L.corners[c].y - size / 2, size, size};
        DrawRectangleRec(rect, playerColor(cs.owner));
        DrawRectangleLinesEx(rect, 2, BLACK);
    }

    // Debug labels: same numbers as board_indexing.png (code index + 1)
    if (showIndices) {
        for (int t = 0; t < NUM_TILES; t++)
            drawCenteredText(TextFormat("T%d", t + 1),
                             {L.tileCenters[t].x, L.tileCenters[t].y + s * 0.55f}, 16, RAYWHITE);
        for (int r = 0; r < NUM_ROADS; r++) {
            Vector2 m = Vector2Lerp(L.corners[ROAD_LINKS[r].corners[0]], L.corners[ROAD_LINKS[r].corners[1]], 0.5f);
            DrawCircleV(m, 10, {25, 45, 60, 255});
            drawCenteredText(TextFormat("%d", r + 1), m, 10, WHITE);
        }
        for (int c = 0; c < NUM_CORNERS; c++) {
            DrawCircleV(L.corners[c], 11, WHITE);
            DrawCircleLinesV(L.corners[c], 11, {60, 160, 150, 255});
            drawCenteredText(TextFormat("%d", c + 1), L.corners[c], 10, {30, 90, 85, 255});
        }
        for (int i = 0; i < NUM_PORTS; i++){
            drawCenteredText(TextFormat("P%d", i + 1), {L.ports[i].x, L.ports[i].y + s * 0.4f}, 14, RAYWHITE);
        }
    }
}

int cornerAt(const BoardLayout& L, Vector2 p) {
    for (int c = 0; c < NUM_CORNERS; c++) {
        if (Vector2Distance(p, L.corners[c]) < L.hexSize * 0.25f) return c;
    }
    return NONE;
}

int roadAt(const BoardLayout& L, Vector2 p) {
    for (int r = 0; r < NUM_ROADS; r++) {
        Vector2 mid = Vector2Lerp(L.corners[ROAD_LINKS[r].corners[0]], L.corners[ROAD_LINKS[r].corners[1]], 0.5f);
        if (Vector2Distance(p, mid) < L.hexSize * 0.25f) return r;
    }
    return NONE;
}

int tileAt(const BoardLayout& L, Vector2 p) {
    for (int t = 0; t < NUM_TILES; t++)
        if (Vector2Distance(p, L.tileCenters[t]) < L.hexSize * 0.8f) return t;
    return NONE;
}

int portAt(const BoardLayout& L, Vector2 p) {
    for (int i = 0; i < NUM_PORTS; i++)
        if (Vector2Distance(p, L.ports[i]) < L.hexSize * 0.28f) return i;
    return NONE;
}

Color playerColor(int player) {
    static const Color colors[4] = { {220, 50, 47, 255}, {38, 110, 220, 255}, {245, 245, 245, 255}, {240, 140, 20, 255} };
    return (player >= 0 && player < 4) ? colors[player] : GRAY;
}

const char* resourceName(Resource r) {
    static const char* names[] = {"Wood", "Brick", "Wool", "Grain", "Ore", "Desert", "3:1"};
    return names[static_cast<int>(r)];
}

void drawResourceButtons(Vector2 origin) {
    Vector2 m = GetMousePosition();
    for (int i = 0; i < 5; i++) {
        Resource r = static_cast<Resource>(i);
        Rectangle rect = resourceButtonRect(origin, r);
        DrawRectangleRec(rect, resourceColor(r));
        DrawRectangleLinesEx(rect, 2, CheckCollisionPointRec(m, rect) ? YELLOW : BLACK);  // hover
        int w = MeasureText(resourceName(r), 12);
        DrawText(resourceName(r), (int)(rect.x + (BTN_SIZE - w) / 2), (int)(rect.y + BTN_SIZE + 4), 12, LIGHTGRAY);
    }
}

bool woodAt (Vector2 o, Vector2 p) { return CheckCollisionPointRec(p, resourceButtonRect(o, Resource::Wood));  }
bool brickAt(Vector2 o, Vector2 p) { return CheckCollisionPointRec(p, resourceButtonRect(o, Resource::Brick)); }
bool woolAt (Vector2 o, Vector2 p) { return CheckCollisionPointRec(p, resourceButtonRect(o, Resource::Wool));  }
bool grainAt(Vector2 o, Vector2 p) { return CheckCollisionPointRec(p, resourceButtonRect(o, Resource::Grain)); }
bool oreAt  (Vector2 o, Vector2 p) { return CheckCollisionPointRec(p, resourceButtonRect(o, Resource::Ore));   }

void drawSetupSideboard(const Game& game) {
    int x = PANEL_X, y = PANEL_Y;
    DrawText(TextFormat("Setup turn: %d", game.setupTurn), x, y, 24, RAYWHITE); y += HEADER_H;
    for (int p = 0; p < 4; p++) {
        const Player& pl = game.players[p];
        DrawRectangle(x, y + 2, 16, 16, playerColor(p));
        DrawText(pl.name.c_str(), x + 24, y, 20, p == game.currentPlayer ? YELLOW : RAYWHITE);
        y += SETUP_ROW_H;
    }
}

void drawGameSideboard(const Game& game, int lastRoll) {
    int x = PANEL_X, y = PANEL_Y;
    DrawText(TextFormat("Last roll: %d", lastRoll), x, y, 24, RAYWHITE); y += HEADER_H;
    for (int p = 0; p < 4; p++) {
        const Player& pl = game.players[p];
        Color nameColor = p == game.currentPlayer ? YELLOW : RAYWHITE;
        DrawRectangle(x, y + 2, 16, 16, playerColor(p));
        if (p == game.playerWithLongestRoad && p == game.playerWithLargestArmy) {
            DrawText(TextFormat("%s (%d) [LONGEST ROAD]", pl.name.c_str(), pl.points), x + 24, y, 20, nameColor);
            DrawText(TextFormat("[LARGEST ARMY]"), x + 150, y + 26, 20, nameColor);
        }
        else if (p == game.playerWithLongestRoad)
            DrawText(TextFormat("%s (%d) [LONGEST ROAD]", pl.name.c_str(), pl.points), x + 24, y, 20, nameColor);
        else if (p == game.playerWithLargestArmy)
            DrawText(TextFormat("%s (%d) [LARGEST ARMY]", pl.name.c_str(), pl.points), x + 24, y, 20, nameColor);
        else
            DrawText(TextFormat("%s (%d)", pl.name.c_str(), pl.points), x + 24, y, 20, nameColor);

        // dev card boxes (left of the panel)
        Vector2 mouse = GetMousePosition();
        int cardCount = (int)(pl.devCards.size() + pl.newDevCards.size());
        if (cardCount > 0) {
            Rectangle cr = devCardsButtonRect(p);
            DrawRectangleRec(cr, DARKGRAY);
            DrawRectangleLinesEx(cr, 2, p == game.currentPlayer && CheckCollisionPointRec(mouse, cr) ? YELLOW : BLACK);
            drawCenteredText(TextFormat("%d", cardCount), {cr.x + cr.width / 2, cr.y + cr.height / 2}, 16, RAYWHITE);
        }
        if (p == game.currentPlayer) {
            Rectangle br = buyDevCardButtonRect(p);
            DrawRectangleRec(br, DARKGRAY);
            DrawRectangleLinesEx(br, 2, CheckCollisionPointRec(mouse, br) ? YELLOW : BLACK);
            drawCenteredText("Buy", {br.x + br.width / 2, br.y + br.height / 2 - 9}, 16, RAYWHITE);
            drawCenteredText("card", {br.x + br.width / 2, br.y + br.height / 2 + 9}, 16, RAYWHITE);
        }

        y += 26;
        for (int r = 0; r < 5; r++) {
            auto it = pl.resources.find(static_cast<Resource>(r));
            int n = it == pl.resources.end() ? 0 : it->second;
            DrawText(TextFormat("%s: %d", resourceName(static_cast<Resource>(r)), n), x + 24, y, 16, LIGHTGRAY);
            y += 18;
        }
        y += 14;
    }
}

int playerAt(Vector2 p) {
    for (int i = 0; i < 4; i++)
        if (CheckCollisionPointRec(p, playerBlockRect(i))) return i;
    return NONE;
}

// ===================== development cards =====================

const char* devCardName(DevCard c) {
    static const char* names[] = {"Knight", "Road Building", "Year of Plenty", "Monopoly", "Victory Point"};
    return names[static_cast<int>(c)];
}

bool buyDevCardAt(int player, Vector2 p) { return CheckCollisionPointRec(p, buyDevCardButtonRect(player)); }
bool devCardsAt (int player, Vector2 p)  { return CheckCollisionPointRec(p, devCardsButtonRect(player)); }

bool drawBoughtCardDialog(DevCard card) {
    Rectangle win = {225, 290, 420, 210};
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), {0, 0, 0, 120});
    bool closed = GuiWindowBox(win, "Development card bought") != 0;
    DrawText(devCardName(card), (int)win.x + 20, (int)win.y + 40, 24, DARKGRAY);
    DrawText(devCardDescription(card), (int)win.x + 20, (int)win.y + 75, 18, GRAY);
    if (GuiButton({win.x + win.width / 2 - 50, win.y + win.height - 44, 100, 30}, "OK")) closed = true;
    return closed;
}

int drawDevCardsDialog(const Player& player, bool alreadyPlayed) {
    Rectangle win = {175, 170, 520, 70 + NUM_DEV_CARD_TYPES * 80};
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), {0, 0, 0, 120});
    int result = DEV_DIALOG_NONE;
    if (GuiWindowBox(win, "Your development cards")) result = DEV_DIALOG_CLOSED;

    float y = win.y + 40;
    for (int i = 0; i < NUM_DEV_CARD_TYPES; i++) {
        DevCard c = static_cast<DevCard>(i);
        int ready = (int)std::count(player.devCards.begin(), player.devCards.end(), c);
        int fresh = (int)std::count(player.newDevCards.begin(), player.newDevCards.end(), c);
        if (ready + fresh == 0) continue;

        bool playable = ready > 0 && c != DevCard::VictoryPoint && !alreadyPlayed;
        if (!playable) GuiDisable();
        const char* label = fresh > 0 ? TextFormat("%s  x%d  (+%d new)", devCardName(c), ready, fresh)
                                      : TextFormat("%s  x%d", devCardName(c), ready);
        if (GuiButton({win.x + 20, y, 220, 50}, label)) result = i;
        GuiEnable();
        DrawText(devCardDescription(c), (int)win.x + 255, (int)y + 2, 14, DARKGRAY);
        y += 70;
    }
    if (alreadyPlayed) DrawText("You already played a card this turn.", (int)win.x + 20, (int)(win.y + win.height - 26), 16, MAROON);
    return result;
}

Resource drawResourceChoiceDialog(const char* title) {
    Rectangle win = {225, 330, 420, 140};
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), {0, 0, 0, 120});
    GuiWindowBox(win, title);                                 // no closing: a choice is required
    Resource chosen = Resource::None;
    for (int i = 0; i < 5; i++) {
        Rectangle b = {win.x + 20 + i * 78, win.y + 45, 68, 68};
        Vector2 m = GetMousePosition();
        DrawRectangleRec(b, resourceColor(static_cast<Resource>(i)));
        DrawRectangleLinesEx(b, 2, CheckCollisionPointRec(m, b) ? YELLOW : BLACK);
        drawCenteredText(resourceName(static_cast<Resource>(i)), {b.x + b.width / 2, b.y + b.height + 10}, 12, DARKGRAY);
        if (CheckCollisionPointRec(m, b) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) chosen = static_cast<Resource>(i);
    }
    return chosen;
}
