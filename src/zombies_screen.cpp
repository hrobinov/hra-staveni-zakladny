#include "zombies_screen.h"

#include <raylib.h>

#include <algorithm>
#include <cstdio>

#include "game.h"
#include "gui.h"

namespace
{
const float PADDING = 14.0f;
const float ROW_HEIGHT = 96.0f;
const float ROW_GAP = 8.0f;
const float BUTTON_HEIGHT = 44.0f;
const float ICON_SIZE = 76.0f;

void drawShadowText(const Font& font, const char* text, Vector2 position, float size, Color color)
{
  DrawTextEx(font, text, {position.x, position.y + 1}, size, 0.0f, BLACK);
  DrawTextEx(font, text, position, size, 0.0f, color);
}

// Zombík zepředu do rámečku.
void drawZombieIcon(Vector2 c, float s, int type)
{
  const bool big = type == game::ZOMBIE_BIG;
  const bool small = type == game::ZOMBIE_SMALL;
  const Color skin = big ? Color{98, 128, 78, 255} : (small ? Color{58, 60, 64, 255} : Color{124, 156, 98, 255});
  const Color skinDark = big ? Color{62, 84, 50, 255} : (small ? Color{36, 36, 40, 255} : Color{80, 104, 64, 255});
  const Color shirt = big ? Color{92, 60, 40, 255} : (small ? Color{22, 22, 26, 255} : Color{84, 66, 96, 255});
  DrawEllipse(static_cast<int>(c.x), static_cast<int>(c.y + 0.4f * s), 0.3f * s, 0.07f * s, Color{0, 0, 0, 80});
  // Ruce natažené dopředu.
  DrawLineEx({c.x - 0.22f * s, c.y + 0.02f * s}, {c.x - 0.36f * s, c.y - 0.08f * s}, 0.09f * s, skinDark);
  DrawLineEx({c.x + 0.22f * s, c.y + 0.02f * s}, {c.x + 0.36f * s, c.y - 0.08f * s}, 0.09f * s, skinDark);
  DrawCircleV({c.x - 0.37f * s, c.y - 0.09f * s}, 0.05f * s, skin);
  DrawCircleV({c.x + 0.37f * s, c.y - 0.09f * s}, 0.05f * s, skin);
  // Tělo s roztrhanou košilí.
  DrawRectangleRounded({c.x - 0.2f * s, c.y - 0.05f * s, 0.4f * s, 0.42f * s}, 0.3f, 6, shirt);
  DrawCircleV({c.x + 0.08f * s, c.y + 0.15f * s}, 0.05f * s, skinDark);
  // Hlava se svítícíma očima (malá svině má černou kápi se špičkou).
  if (small)
  {
    DrawTriangle({c.x, c.y - 0.5f * s}, {c.x - 0.21f * s, c.y - 0.2f * s}, {c.x + 0.21f * s, c.y - 0.2f * s},
                 Color{14, 14, 16, 255});
    DrawCircleV({c.x, c.y - 0.18f * s}, 0.21f * s, Color{14, 14, 16, 255});
    DrawCircleV({c.x, c.y - 0.17f * s}, 0.14f * s, Color{6, 6, 8, 255});
  }
  else
  {
    DrawCircleV({c.x, c.y - 0.2f * s}, 0.19f * s, skinDark);
    DrawCircleV({c.x, c.y - 0.2f * s}, 0.17f * s, skin);
  }
  DrawCircleV({c.x - 0.065f * s, c.y - 0.2f * s}, 0.04f * s, Color{255, 60, 30, 255});
  DrawCircleV({c.x + 0.065f * s, c.y - 0.2f * s}, 0.04f * s, Color{255, 60, 30, 255});
  if (!small)
    DrawLineEx({c.x - 0.06f * s, c.y - 0.12f * s}, {c.x + 0.06f * s, c.y - 0.12f * s}, 2.0f, Color{40, 30, 30, 255});
}

// „0,5“ místo „0.5“.
const char* decimalComma(float value)
{
  static char text[32];
  std::snprintf(text, sizeof(text), "%g", static_cast<double>(value));
  for (char* c = text; *c; ++c)
    if (*c == '.')
      *c = ',';
  return text;
}
} // namespace

bool drawZombiesScreen(const GameState& state)
{
  using namespace game;
  const float screenWidth = static_cast<float>(GetScreenWidth());
  const float screenHeight = static_cast<float>(GetScreenHeight());
  bool back = IsKeyPressed(KEY_ESCAPE);

  int seen = 0;
  for (int i = 0; i < ZOMBIE_TYPE_COUNT; ++i)
    if (isZombieSeen(state, i))
      ++seen;
  const int rows = std::max(seen, 1);
  const float width = std::min(640.0f, screenWidth - 32.0f);
  const float contentHeight = rows * ROW_HEIGHT + (rows - 1) * ROW_GAP + 16 + 24 + BUTTON_HEIGHT;
  const float height = contentHeight + 2 * PADDING + gui::PANEL_TITLE_HEIGHT + gui::PANEL_PADDING + 4;
  const float titleHeight = 80.0f;
  float y = std::max(12.0f, (screenHeight - titleHeight - 20 - height) * 0.5f);
  gui::drawGameTitle("Typy zombíků", {screenWidth * 0.5f, y + titleHeight * 0.5f}, gui::TITLE_FONT_SIZE);
  y += titleHeight + 20;

  const Rectangle panel = {(screenWidth - width) * 0.5f, y, width, height};
  const Rectangle inner = gui::drawPanel(panel, "Zombíci, které jsi viděl");
  const float x = inner.x + PADDING;
  const float rowWidth = inner.width - 2 * PADDING;
  float rowY = inner.y + PADDING;

  if (seen == 0)
  {
    gui::drawTextCentered(gui::boldFont(), "Zatím jsi žádného zombíka neviděl.",
                          {x + rowWidth / 2, rowY + ROW_HEIGHT / 2}, gui::BOLD_FONT_SIZE, gui::color::text);
    rowY += ROW_HEIGHT + ROW_GAP;
  }
  for (int i = 0; i < ZOMBIE_TYPE_COUNT; ++i)
  {
    if (!isZombieSeen(state, i))
      continue;
    const ZombieInfo& info = ZOMBIE_TYPES[i];
    const Rectangle row = {x, rowY, rowWidth, ROW_HEIGHT};
    DrawRectangleRec(row, gui::color::edgeDark);
    DrawRectangleGradientV(static_cast<int>(row.x + 1), static_cast<int>(row.y + 1), static_cast<int>(row.width - 2),
                           static_cast<int>(row.height - 2), Color{62, 61, 60, 255}, Color{44, 43, 43, 255});
    const Rectangle iconBox = {row.x + 10, row.y + (ROW_HEIGHT - ICON_SIZE) / 2, ICON_SIZE, ICON_SIZE};
    DrawRectangleRec(iconBox, gui::color::edgeDark);
    DrawRectangleRec({iconBox.x + 2, iconBox.y + 2, iconBox.width - 4, iconBox.height - 4}, Color{74, 104, 52, 255});
    drawZombieIcon({iconBox.x + iconBox.width / 2, iconBox.y + iconBox.height / 2 + 2},
                   ICON_SIZE * (i == ZOMBIE_BIG ? 1.0f : (i == ZOMBIE_SMALL ? 0.7f : 0.8f)), i);

    const float textX = iconBox.x + ICON_SIZE + 14;
    float textY = row.y + 10;
    drawShadowText(gui::boldFont(), info.name, {textX, textY}, gui::BOLD_FONT_SIZE, gui::color::title);
    textY += 28;
    const int hp = static_cast<int>(info.hp);
    DrawTextEx(gui::regularFont(),
               TextFormat("%d %s  ·  zranění %d  ·  bouchá každé %s s  ·  jde %d,%d políčka/s  ·  za zabití %d výdělků", hp,
                          livesWord(hp), info.damage, decimalComma(info.attackInterval),
                          static_cast<int>(info.speed), static_cast<int>(info.speed * 10.0f + 0.5f) % 10, info.earnings),
               {textX, textY}, gui::REGULAR_FONT_SIZE, 0.0f, Color{255, 190, 170, 255});
    textY += 22;
    DrawTextEx(gui::regularFont(), info.description, {textX, textY}, gui::REGULAR_FONT_SIZE, 0.0f,
               gui::color::textDim);
    rowY += ROW_HEIGHT + ROW_GAP;
  }

  rowY += 16 - ROW_GAP;
  const char* hint = seen < ZOMBIE_TYPE_COUNT ? "Další zombíky uvidíš, až s nimi budeš bojovat."
                                              : "Zatím jsou to všichni zombíci.";
  gui::drawTextCentered(gui::regularFont(), hint, {x + rowWidth / 2, rowY + 8}, gui::REGULAR_FONT_SIZE,
                        gui::color::textDim);
  rowY += 24;
  if (gui::button({x, rowY, rowWidth, BUTTON_HEIGHT}, "Zpět"))
    back = true;
  return back;
}
