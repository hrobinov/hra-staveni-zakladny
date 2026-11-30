#include "waves_screen.h"

#include <raylib.h>

#include <algorithm>
#include <string>

#include "game.h"
#include "gui.h"

namespace
{
const float PADDING = 14.0f;
const float MAX_ROW_HEIGHT = 52.0f;
const float MIN_ROW_HEIGHT = 30.0f;
const float BUTTON_HEIGHT = 44.0f;
const Color GOLD_TEXT = {255, 228, 130, 255};
const Color ZOMBIE_TEXT = {255, 170, 150, 255};

// „20 s“, „1 min“, „1 min 30 s“.
std::string formatDuration(float seconds)
{
  const int total = static_cast<int>(seconds);
  const int minutes = total / 60;
  const int rest = total % 60;
  if (minutes == 0)
    return std::to_string(rest) + " s";
  if (rest == 0)
    return std::to_string(minutes) + " min";
  return std::to_string(minutes) + " min " + std::to_string(rest) + " s";
}

void drawShadowText(const Font& font, const char* text, Vector2 position, float size, Color color)
{
  DrawTextEx(font, text, {position.x, position.y + 1}, size, 0.0f, BLACK);
  DrawTextEx(font, text, position, size, 0.0f, color);
}

// Malá zelená hlava zombíka.
void drawZombieHead(Vector2 c, float r)
{
  DrawCircleV(c, r, Color{80, 104, 64, 255});
  DrawCircleV(c, r * 0.88f, Color{124, 156, 98, 255});
  DrawCircleV({c.x - r * 0.35f, c.y - r * 0.1f}, r * 0.18f, Color{255, 70, 40, 255});
  DrawCircleV({c.x + r * 0.35f, c.y - r * 0.1f}, r * 0.18f, Color{255, 70, 40, 255});
}
} // namespace

bool drawWavesScreen(const GameState& state)
{
  using namespace game;
  const float screenWidth = static_cast<float>(GetScreenWidth());
  const float screenHeight = static_cast<float>(GetScreenHeight());
  bool back = IsKeyPressed(KEY_ESCAPE);

  const int done = static_cast<int>(std::clamp<int64_t>(state.wavesCompleted, 0, WAVE_COUNT));
  const int rows = std::max(done, 1);
  const float width = std::min(760.0f, screenWidth - 32.0f);
  // Řádky se zmenší, aby se všech 10 vln vešlo na obrazovku.
  const float fixedHeight = 16 + 24 + BUTTON_HEIGHT + 2 * PADDING + gui::PANEL_TITLE_HEIGHT + gui::PANEL_PADDING + 4 +
                            80.0f + 20 + 24;
  const float ROW_GAP = rows > 6 ? 4.0f : 8.0f;
  const float ROW_HEIGHT =
    std::clamp((screenHeight - fixedHeight) / rows - ROW_GAP, MIN_ROW_HEIGHT, MAX_ROW_HEIGHT);
  const float contentHeight = rows * ROW_HEIGHT + (rows - 1) * ROW_GAP + 16 + 24 + BUTTON_HEIGHT;
  const float height = contentHeight + 2 * PADDING + gui::PANEL_TITLE_HEIGHT + gui::PANEL_PADDING + 4;
  const float titleHeight = 80.0f;
  float y = std::max(12.0f, (screenHeight - titleHeight - 20 - height) * 0.5f);
  gui::drawGameTitle("Vlny", {screenWidth * 0.5f, y + titleHeight * 0.5f}, gui::TITLE_FONT_SIZE);
  y += titleHeight + 20;

  const Rectangle panel = {(screenWidth - width) * 0.5f, y, width, height};
  const Rectangle inner = gui::drawPanel(panel, "Dohrané vlny");
  const float x = inner.x + PADDING;
  const float rowWidth = inner.width - 2 * PADDING;
  float rowY = inner.y + PADDING;

  if (done == 0)
  {
    gui::drawTextCentered(gui::boldFont(), "Zatím jsi nedohrál žádnou vlnu.",
                          {x + rowWidth / 2, rowY + ROW_HEIGHT / 2}, gui::BOLD_FONT_SIZE, gui::color::text);
    rowY += ROW_HEIGHT + ROW_GAP;
  }
  for (int i = 0; i < done; ++i)
  {
    const WaveInfo& wave = WAVES[i];
    const Rectangle row = {x, rowY, rowWidth, ROW_HEIGHT};
    DrawRectangleRec(row, gui::color::edgeDark);
    DrawRectangleGradientV(static_cast<int>(row.x + 1), static_cast<int>(row.y + 1), static_cast<int>(row.width - 2),
                           static_cast<int>(row.height - 2), Color{62, 61, 60, 255}, Color{44, 43, 43, 255});
    const float textY = row.y + (ROW_HEIGHT - gui::BOLD_FONT_SIZE) / 2;
    drawShadowText(gui::boldFont(), TextFormat("%d. vlna", i + 1), {row.x + 14, textY}, gui::BOLD_FONT_SIZE,
                   GOLD_TEXT);
    const std::string duration = "trvá " + formatDuration(wave.duration);
    drawShadowText(gui::boldFont(), duration.c_str(), {row.x + 130, textY}, gui::BOLD_FONT_SIZE, gui::color::text);
    char zombies[128];
    describeWave(wave, zombies, sizeof(zombies));
    const Vector2 zombiesSize = MeasureTextEx(gui::boldFont(), zombies, gui::BOLD_FONT_SIZE, 0.0f);
    drawShadowText(gui::boldFont(), zombies, {row.x + row.width - zombiesSize.x - 14, textY}, gui::BOLD_FONT_SIZE,
                   ZOMBIE_TEXT);
    drawZombieHead({row.x + row.width - zombiesSize.x - 32, row.y + ROW_HEIGHT / 2}, 11);
    rowY += ROW_HEIGHT + ROW_GAP;
  }

  rowY += 16 - ROW_GAP;
  const char* hint = done < WAVE_COUNT ? TextFormat("Další vlny uvidíš, až je dohraješ (celkem %d).", WAVE_COUNT)
                                       : "Dohrál jsi všechny vlny!";
  gui::drawTextCentered(gui::regularFont(), hint, {x + rowWidth / 2, rowY + 8}, gui::REGULAR_FONT_SIZE,
                        gui::color::textDim);
  rowY += 24;
  if (gui::button({x, rowY, rowWidth, BUTTON_HEIGHT}, "Zpět"))
    back = true;
  return back;
}
