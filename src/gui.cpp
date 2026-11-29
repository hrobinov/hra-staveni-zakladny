#include "gui.h"

#include <filesystem>

namespace gui
{
namespace
{
Font g_titleFont{};
Font g_boldFont{};
Font g_regularFont{};
bool g_fontsLoaded = false;
bool g_hoveringButton = false;
bool g_inputEnabled = true;

// Znaky, které musí font umět: ASCII + česká diakritika.
const char* const FONT_CHARACTERS =
  " !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`"
  "abcdefghijklmnopqrstuvwxyz{|}~"
  "áčďéěíňóřšťúůýžÁČĎÉĚÍŇÓŘŠŤÚŮÝŽ–„“…°·×→";

Font loadFont(const char* path, float size)
{
  if (!std::filesystem::exists(path))
    return GetFontDefault();

  int codepointCount = 0;
  int* codepoints = LoadCodepoints(FONT_CHARACTERS, &codepointCount);
  Font font = LoadFontEx(path, static_cast<int>(size), codepoints, codepointCount);
  UnloadCodepoints(codepoints);

  if (font.texture.id == 0)
    return GetFontDefault();
  SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
  return font;
}

void unloadFont(Font& font)
{
  if (font.texture.id != 0 && font.texture.id != GetFontDefault().texture.id)
    UnloadFont(font);
  font = Font{};
}

// Obdélník se světlou horní/levou a tmavou dolní/pravou hranou.
void drawBevel(Rectangle r, Color light, Color dark, float thickness)
{
  DrawRectangleRec({r.x, r.y, r.width, thickness}, light);
  DrawRectangleRec({r.x, r.y, thickness, r.height}, light);
  DrawRectangleRec({r.x, r.y + r.height - thickness, r.width, thickness}, dark);
  DrawRectangleRec({r.x + r.width - thickness, r.y, thickness, r.height}, dark);
}

struct ButtonColors
{
  Color top;
  Color middle;
  Color bottom;
  Color text;
  bool textShadow;
};

ButtonColors buttonColors(ButtonStyle style, bool hover)
{
  if (style == ButtonStyle::Danger)
  {
    if (hover)
      return {{240, 122, 108, 255}, {221, 90, 75, 255}, {179, 58, 46, 255}, {255, 243, 240, 255}, true};
    return {{221, 90, 75, 255}, {179, 58, 46, 255}, {110, 29, 22, 255}, {255, 243, 240, 255}, true};
  }
  if (hover)
    return {{255, 198, 110, 255}, {242, 163, 58, 255}, {179, 107, 18, 255}, {18, 17, 16, 255}, false};
  return {{181, 179, 175, 255}, {142, 140, 137, 255}, {90, 88, 86, 255}, {18, 17, 16, 255}, false};
}
} // namespace

void loadFonts()
{
  if (g_fontsLoaded)
    return;
  g_titleFont = loadFont("C:/Windows/Fonts/segoeuib.ttf", TITLE_FONT_SIZE);
  g_boldFont = loadFont("C:/Windows/Fonts/segoeuib.ttf", BOLD_FONT_SIZE);
  g_regularFont = loadFont("C:/Windows/Fonts/segoeui.ttf", REGULAR_FONT_SIZE);
  g_fontsLoaded = true;
}

void unloadFonts()
{
  if (!g_fontsLoaded)
    return;
  unloadFont(g_titleFont);
  unloadFont(g_boldFont);
  unloadFont(g_regularFont);
  g_fontsLoaded = false;
}

Font& titleFont() { return g_titleFont; }
Font& boldFont() { return g_boldFont; }
Font& regularFont() { return g_regularFont; }

void drawBackground()
{
  const int width = GetScreenWidth();
  const int height = GetScreenHeight();
  ClearBackground(color::background);

  // Jemné světlo uprostřed.
  const Vector2 center = {width * 0.5f, height * 0.45f};
  const float radius = (width > height ? width : height) * 0.6f;
  DrawCircleGradient(static_cast<int>(center.x), static_cast<int>(center.y), radius,
                     Color{46, 43, 40, 255}, color::background);

  // Mřížka.
  const int cell = 32;
  for (int x = 0; x < width; x += cell)
    DrawRectangle(x, 0, 1, height, color::grid);
  for (int y = 0; y < height; y += cell)
    DrawRectangle(0, y, width, 1, color::grid);
}

void drawTextCentered(const Font& font, const char* text, Vector2 center, float size, Color tint)
{
  const Vector2 measured = MeasureTextEx(font, text, size, 0.0f);
  DrawTextEx(font, text, {center.x - measured.x * 0.5f, center.y - measured.y * 0.5f}, size, 0.0f, tint);
}

void drawGameTitle(const char* text, Vector2 center, float size)
{
  const Font& font = titleFont();
  drawTextCentered(font, text, {center.x, center.y + 8}, size, Color{0, 0, 0, 140});
  drawTextCentered(font, text, {center.x, center.y + 4}, size, Color{61, 37, 8, 255});
  drawTextCentered(font, text, {center.x, center.y + 2}, size, Color{122, 74, 16, 255});
  drawTextCentered(font, text, center, size, color::title);
}

Rectangle drawPanel(Rectangle bounds, const char* title)
{
  // Stín pod panelem.
  for (int i = 1; i <= 8; ++i)
    DrawRectangleRec({bounds.x - i + 4, bounds.y - i + 10, bounds.width + 2 * i - 8, bounds.height + 2 * i - 8},
                     Color{0, 0, 0, static_cast<unsigned char>(28 - i * 3)});

  DrawRectangleRec(bounds, color::edgeDark);
  const Rectangle body = {bounds.x + 2, bounds.y + 2, bounds.width - 4, bounds.height - 4};
  DrawRectangleRec(body, color::panel);
  drawBevel(body, color::edgeLight, Color{44, 43, 42, 255}, 2.0f);

  const Font& font = boldFont();
  const float titleSize = BOLD_FONT_SIZE;
  const Vector2 titlePosition = {body.x + PANEL_PADDING + 2, body.y + (PANEL_TITLE_HEIGHT - titleSize) * 0.5f};
  DrawTextEx(font, title, {titlePosition.x, titlePosition.y + 1}, titleSize, 0.0f, BLACK);
  DrawTextEx(font, title, titlePosition, titleSize, 0.0f, color::title);

  const Rectangle inner = {
    body.x + PANEL_PADDING,
    body.y + PANEL_TITLE_HEIGHT,
    body.width - 2 * PANEL_PADDING,
    body.height - PANEL_TITLE_HEIGHT - PANEL_PADDING,
  };
  DrawRectangleRec(inner, color::edgeDark);
  const Rectangle innerBody = {inner.x + 1, inner.y + 1, inner.width - 2, inner.height - 2};
  DrawRectangleRec(innerBody, color::panelInner);
  drawBevel(innerBody, Color{22, 21, 21, 255}, Color{58, 57, 56, 255}, 2.0f);
  return innerBody;
}

void drawSeparator(float x, float y, float width)
{
  DrawRectangleRec({x, y, width, 2}, color::edgeDark);
  DrawRectangleRec({x, y + 2, width, 1}, Color{255, 255, 255, 20});
}

bool button(Rectangle bounds, const char* label, ButtonStyle style)
{
  const Vector2 mouse = GetMousePosition();
  const bool hover = g_inputEnabled && CheckCollisionPointRec(mouse, bounds);
  const bool pressed = hover && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
  if (hover)
    g_hoveringButton = true;

  // Stín pod tlačítkem; při stisku se tlačítko posune dolů.
  DrawRectangleRec({bounds.x, bounds.y + 2, bounds.width, bounds.height}, Color{0, 0, 0, 128});
  Rectangle r = bounds;
  if (pressed)
    r.y += 2;

  const ButtonColors colors = buttonColors(style, hover);
  DrawRectangleRec(r, color::edgeDark);
  const Rectangle body = {r.x + 2, r.y + 2, r.width - 4, r.height - 4};
  const int half = static_cast<int>(body.height * 0.45f);
  DrawRectangleGradientV(static_cast<int>(body.x), static_cast<int>(body.y), static_cast<int>(body.width), half,
                         colors.top, colors.middle);
  DrawRectangleGradientV(static_cast<int>(body.x), static_cast<int>(body.y) + half, static_cast<int>(body.width),
                         static_cast<int>(body.height) - half, colors.middle, colors.bottom);
  if (pressed)
    DrawRectangleRec(body, Color{0, 0, 0, 30});
  else
    drawBevel(body, Color{255, 255, 255, 110}, Color{0, 0, 0, 90}, 1.0f);

  const Vector2 center = {body.x + body.width * 0.5f, body.y + body.height * 0.5f};
  if (colors.textShadow)
    drawTextCentered(boldFont(), label, {center.x, center.y + 1}, BOLD_FONT_SIZE, BLACK);
  drawTextCentered(boldFont(), label, center, BOLD_FONT_SIZE, colors.text);

  return hover && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

void markHovered()
{
  g_hoveringButton = true;
}

void setInputEnabled(bool enabled)
{
  g_inputEnabled = enabled;
}

void beginFrame()
{
  g_hoveringButton = false;
}

void endFrame()
{
  SetMouseCursor(g_hoveringButton ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
}
} // namespace gui
