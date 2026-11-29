#pragma once

#include <raylib.h>

// Jednoduché GUI v tmavém industriálním stylu: zkosené kovové panely,
// robustní tlačítka a oranžové zvýraznění.

namespace gui
{
namespace color
{
inline constexpr Color background = {27, 26, 25, 255};
inline constexpr Color grid = {255, 255, 255, 7};
inline constexpr Color panel = {64, 63, 62, 255};
inline constexpr Color panelInner = {49, 48, 48, 255};
inline constexpr Color edgeLight = {106, 104, 102, 255};
inline constexpr Color edgeDark = {20, 19, 18, 255};
inline constexpr Color text = {236, 235, 232, 255};
inline constexpr Color textDim = {168, 165, 160, 255};
inline constexpr Color title = {255, 230, 192, 255};
} // namespace color

enum class ButtonStyle
{
  Normal,
  Danger,
};

void loadFonts();
void unloadFonts();

// Fonty se načítají přímo ve velikosti, ve které se kreslí, aby byly ostré.
inline constexpr float TITLE_FONT_SIZE = 72.0f;
inline constexpr float BOLD_FONT_SIZE = 22.0f;
inline constexpr float REGULAR_FONT_SIZE = 16.0f;

Font& titleFont();
Font& boldFont();
Font& regularFont();

void drawBackground();
void drawTextCentered(const Font& font, const char* text, Vector2 center, float size, Color tint);
void drawGameTitle(const char* text, Vector2 center, float size);

// Výška záhlaví panelu.
inline constexpr float PANEL_TITLE_HEIGHT = 36.0f;
inline constexpr float PANEL_PADDING = 10.0f;

// Vykreslí panel se záhlavím a vrátí obdélník vnitřní (tmavší) plochy.
Rectangle drawPanel(Rectangle bounds, const char* title);

void drawSeparator(float x, float y, float width);

// Vrací true, když bylo tlačítko kliknuto.
bool button(Rectangle bounds, const char* label, ButtonStyle style = ButtonStyle::Normal);

// Vlastní klikací prvek: ukáže kurzor ručičky jako u tlačítka.
void markHovered();

// Vypne reakci tlačítek na myš (např. pod otevřeným dialogem).
void setInputEnabled(bool enabled);

// Na začátku snímku vynuluje stav kurzoru, na konci ho nastaví.
void beginFrame();
void endFrame();
} // namespace gui
