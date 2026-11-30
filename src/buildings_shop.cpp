#include "buildings_shop.h"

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
  DrawCircleV(center, radius, Color{168, 116, 18, 255});
  DrawCircleV(center, radius * 0.8f, Color{245, 190, 40, 255});
  DrawCircleV({center.x - radius * 0.28f, center.y - radius * 0.28f}, radius * 0.28f, GOLD_TEXT);
}

struct Row
{
  Rectangle row;
  Rectangle iconBox;
  float textX;
  float textWidth;
  Rectangle button;
};

Row layoutRow(float x, float y, float width)
{
  Row r;
  r.row = {x, y, width, ROW_HEIGHT};
  r.iconBox = {x + 12, y + (ROW_HEIGHT - ICON_SIZE) / 2, ICON_SIZE, ICON_SIZE};
  r.textX = r.iconBox.x + ICON_SIZE + 14;
  r.button = {x + width - BUTTON_WIDTH - 12, y + (ROW_HEIGHT - BUTTON_HEIGHT) / 2 - 8, BUTTON_WIDTH, BUTTON_HEIGHT};
  r.textWidth = r.button.x - 12 - r.textX;
  DrawRectangleRec(r.row, gui::color::edgeDark);
  DrawRectangleGradientV(static_cast<int>(r.row.x + 1), static_cast<int>(r.row.y + 1),
                         static_cast<int>(r.row.width - 2), static_cast<int>(r.row.height - 2),
                         Color{62, 61, 60, 255}, Color{44, 43, 43, 255});
  DrawRectangleRec(r.iconBox, gui::color::edgeDark);
  DrawRectangleRec({r.iconBox.x + 2, r.iconBox.y + 2, r.iconBox.width - 4, r.iconBox.height - 4},
                   Color{74, 104, 52, 255});
  return r;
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

BuildingsShopResult drawBuildingsShop(GameState& state)
{
  using namespace game;
  const float screenWidth = static_cast<float>(GetScreenWidth());
  const float screenHeight = static_cast<float>(GetScreenHeight());
  BuildingsShopResult result = BuildingsShopResult::None;
  if (IsKeyPressed(KEY_ESCAPE))
    result = BuildingsShopResult::Back;

  const int rows = 1 + BUILDING_TYPE_COUNT;
  const float width = std::min(760.0f, screenWidth - 32.0f);
  const float contentHeight = rows * ROW_HEIGHT + (rows - 1) * ROW_GAP + 20 + 30 + BUTTON_HEIGHT;
  const float height = contentHeight + 2 * PADDING + gui::PANEL_TITLE_HEIGHT + gui::PANEL_PADDING + 4;
  const float titleHeight = 80.0f;
  float y = std::max(12.0f, (screenHeight - titleHeight - 20 - height) * 0.5f);
  gui::drawGameTitle("Budovy", {screenWidth * 0.5f, y + titleHeight * 0.5f}, gui::TITLE_FONT_SIZE);
  y += titleHeight + 20;

  const Rectangle panel = {(screenWidth - width) * 0.5f, y, width, height};
  const Rectangle inner = gui::drawPanel(panel, "Obchod s budovami");
  const float x = inner.x + PADDING;
  const float rowWidth = inner.width - 2 * PADDING;
  float rowY = inner.y + PADDING;

  // --- Domeček ---
  {
    const Row r = layoutRow(x, rowY, rowWidth);
    const int level = houseLevel(state);
    drawHouseShape({r.iconBox.x + r.iconBox.width / 2, r.iconBox.y + r.iconBox.height / 2 + 8}, ICON_SIZE * 0.72f,
                   level);
    const HouseLevel& now = houseStats(level);
    float textY = r.row.y + 10;
    const char* const HOUSE_NAMES[] = {"Týpí", "Srub", "Kamenný dům"};
    drawShadowText(gui::boldFont(),
                   TextFormat("Domeček: %s  ·  %d. úroveň", HOUSE_NAMES[std::clamp(level, 1, 3) - 1], level),
                   {r.textX, textY},
                   gui::BOLD_FONT_SIZE, gui::color::title);
    textY += 28;
    DrawTextEx(gui::regularFont(),
               TextFormat("Teď: %d %s  ·  %d %s %s %g s", now.hp, livesWord(now.hp), now.gold, goldWord(now.gold),
                          everyWord(now.interval), static_cast<double>(now.interval)),
               {r.textX, textY}, gui::REGULAR_FONT_SIZE, 0.0f, gui::color::text);
    textY += 20;
    if (level < HOUSE_MAX_LEVEL)
    {
      const HouseLevel& next = houseStats(level + 1);
      DrawTextEx(gui::regularFont(),
                 TextFormat("Po vylepšení: %d %s  ·  %d %s každých %g s", next.hp, livesWord(next.hp), next.gold,
                            goldWord(next.gold), static_cast<double>(next.interval)),
                 {r.textX, textY}, gui::REGULAR_FONT_SIZE, 0.0f, GREEN_TEXT);
      const int price = HOUSE_UPGRADE_PRICES[level - 1];
      if (buyButton(r.button, "Vylepšit za " + std::to_string(price), price, state.totalEarnings) &&
          result == BuildingsShopResult::None)
      {
        state.totalEarnings -= price;
        state.upgrades[HOUSE_UPGRADE_KEY] = level + 1;
        result = BuildingsShopResult::Purchased;
      }
    }
    else
    {
      DrawTextEx(gui::regularFont(), "Když padne, prohraješ.", {r.textX, textY}, gui::REGULAR_FONT_SIZE, 0.0f,
                 gui::color::textDim);
      gui::drawTextCentered(gui::boldFont(), "Nejvyšší úroveň", {r.button.x + r.button.width / 2,
                            r.button.y + r.button.height / 2}, gui::BOLD_FONT_SIZE, GREEN_TEXT);
    }
    rowY += ROW_HEIGHT + ROW_GAP;
  }

  // --- Budovy k odemčení (a jejich lepší úrovně) ---
  for (int i = 0; i < BUILDING_TYPE_COUNT; ++i)
  {
    const BuildingType type = static_cast<BuildingType>(i);
    const BuildingInfo& info = buildingInfo(type);
    const int unlocked = buildingUnlockedLevel(state, type);
    const int shownLevel = std::max(1, unlocked);
    const BuildingLevel& now = buildingLevel(type, shownLevel);
    const Row r = layoutRow(x, rowY, rowWidth);
    drawBuildingIcon({r.iconBox.x + r.iconBox.width / 2, r.iconBox.y + r.iconBox.height / 2 + 2}, ICON_SIZE * 0.95f,
                     type, 0.0f, unlocked > 0 ? 1.0f : 0.55f, shownLevel);
    float textY = r.row.y + 10;
    const char* title = info.levelCount > 1 && unlocked > 0 ? TextFormat("%s  ·  %d. úroveň", info.name, unlocked)
                                                             : info.name;
    drawShadowText(gui::boldFont(), title, {r.textX, textY}, gui::BOLD_FONT_SIZE, gui::color::title);
    textY += 28;
    DrawTextEx(gui::regularFont(), info.description, {r.textX, textY}, gui::REGULAR_FONT_SIZE, 0.0f, gui::color::text);
    textY += 20;
    DrawTextEx(gui::regularFont(),
               TextFormat("Ve hře stojí %d zlaťáků  ·  %d %s  ·  %d %s %s %g s", now.cost, now.hp,
                          livesWord(now.hp), now.goldPerTick, incomeWord(info, now.goldPerTick),
                          everyWord(now.interval), static_cast<double>(now.interval)),
               {r.textX, textY}, gui::REGULAR_FONT_SIZE, 0.0f, gui::color::textDim);
    textY += 20;
    if (unlocked > 0 && unlocked < info.levelCount)
    {
      const BuildingLevel& next = buildingLevel(type, unlocked + 1);
      DrawTextEx(gui::regularFont(),
                 TextFormat("Lepší (%d. úroveň): ve hře %d zlaťáků  ·  %d %s  ·  %d %s %s %g s", unlocked + 1, next.cost,
                            next.hp, livesWord(next.hp), next.goldPerTick, incomeWord(info, next.goldPerTick),
                            everyWord(next.interval), static_cast<double>(next.interval)),
                 {r.textX, textY}, gui::REGULAR_FONT_SIZE, 0.0f, GREEN_TEXT);
    }
    if (unlocked >= info.levelCount)
      gui::drawTextCentered(gui::boldFont(), info.levelCount > 1 ? "Nejvyšší úroveň" : "Odemčeno",
                            {r.button.x + r.button.width / 2, r.button.y + r.button.height / 2}, gui::BOLD_FONT_SIZE,
                            GREEN_TEXT);
    else
    {
      const int price = buildingLevel(type, unlocked + 1).shopPrice;
      const std::string label = (unlocked == 0 ? "Koupit za " : "Vylepšit za ") + std::to_string(price);
      if (buyButton(r.button, label, price, state.totalEarnings) && result == BuildingsShopResult::None)
      {
        state.totalEarnings -= price;
        state.buildings[info.unlockKey] = unlocked + 1;
        result = BuildingsShopResult::Purchased;
      }
    }
    rowY += ROW_HEIGHT + ROW_GAP;
  }

  // Výdělky a zpět.
  rowY += 10 - ROW_GAP;
  const std::string earnings = "Tvoje celkové výdělky: " + std::to_string(state.totalEarnings);
  const Vector2 earningsSize = MeasureTextEx(gui::boldFont(), earnings.c_str(), gui::BOLD_FONT_SIZE, 0.0f);
  const float earningsX = inner.x + (inner.width - earningsSize.x) / 2 + 12;
  drawCoin({earningsX - 16, rowY + 12}, 10);
  drawShadowText(gui::boldFont(), earnings.c_str(), {earningsX, rowY}, gui::BOLD_FONT_SIZE, GOLD_TEXT);
  rowY += 40;
  if (gui::button({x, rowY, rowWidth, BUTTON_HEIGHT}, "Zpět") && result == BuildingsShopResult::None)
    result = BuildingsShopResult::Back;
  return result;
}
