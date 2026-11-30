#include "hero_shop.h"

#include <raylib.h>

#include <algorithm>
#include <string>

#include "game.h"
#include "gui.h"

namespace
{
const float PADDING = 14.0f;
const float ROW_HEIGHT = 128.0f;
const float ROW_GAP = 10.0f;
const float ICON_SIZE = 88.0f;
const float BUTTON_HEIGHT = 44.0f;
const Color GOLD_TEXT = {255, 228, 130, 255};
const Color GREEN_TEXT = {140, 230, 110, 255};
const Color RED_TEXT = {255, 150, 140, 255};

void drawShadowText(const Font& font, const char* text, Vector2 position, float size, Color color)
{
  DrawTextEx(font, text, {position.x, position.y + 1}, size, 0.0f, BLACK);
  DrawTextEx(font, text, position, size, 0.0f, color);
}

// Vypíše text po slovech do zadané šířky. Vrací výšku.
float drawWrapped(const char* text, Vector2 position, float maxWidth, Color color)
{
  const Font& font = gui::regularFont();
  const float size = gui::REGULAR_FONT_SIZE;
  std::string line;
  std::string word;
  float y = position.y;
  auto flush = [&]() {
    if (line.empty())
      return;
    DrawTextEx(font, line.c_str(), {position.x, y}, size, 0.0f, color);
    y += size + 3;
    line.clear();
  };
  const std::string all = std::string(text) + " ";
  for (char ch : all)
  {
    if (ch != ' ')
    {
      word += ch;
      continue;
    }
    const std::string candidate = line.empty() ? word : line + " " + word;
    if (!line.empty() && MeasureTextEx(font, candidate.c_str(), size, 0.0f).x > maxWidth)
    {
      flush();
      line = word;
    }
    else
      line = candidate;
    word.clear();
  }
  flush();
  return y - position.y;
}

void drawCoin(Vector2 center, float radius)
{
  DrawCircleV(center, radius, Color{168, 116, 18, 255});
  DrawCircleV(center, radius * 0.8f, Color{245, 190, 40, 255});
  DrawCircleV({center.x - radius * 0.28f, center.y - radius * 0.28f}, radius * 0.28f, GOLD_TEXT);
}
} // namespace

HeroShopResult drawHeroShop(GameState& state)
{
  using namespace game;
  const float screenWidth = static_cast<float>(GetScreenWidth());
  const float screenHeight = static_cast<float>(GetScreenHeight());
  HeroShopResult result = HeroShopResult::None;

  if (IsKeyPressed(KEY_ESCAPE))
    result = HeroShopResult::Back;

  const float width = std::min(720.0f, screenWidth - 32.0f);
  const float contentHeight = UNIT_TYPE_COUNT * ROW_HEIGHT + (UNIT_TYPE_COUNT - 1) * ROW_GAP + 20 + 30 + BUTTON_HEIGHT;
  const float height = contentHeight + 2 * PADDING + gui::PANEL_TITLE_HEIGHT + gui::PANEL_PADDING + 4;
  const float titleHeight = 80.0f;
  float y = std::max(12.0f, (screenHeight - titleHeight - 20 - height) * 0.5f);

  gui::drawGameTitle("Hrdinové", {screenWidth * 0.5f, y + titleHeight * 0.5f}, gui::TITLE_FONT_SIZE);
  y += titleHeight + 20;

  const Rectangle panel = {(screenWidth - width) * 0.5f, y, width, height};
  const Rectangle inner = gui::drawPanel(panel, "Obchod s hrdiny");
  const float x = inner.x + PADDING;
  const float rowWidth = inner.width - 2 * PADDING;
  float rowY = inner.y + PADDING;

  for (int i = 0; i < UNIT_TYPE_COUNT; ++i)
  {
    const UnitType type = static_cast<UnitType>(i);
    const UnitInfo& info = unitInfo(type);
    const bool unlocked = isUnitUnlocked(state, type);

    // Řádek.
    const Rectangle row = {x, rowY, rowWidth, ROW_HEIGHT};
    DrawRectangleRec(row, gui::color::edgeDark);
    DrawRectangleGradientV(static_cast<int>(row.x + 1), static_cast<int>(row.y + 1), static_cast<int>(row.width - 2),
                           static_cast<int>(row.height - 2), Color{62, 61, 60, 255}, Color{44, 43, 43, 255});

    // Ikona.
    const Rectangle iconBox = {row.x + 12, row.y + (ROW_HEIGHT - ICON_SIZE) / 2, ICON_SIZE, ICON_SIZE};
    DrawRectangleRec(iconBox, gui::color::edgeDark);
    DrawRectangleRec({iconBox.x + 2, iconBox.y + 2, iconBox.width - 4, iconBox.height - 4}, Color{74, 104, 52, 255});
    Soldier icon;
    icon.type = type;
    icon.aimAngle = -PI / 4;
    drawUnit({iconBox.x + iconBox.width / 2, iconBox.y + iconBox.height / 2}, ICON_SIZE, icon, unlocked ? 1.0f : 0.55f);

    // Popis.
    const float textX = iconBox.x + iconBox.width + 14;
    const float buttonWidth = 170.0f;
    const float textWidth = row.x + row.width - buttonWidth - 24 - textX;
    float textY = row.y + 10;
    drawShadowText(gui::boldFont(), info.name, {textX, textY}, gui::BOLD_FONT_SIZE, gui::color::title);
    textY += 28;
    textY += drawWrapped(info.description, {textX, textY}, textWidth, gui::color::text);
    const std::string stats = "Ve hře stojí " + std::to_string(info.cost) + " zlaťáků  ·  " + std::to_string(info.hp[0]) +
                              " " + livesWord(info.hp[0]) + "  ·  zranění " +
                              TextFormat("%g", static_cast<double>(info.damage[0])) + "  ·  střílí každé " +
                              TextFormat("%g", static_cast<double>(info.attackInterval[0])) + " s  ·  dosah " +
                              std::to_string(info.range);
    DrawTextEx(gui::regularFont(), stats.c_str(), {textX, textY + 2}, gui::REGULAR_FONT_SIZE, 0.0f,
               gui::color::textDim);

    // Stav / koupit.
    const Rectangle button = {row.x + row.width - buttonWidth - 12, row.y + (ROW_HEIGHT - BUTTON_HEIGHT) / 2 - 8,
                              buttonWidth, BUTTON_HEIGHT};
    const bool canBuildL2 = info.maxLevel >= 2;
    if (unlocked && canBuildL2)
    {
      // Vylepšení: stavět rovnou 2. úroveň (ve hře za cenu dvou).
      const bool owned = heroMaxBuildLevel(state, type) >= 2;
      gui::drawTextCentered(gui::boldFont(), info.heroKey ? "Odemčeno" : "Od začátku",
                            {button.x + button.width / 2, row.y + 18}, gui::BOLD_FONT_SIZE, GREEN_TEXT);
      DrawTextEx(gui::regularFont(),
                 TextFormat("Rovnou 2. úroveň: ve hře za %d zlaťáků (vybereš pravým tlačítkem v liště)",
                            unitBuildCost(type, 2)),
                 {textX, textY + 22}, gui::REGULAR_FONT_SIZE, 0.0f, owned ? GREEN_TEXT : gui::color::textDim);
      const Rectangle upgrade = {button.x, row.y + 38, button.width, BUTTON_HEIGHT};
      if (owned)
        gui::drawTextCentered(gui::regularFont(), "staví i 2. úroveň",
                              {upgrade.x + upgrade.width / 2, upgrade.y + upgrade.height / 2},
                              gui::REGULAR_FONT_SIZE + 2, GREEN_TEXT);
      else
      {
        const bool affordable = state.totalEarnings >= HERO_BUILD_L2_PRICE;
        if (gui::button(upgrade, TextFormat("2. úroveň za %d", HERO_BUILD_L2_PRICE)) &&
            result == HeroShopResult::None && affordable)
        {
          state.totalEarnings -= HERO_BUILD_L2_PRICE;
          state.upgrades[heroBuildL2Key(type)] = 1;
          result = HeroShopResult::Purchased;
        }
        const std::string note = affordable ? "výdělků"
                                            : "chybí " + std::to_string(HERO_BUILD_L2_PRICE - state.totalEarnings) +
                                                " výdělků";
        gui::drawTextCentered(gui::regularFont(), note.c_str(),
                              {upgrade.x + upgrade.width / 2, upgrade.y + upgrade.height + 14},
                              gui::REGULAR_FONT_SIZE, affordable ? gui::color::textDim : RED_TEXT);
      }
    }
    else if (unlocked)
    {
      gui::drawTextCentered(gui::boldFont(), info.heroKey ? "Odemčeno" : "Od začátku",
                            {button.x + button.width / 2, button.y + button.height / 2}, gui::BOLD_FONT_SIZE,
                            GREEN_TEXT);
    }
    else
    {
      const bool affordable = state.totalEarnings >= info.shopPrice;
      const std::string label = "Koupit za " + std::to_string(info.shopPrice);
      if (gui::button(button, label.c_str()) && result == HeroShopResult::None)
      {
        if (affordable)
        {
          state.totalEarnings -= info.shopPrice;
          state.heroes[info.heroKey] = 1;
          result = HeroShopResult::Purchased;
        }
      }
      const std::string note =
        affordable ? "výdělků" : "chybí " + std::to_string(info.shopPrice - state.totalEarnings) + " výdělků";
      gui::drawTextCentered(gui::regularFont(), note.c_str(),
                            {button.x + button.width / 2, button.y + button.height + 14}, gui::REGULAR_FONT_SIZE,
                            affordable ? gui::color::textDim : RED_TEXT);
    }

    rowY += ROW_HEIGHT + ROW_GAP;
  }

  // Výdělky a tlačítko zpět.
  rowY += 10 - ROW_GAP;
  const std::string earnings = "Tvoje celkové výdělky: " + std::to_string(state.totalEarnings);
  const Vector2 earningsSize = MeasureTextEx(gui::boldFont(), earnings.c_str(), gui::BOLD_FONT_SIZE, 0.0f);
  const float earningsX = inner.x + (inner.width - earningsSize.x) / 2 + 12;
  drawCoin({earningsX - 16, rowY + 12}, 10);
  drawShadowText(gui::boldFont(), earnings.c_str(), {earningsX, rowY}, gui::BOLD_FONT_SIZE, GOLD_TEXT);
  rowY += 40;

  if (gui::button({x, rowY, rowWidth, BUTTON_HEIGHT}, "Zpět") && result == HeroShopResult::None)
    result = HeroShopResult::Back;
  return result;
}
