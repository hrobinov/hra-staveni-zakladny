#include "upgrades_screen.h"

#include <raylib.h>

#include <algorithm>
#include <string>

#include "game.h"
#include "gui.h"

namespace
{
const float PADDING = 14.0f;
const float ROW_HEIGHT = 112.0f;
const float ROW_GAP = 10.0f;
const float ICON_SIZE = 88.0f;
const float BUTTON_HEIGHT = 44.0f;
const float BUTTON_WIDTH = 190.0f;
const Color GOLD_TEXT = {255, 228, 130, 255};
const Color GREEN_TEXT = {140, 230, 110, 255};
const Color RED_TEXT = {255, 150, 140, 255};

void drawShadowText(const Font& font, const char* text, Vector2 position, float size, Color color)
{
  DrawTextEx(font, text, {position.x, position.y + 1}, size, 0.0f, BLACK);
  DrawTextEx(font, text, position, size, 0.0f, color);
}

void drawCoin(Vector2 center, float radius)
{
  DrawCircleV({center.x, center.y + radius * 0.15f}, radius, Color{90, 60, 10, 255});
  DrawCircleV(center, radius, Color{168, 116, 18, 255});
  DrawCircleV(center, radius * 0.8f, Color{245, 190, 40, 255});
  DrawCircleV({center.x - radius * 0.28f, center.y - radius * 0.28f}, radius * 0.28f, GOLD_TEXT);
}

// Ikona: hromádka zlaťáků.
void drawCoinPile(Vector2 c, float size)
{
  const float r = size * 0.16f;
  DrawEllipse(static_cast<int>(c.x), static_cast<int>(c.y + size * 0.32f), size * 0.4f, size * 0.08f,
              Color{0, 0, 0, 70});
  const Vector2 coins[] = {{-1.3f, 1.2f}, {0.0f, 1.3f}, {1.3f, 1.2f}, {-0.65f, 0.15f}, {0.65f, 0.15f}, {0.0f, -0.9f}};
  for (const Vector2& o : coins)
    drawCoin({c.x + o.x * r, c.y + o.y * r}, r);
}

// Ikona: dvě šipky „>>“ (rychlost).
void drawSpeedIcon(Vector2 c, float size)
{
  for (int k = 0; k < 2; ++k)
  {
    const float ox = (k - 0.5f) * size * 0.26f;
    const Vector2 a = {c.x + ox - size * 0.14f, c.y - size * 0.24f};
    const Vector2 b = {c.x + ox + size * 0.16f, c.y};
    const Vector2 d = {c.x + ox - size * 0.14f, c.y + size * 0.24f};
    DrawTriangle(a, d, b, Color{40, 30, 10, 255});
    DrawTriangle({a.x + 3, a.y + 6}, {d.x + 3, d.y - 6}, {b.x - 4, b.y}, Color{255, 210, 80, 255});
  }
}

// Řádek s ikonou, popisem a tlačítkem; vrací obdélník tlačítka.
Rectangle drawRow(float x, float y, float width, float& textX, bool speedIcon = false)
{
  const Rectangle row = {x, y, width, ROW_HEIGHT};
  const Rectangle iconBox = {x + 12, y + (ROW_HEIGHT - ICON_SIZE) / 2, ICON_SIZE, ICON_SIZE};
  DrawRectangleRec(row, gui::color::edgeDark);
  DrawRectangleGradientV(static_cast<int>(row.x + 1), static_cast<int>(row.y + 1), static_cast<int>(row.width - 2),
                         static_cast<int>(row.height - 2), Color{62, 61, 60, 255}, Color{44, 43, 43, 255});
  DrawRectangleRec(iconBox, gui::color::edgeDark);
  DrawRectangleRec({iconBox.x + 2, iconBox.y + 2, iconBox.width - 4, iconBox.height - 4}, Color{74, 104, 52, 255});
  if (speedIcon)
    drawSpeedIcon({iconBox.x + iconBox.width / 2, iconBox.y + iconBox.height / 2}, ICON_SIZE * 0.9f);
  else
    drawCoinPile({iconBox.x + iconBox.width / 2, iconBox.y + iconBox.height / 2}, ICON_SIZE * 0.9f);
  textX = iconBox.x + ICON_SIZE + 14;
  return {x + width - BUTTON_WIDTH - 12, y + (ROW_HEIGHT - BUTTON_HEIGHT) / 2 - 8, BUTTON_WIDTH, BUTTON_HEIGHT};
}

// Tlačítko nákupu s poznámkou pod ním. Vrací true, když se kliklo a je na to dost výdělků.
bool buyButton(const Rectangle& button, const std::string& label, int price, int64_t earnings)
{
  const bool affordable = earnings >= price;
  const bool clicked = gui::button(button, label.c_str());
  const std::string note = affordable ? "výdělků" : "chybí " + std::to_string(price - earnings) + " výdělků";
  gui::drawTextCentered(gui::regularFont(), note.c_str(), {button.x + button.width / 2, button.y + button.height + 14},
                        gui::REGULAR_FONT_SIZE, affordable ? gui::color::textDim : RED_TEXT);
  return clicked && affordable;
}
} // namespace

UpgradesScreenResult drawUpgradesScreen(GameState& state)
{
  using namespace game;
  const float screenWidth = static_cast<float>(GetScreenWidth());
  const float screenHeight = static_cast<float>(GetScreenHeight());
  UpgradesScreenResult result = UpgradesScreenResult::None;
  if (IsKeyPressed(KEY_ESCAPE))
    result = UpgradesScreenResult::Back;

  const float width = std::min(760.0f, screenWidth - 32.0f);
  const int rows = 2;
  const float contentHeight = rows * ROW_HEIGHT + (rows - 1) * ROW_GAP + 20 + 30 + BUTTON_HEIGHT;
  const float height = contentHeight + 2 * PADDING + gui::PANEL_TITLE_HEIGHT + gui::PANEL_PADDING + 4;
  const float titleHeight = 80.0f;
  float y = std::max(12.0f, (screenHeight - titleHeight - 20 - height) * 0.5f);
  gui::drawGameTitle("Dlouhodobá vylepšení", {screenWidth * 0.5f, y + titleHeight * 0.5f}, gui::TITLE_FONT_SIZE);
  y += titleHeight + 20;

  const Rectangle panel = {(screenWidth - width) * 0.5f, y, width, height};
  const Rectangle inner = gui::drawPanel(panel, "Platí v každé další hře");
  const float x = inner.x + PADDING;
  const float rowWidth = inner.width - 2 * PADDING;
  float rowY = inner.y + PADDING;

  // --- Startovní zlato ---
  {
    float textX = 0.0f;
    const Rectangle button = drawRow(x, rowY, rowWidth, textX);
    const int level = startGoldLevel(state);
    const int now = START_GOLD_LEVELS[level];
    float textY = rowY + 10;
    drawShadowText(gui::boldFont(), TextFormat("Startovní zlato  ·  %d/%d", level, START_GOLD_MAX_LEVEL),
                   {textX, textY}, gui::BOLD_FONT_SIZE, gui::color::title);
    textY += 28;
    DrawTextEx(gui::regularFont(), TextFormat("Teď začínáš hru s %d %s.", now, now == 1 ? "zlaťákem" : "zlaťáky"),
               {textX, textY}, gui::REGULAR_FONT_SIZE, 0.0f, gui::color::text);
    textY += 20;
    if (level < START_GOLD_MAX_LEVEL)
    {
      const int next = START_GOLD_LEVELS[level + 1];
      DrawTextEx(gui::regularFont(), TextFormat("Po vylepšení: %d zlaťáků na začátku", next), {textX, textY},
                 gui::REGULAR_FONT_SIZE, 0.0f, GREEN_TEXT);
      const int price = START_GOLD_PRICES[level];
      if (buyButton(button, "Vylepšit za " + std::to_string(price), price, state.totalEarnings) &&
          result == UpgradesScreenResult::None)
      {
        state.totalEarnings -= price;
        state.upgrades[START_GOLD_UPGRADE_KEY] = level + 1;
        result = UpgradesScreenResult::Purchased;
      }
    }
    else
      gui::drawTextCentered(gui::boldFont(), "Nejvyšší úroveň", {button.x + button.width / 2,
                            button.y + button.height / 2}, gui::BOLD_FONT_SIZE, GREEN_TEXT);
    rowY += ROW_HEIGHT + ROW_GAP;
  }

  // --- 2× rychleji ---
  {
    float textX = 0.0f;
    const Rectangle button = drawRow(x, rowY, rowWidth, textX, true);
    const bool owned = isSpeedUnlocked(state);
    float textY = rowY + 10;
    drawShadowText(gui::boldFont(), "2× rychleji", {textX, textY}, gui::BOLD_FONT_SIZE, gui::color::title);
    textY += 28;
    DrawTextEx(gui::regularFont(), "Ve hře přibude tlačítko 2× vpravo od hrdinů.", {textX, textY},
               gui::REGULAR_FONT_SIZE, 0.0f, gui::color::text);
    textY += 20;
    DrawTextEx(gui::regularFont(), "Všechno (i zombíci) pak jde 2× rychleji.", {textX, textY}, gui::REGULAR_FONT_SIZE,
               0.0f, gui::color::text);
    textY += 20;
    DrawTextEx(gui::regularFont(), "Dalším kliknutím zase normálně.", {textX, textY}, gui::REGULAR_FONT_SIZE, 0.0f,
               gui::color::textDim);
    if (owned)
      gui::drawTextCentered(gui::boldFont(), "Koupeno", {button.x + button.width / 2, button.y + button.height / 2},
                            gui::BOLD_FONT_SIZE, GREEN_TEXT);
    else if (buyButton(button, "Koupit za " + std::to_string(SPEED_UPGRADE_PRICE), SPEED_UPGRADE_PRICE,
                       state.totalEarnings) &&
             result == UpgradesScreenResult::None)
    {
      state.totalEarnings -= SPEED_UPGRADE_PRICE;
      state.upgrades[SPEED_UPGRADE_KEY] = 1;
      result = UpgradesScreenResult::Purchased;
    }
    rowY += ROW_HEIGHT;
  }

  // Výdělky a zpět.
  rowY += 10;
  const std::string earnings = "Tvoje celkové výdělky: " + std::to_string(state.totalEarnings);
  const Vector2 earningsSize = MeasureTextEx(gui::boldFont(), earnings.c_str(), gui::BOLD_FONT_SIZE, 0.0f);
  const float earningsX = inner.x + (inner.width - earningsSize.x) / 2 + 12;
  drawCoin({earningsX - 16, rowY + 12}, 10);
  drawShadowText(gui::boldFont(), earnings.c_str(), {earningsX, rowY}, gui::BOLD_FONT_SIZE, GOLD_TEXT);
  rowY += 40;
  if (gui::button({x, rowY, rowWidth, BUTTON_HEIGHT}, "Zpět") && result == UpgradesScreenResult::None)
    result = UpgradesScreenResult::Back;
  return result;
}
