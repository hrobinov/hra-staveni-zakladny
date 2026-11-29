#include "base_screen.h"

#include <raylib.h>

#include <algorithm>
#include <string>
#include <vector>

#include "game.h"
#include "gui.h"

namespace
{
const float PADDING = 14.0f;
const float BUTTON_HEIGHT = 44.0f;
const Color GOLD_TEXT = {255, 228, 130, 255};
const Color GRASS = {74, 108, 52, 255};
const Color GRASS_EDGE = {52, 80, 36, 255};
const Color DIRT = {126, 99, 66, 255};
const Color DIRT_EDGE = {72, 54, 34, 255};
const Color CANDIDATE = {120, 220, 90, 255};
const Color DANGER = {221, 72, 60, 255};

void drawShadowText(const Font& font, const char* text, Vector2 position, float size, Color color)
{
  DrawTextEx(font, text, {position.x, position.y + 1}, size, 0.0f, BLACK);
  DrawTextEx(font, text, position, size, 0.0f, color);
}

void drawCoin(Vector2 center, float radius)
{
  DrawCircleV(center, radius, Color{168, 116, 18, 255});
  DrawCircleV(center, radius * 0.8f, Color{245, 190, 40, 255});
  DrawCircleV({center.x - radius * 0.28f, center.y - radius * 0.28f}, radius * 0.28f, GOLD_TEXT);
}

void drawMiniHouse(Rectangle cell)
{
  const float w = cell.width;
  const Vector2 c = {cell.x + w / 2, cell.y + cell.height / 2};
  DrawRectangleRec({c.x - 0.3f * w, c.y - 0.08f * w, 0.6f * w, 0.4f * w}, Color{139, 90, 43, 255});
  DrawRectangleLinesEx({c.x - 0.3f * w, c.y - 0.08f * w, 0.6f * w, 0.4f * w}, 1.5f, Color{52, 32, 15, 255});
  DrawTriangle({c.x, c.y - 0.42f * w}, {c.x - 0.4f * w, c.y - 0.06f * w}, {c.x + 0.4f * w, c.y - 0.06f * w},
               Color{112, 48, 30, 255});
  DrawRectangleRec({c.x - 0.07f * w, c.y + 0.1f * w, 0.14f * w, 0.22f * w}, Color{74, 44, 20, 255});
}
} // namespace

BaseScreenResult drawBaseScreen(GameState& state)
{
  using namespace game;
  const float screenWidth = static_cast<float>(GetScreenWidth());
  const float screenHeight = static_cast<float>(GetScreenHeight());
  BaseScreenResult result = BaseScreenResult::None;
  if (IsKeyPressed(KEY_ESCAPE))
    result = BaseScreenResult::Back;

  const float titleHeight = 70.0f;
  float y = 14.0f;
  gui::drawGameTitle("Tvoje základna", {screenWidth * 0.5f, y + titleHeight * 0.5f}, gui::TITLE_FONT_SIZE * 0.75f);
  y += titleHeight + 8;

  const float width = std::min(780.0f, screenWidth - 32.0f);
  const float height = screenHeight - y - 16.0f;
  const Rectangle panel = {(screenWidth - width) * 0.5f, y, width, height};
  const Rectangle inner = gui::drawPanel(panel, "Rozšíření plochy");
  const float x = inner.x + PADDING;
  const float innerWidth = inner.width - 2 * PADDING;
  float rowY = inner.y + PADDING;

  const std::vector<Tile> owned = getBuildTiles(state);
  const std::vector<Tile> candidates = getExpansionCandidates(state);
  const bool affordable = state.totalEarnings >= TILE_PRICE;

  const std::string intro = "Klikni na zelené políčko a kup ho za " + std::to_string(TILE_PRICE) +
                            " výdělků. Ve hře na něm pak můžeš stavět.";
  DrawTextEx(gui::regularFont(), intro.c_str(), {x, rowY}, gui::REGULAR_FONT_SIZE, 0.0f, gui::color::text);
  rowY += 22;
  const std::string count = "Políček na stavění: " + std::to_string(owned.size());
  DrawTextEx(gui::regularFont(), count.c_str(), {x, rowY}, gui::REGULAR_FONT_SIZE, 0.0f, gui::color::textDim);
  rowY += 26;

  // Mapa: vlastní políčka, domeček a políčka, která jde koupit.
  const float footerHeight = 30 + 10 + BUTTON_HEIGHT;
  const Rectangle mapArea = {x, rowY, innerWidth, inner.y + inner.height - PADDING - footerHeight - 8 - rowY};
  int minX = 0, minY = 0, maxX = 0, maxY = 0;
  for (const Tile& tile : candidates)
  {
    minX = std::min(minX, tile.x);
    minY = std::min(minY, tile.y);
    maxX = std::max(maxX, tile.x);
    maxY = std::max(maxY, tile.y);
  }
  const int columns = maxX - minX + 1;
  const int rows = maxY - minY + 1;
  const float cell = std::min({mapArea.width / columns, mapArea.height / rows, 64.0f});
  const float originX = mapArea.x + (mapArea.width - cell * columns) / 2;
  const float originY = mapArea.y + (mapArea.height - cell * rows) / 2;
  auto cellRect = [&](Tile tile) {
    return Rectangle{originX + (tile.x - minX) * cell, originY + (tile.y - minY) * cell, cell, cell};
  };

  DrawRectangleRec(mapArea, GRASS_EDGE);
  DrawRectangleRec({mapArea.x + 2, mapArea.y + 2, mapArea.width - 4, mapArea.height - 4}, GRASS);

  for (const Tile& tile : owned)
  {
    const Rectangle r = cellRect(tile);
    DrawRectangleRec({r.x + 2, r.y + 2, r.width - 4, r.height - 4}, DIRT_EDGE);
    DrawRectangleRec({r.x + 4, r.y + 4, r.width - 8, r.height - 8}, DIRT);
  }
  {
    const Rectangle r = cellRect({0, 0});
    DrawRectangleRec({r.x + 2, r.y + 2, r.width - 4, r.height - 4}, DIRT_EDGE);
    DrawRectangleRec({r.x + 4, r.y + 4, r.width - 8, r.height - 8}, DIRT);
    drawMiniHouse(r);
  }

  const Vector2 mouse = GetMousePosition();
  const float pulse = 0.5f + 0.5f * std::sin(static_cast<float>(GetTime()) * 5.0f);
  const Tile* hovered = nullptr;
  for (const Tile& tile : candidates)
  {
    const Rectangle r = cellRect(tile);
    const Rectangle pad = {r.x + 4, r.y + 4, r.width - 8, r.height - 8};
    const bool hover = CheckCollisionPointRec(mouse, r);
    if (hover)
      hovered = &tile;
    const Color color = affordable ? CANDIDATE : DANGER;
    DrawRectangleRec(pad, Fade(color, hover ? 0.45f : 0.12f + 0.08f * pulse));
    DrawRectangleLinesEx(pad, hover ? 3.0f : 1.5f, Fade(color, hover ? 1.0f : 0.6f));
    const float plus = cell * 0.18f;
    const Vector2 c = {r.x + r.width / 2, r.y + r.height / 2};
    DrawLineEx({c.x - plus, c.y}, {c.x + plus, c.y}, 3.0f, Fade(WHITE, hover ? 0.95f : 0.5f));
    DrawLineEx({c.x, c.y - plus}, {c.x, c.y + plus}, 3.0f, Fade(WHITE, hover ? 0.95f : 0.5f));
  }

  if (hovered)
  {
    SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && result == BaseScreenResult::None && buyExtraTile(state, *hovered))
      result = BaseScreenResult::Purchased;

    const std::string label = affordable ? "Koupit políčko za " + std::to_string(TILE_PRICE)
                                         : "Chybí " + std::to_string(TILE_PRICE - state.totalEarnings) + " výdělků";
    const Vector2 size = MeasureTextEx(gui::boldFont(), label.c_str(), gui::BOLD_FONT_SIZE, 0.0f);
    Rectangle bubble = {mouse.x + 18, mouse.y + 14, size.x + 44, size.y + 10};
    bubble.x = std::min(bubble.x, screenWidth - bubble.width - 4);
    DrawRectangleRec(bubble, Color{40, 39, 38, 240});
    DrawRectangleLinesEx(bubble, 2.0f, affordable ? CANDIDATE : DANGER);
    drawCoin({bubble.x + 18, bubble.y + bubble.height / 2}, 9);
    drawShadowText(gui::boldFont(), label.c_str(), {bubble.x + 34, bubble.y + 5}, gui::BOLD_FONT_SIZE,
                   affordable ? gui::color::text : Color{255, 160, 150, 255});
  }

  // Výdělky a zpět.
  float footerY = inner.y + inner.height - PADDING - footerHeight;
  const std::string earnings = "Tvoje celkové výdělky: " + std::to_string(state.totalEarnings);
  const Vector2 earningsSize = MeasureTextEx(gui::boldFont(), earnings.c_str(), gui::BOLD_FONT_SIZE, 0.0f);
  const float earningsX = inner.x + (inner.width - earningsSize.x) / 2 + 12;
  drawCoin({earningsX - 16, footerY + 12}, 10);
  drawShadowText(gui::boldFont(), earnings.c_str(), {earningsX, footerY}, gui::BOLD_FONT_SIZE, GOLD_TEXT);
  footerY += 40;
  if (gui::button({x, footerY, innerWidth, BUTTON_HEIGHT}, "Zpět") && result == BaseScreenResult::None)
    result = BaseScreenResult::Back;
  return result;
}
