#include "start_screens.h"

#include <raylib.h>

#include <algorithm>
#include <cmath>

#include "gui.h"

namespace
{
const float PADDING = 14.0f;
const float BUTTON_HEIGHT = 44.0f;
const float BUTTON_GAP = 10.0f;
const float SEPARATOR_BLOCK = 24.0f;
const float ROW_HEIGHT = 64.0f;
const float ROW_GAP = 8.0f;
const Color GOLD_TEXT = {255, 228, 130, 255};
const Color DANGER = {221, 72, 60, 255};

float panelHeightFor(float contentHeight)
{
  return contentHeight + 2 * PADDING + gui::PANEL_TITLE_HEIGHT + gui::PANEL_PADDING + 4;
}

void drawShadowText(const Font& font, const char* text, Vector2 position, float size, Color color)
{
  DrawTextEx(font, text, {position.x, position.y + 1}, size, 0.0f, BLACK);
  DrawTextEx(font, text, position, size, 0.0f, color);
}

void dimScreen()
{
  DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{0, 0, 0, 170});
}

// Popelnice.
void drawTrash(Vector2 c, float size, Color color)
{
  const float w = size * 0.5f;
  const float h = size * 0.56f;
  DrawRectangleRec({c.x - w * 0.6f, c.y - h * 0.62f, w * 1.2f, size * 0.08f}, color);         // víko
  DrawRectangleRec({c.x - w * 0.18f, c.y - h * 0.62f - size * 0.07f, w * 0.36f, size * 0.07f}, color);  // úchyt
  DrawRectangleRounded({c.x - w * 0.45f, c.y - h * 0.45f, w * 0.9f, h}, 0.2f, 4, color);    // nádoba
  const Color slot = {40, 30, 30, 255};
  for (int i = -1; i <= 1; ++i)
    DrawRectangleRec({c.x + i * w * 0.24f - 1.5f, c.y - h * 0.3f, 3.0f, h * 0.7f}, slot);
}

// Kolik znaků (ne bajtů) má UTF-8 text.
int codepointCount(const std::string& text)
{
  int count = 0;
  for (unsigned char ch : text)
    if ((ch & 0xC0) != 0x80)
      ++count;
  return count;
}

void removeLastCodepoint(std::string& text)
{
  while (!text.empty() && (static_cast<unsigned char>(text.back()) & 0xC0) == 0x80)
    text.pop_back();
  if (!text.empty())
    text.pop_back();
}
} // namespace

StartAction drawStartScreen()
{
  const float screenWidth = static_cast<float>(GetScreenWidth());
  const float screenHeight = static_cast<float>(GetScreenHeight());
  const float width = 380.0f;
  const float contentHeight = 3 * BUTTON_HEIGHT + BUTTON_GAP + SEPARATOR_BLOCK;
  const float panelHeight = panelHeightFor(contentHeight);
  const float titleHeight = 80.0f;
  float y = (screenHeight - titleHeight - 28 - panelHeight) * 0.5f;

  gui::drawGameTitle("Stavění základny", {screenWidth * 0.5f, y + titleHeight * 0.5f}, gui::TITLE_FONT_SIZE);
  y += titleHeight + 28;

  const Rectangle panel = {(screenWidth - width) * 0.5f, y, width, panelHeight};
  const Rectangle inner = gui::drawPanel(panel, "Vítej!");
  const float x = inner.x + PADDING;
  const float buttonWidth = inner.width - 2 * PADDING;
  float buttonY = inner.y + PADDING;

  StartAction action = StartAction::None;
  if (gui::button({x, buttonY, buttonWidth, BUTTON_HEIGHT}, "Vytvořit hru"))
    action = StartAction::NewGame;
  buttonY += BUTTON_HEIGHT + BUTTON_GAP;
  if (gui::button({x, buttonY, buttonWidth, BUTTON_HEIGHT}, "Načíst hru"))
    action = StartAction::LoadGame;
  buttonY += BUTTON_HEIGHT;
  gui::drawSeparator(x, buttonY + SEPARATOR_BLOCK * 0.5f - 1, buttonWidth);
  buttonY += SEPARATOR_BLOCK;
  if (gui::button({x, buttonY, buttonWidth, BUTTON_HEIGHT}, "Konec", gui::ButtonStyle::Danger))
    action = StartAction::Quit;
  return action;
}

NewGameResult drawNewGameScreen(std::string& name)
{
  // Psaní jména.
  for (int ch = GetCharPressed(); ch > 0; ch = GetCharPressed())
    if (ch >= 32 && ch != 127 && codepointCount(name) < MAX_NAME_LENGTH)
    {
      int size = 0;
      const char* utf8 = CodepointToUTF8(ch, &size);
      name.append(utf8, static_cast<size_t>(size));
    }
  if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE))
    removeLastCodepoint(name);

  NewGameResult result = NewGameResult::None;
  if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER))
    result = NewGameResult::Create;
  if (IsKeyPressed(KEY_ESCAPE))
    result = NewGameResult::Back;

  const float screenWidth = static_cast<float>(GetScreenWidth());
  const float screenHeight = static_cast<float>(GetScreenHeight());
  const float width = std::min(520.0f, screenWidth - 32.0f);
  const float contentHeight = 24 + 50 + 26 + BUTTON_HEIGHT;
  const float panelHeight = panelHeightFor(contentHeight);
  const float titleHeight = 80.0f;
  float y = (screenHeight - titleHeight - 28 - panelHeight) * 0.5f;
  gui::drawGameTitle("Nová hra", {screenWidth * 0.5f, y + titleHeight * 0.5f}, gui::TITLE_FONT_SIZE);
  y += titleHeight + 28;

  const Rectangle panel = {(screenWidth - width) * 0.5f, y, width, panelHeight};
  const Rectangle inner = gui::drawPanel(panel, "Vytvořit hru");
  const float x = inner.x + PADDING;
  const float innerWidth = inner.width - 2 * PADDING;
  float rowY = inner.y + PADDING;

  DrawTextEx(gui::regularFont(), "Jak se bude tvoje hra jmenovat?", {x, rowY}, gui::REGULAR_FONT_SIZE, 0.0f,
             gui::color::text);
  rowY += 24;

  // Políčko s textem a blikajícím kurzorem.
  const Rectangle box = {x, rowY, innerWidth, 44};
  DrawRectangleRec(box, gui::color::edgeDark);
  DrawRectangleRec({box.x + 2, box.y + 2, box.width - 4, box.height - 4}, Color{24, 23, 22, 255});
  DrawRectangleLinesEx({box.x + 2, box.y + 2, box.width - 4, box.height - 4}, 2.0f, Color{242, 163, 58, 255});
  const Vector2 textSize = MeasureTextEx(gui::boldFont(), name.c_str(), gui::BOLD_FONT_SIZE, 0.0f);
  const Vector2 textPosition = {box.x + 12, box.y + (box.height - gui::BOLD_FONT_SIZE) * 0.5f};
  if (name.empty())
    DrawTextEx(gui::boldFont(), "Moje základna", textPosition, gui::BOLD_FONT_SIZE, 0.0f, Color{90, 88, 85, 255});
  else
    DrawTextEx(gui::boldFont(), name.c_str(), textPosition, gui::BOLD_FONT_SIZE, 0.0f, gui::color::text);
  if (std::fmod(GetTime(), 1.0) < 0.55)
    DrawRectangleRec({textPosition.x + (name.empty() ? 0.0f : textSize.x) + 2, box.y + 10, 2, box.height - 20},
                     gui::color::text);
  rowY += 50;

  const char* counter = TextFormat("%d / %d znaků", codepointCount(name), MAX_NAME_LENGTH);
  DrawTextEx(gui::regularFont(), counter, {x, rowY}, gui::REGULAR_FONT_SIZE, 0.0f, gui::color::textDim);
  rowY += 26;

  const float buttonWidth = (innerWidth - BUTTON_GAP) * 0.5f;
  if (gui::button({x, rowY, buttonWidth, BUTTON_HEIGHT}, "Zpět") && result == NewGameResult::None)
    result = NewGameResult::Back;
  if (gui::button({x + buttonWidth + BUTTON_GAP, rowY, buttonWidth, BUTTON_HEIGHT}, "Vytvořit") &&
      result == NewGameResult::None)
    result = NewGameResult::Create;
  return result;
}

LoadAction drawLoadScreen(const std::vector<SaveSlot>& slots, LoadScreenState& ui)
{
  const float screenWidth = static_cast<float>(GetScreenWidth());
  const float screenHeight = static_cast<float>(GetScreenHeight());
  LoadAction action = LoadAction::None;
  if (ui.inputEnabled && IsKeyPressed(KEY_ESCAPE))
    action = LoadAction::Back;

  const float titleHeight = 70.0f;
  float y = 14.0f;
  gui::drawGameTitle("Načíst hru", {screenWidth * 0.5f, y + titleHeight * 0.5f}, gui::TITLE_FONT_SIZE * 0.8f);
  y += titleHeight + 8;

  const float width = std::min(660.0f, screenWidth - 32.0f);
  const float height = screenHeight - y - 16.0f;
  const Rectangle panel = {(screenWidth - width) * 0.5f, y, width, height};
  const Rectangle inner = gui::drawPanel(panel, "Uložené hry");
  const float x = inner.x + PADDING;
  const float innerWidth = inner.width - 2 * PADDING;
  const Rectangle list = {x, inner.y + PADDING, innerWidth, inner.height - 2 * PADDING - BUTTON_HEIGHT - 12};

  if (slots.empty())
  {
    gui::drawTextCentered(gui::boldFont(), "Zatím tu žádná uložená hra není.",
                          {list.x + list.width / 2, list.y + list.height / 2 - 14}, gui::BOLD_FONT_SIZE,
                          gui::color::text);
    gui::drawTextCentered(gui::regularFont(), "Vytvoř si novou na úvodní obrazovce.",
                          {list.x + list.width / 2, list.y + list.height / 2 + 14}, gui::REGULAR_FONT_SIZE,
                          gui::color::textDim);
  }
  else
  {
    // Kolečkem se seznam posouvá.
    const float contentHeight = slots.size() * (ROW_HEIGHT + ROW_GAP) - ROW_GAP;
    const float maxScroll = std::max(0.0f, contentHeight - list.height);
    if (ui.inputEnabled && CheckCollisionPointRec(GetMousePosition(), list))
      ui.scroll -= GetMouseWheelMove() * 40.0f;
    ui.scroll = std::clamp(ui.scroll, 0.0f, maxScroll);

    BeginScissorMode(static_cast<int>(list.x), static_cast<int>(list.y), static_cast<int>(list.width),
                     static_cast<int>(list.height));
    const Vector2 mouse = GetMousePosition();
    const bool mouseInList = CheckCollisionPointRec(mouse, list);
    for (size_t i = 0; i < slots.size(); ++i)
    {
      const SaveSlot& slot = slots[i];
      const Rectangle row = {list.x, list.y + i * (ROW_HEIGHT + ROW_GAP) - ui.scroll, list.width, ROW_HEIGHT};
      if (row.y + row.height < list.y || row.y > list.y + list.height)
        continue;
      const Rectangle trash = {row.x + row.width - ROW_HEIGHT + 6, row.y + 6, ROW_HEIGHT - 12, ROW_HEIGHT - 12};
      const bool overTrash = ui.inputEnabled && mouseInList && CheckCollisionPointRec(mouse, trash);
      const bool overRow = ui.inputEnabled && mouseInList && !overTrash && CheckCollisionPointRec(mouse, row);

      DrawRectangleRec(row, gui::color::edgeDark);
      DrawRectangleGradientV(static_cast<int>(row.x + 2), static_cast<int>(row.y + 2), static_cast<int>(row.width - 4),
                             static_cast<int>(row.height - 4),
                             overRow ? Color{120, 84, 34, 255} : Color{66, 65, 64, 255},
                             overRow ? Color{70, 48, 18, 255} : Color{44, 43, 43, 255});
      drawShadowText(gui::boldFont(), slot.name.c_str(), {row.x + 14, row.y + 9}, gui::BOLD_FONT_SIZE,
                     i == 0 ? GOLD_TEXT : gui::color::text);
      const std::string played = formatUnixTime(slot.lastPlayed);
      const char* info = TextFormat("Naposledy hráno: %s  ·  výdělky %lld", played.empty() ? "-" : played.c_str(),
                                    static_cast<long long>(slot.totalEarnings));
      DrawTextEx(gui::regularFont(), info, {row.x + 14, row.y + 38}, gui::REGULAR_FONT_SIZE, 0.0f,
                 gui::color::textDim);

      // Popelnice vpravo.
      DrawRectangleRec(trash, gui::color::edgeDark);
      DrawRectangleRec({trash.x + 2, trash.y + 2, trash.width - 4, trash.height - 4},
                       overTrash ? Color{150, 50, 40, 255} : Color{70, 40, 36, 255});
      drawTrash({trash.x + trash.width / 2, trash.y + trash.height / 2 + 2}, trash.height * 0.8f,
                overTrash ? Color{255, 220, 210, 255} : Color{220, 170, 160, 255});

      if (overRow || overTrash)
        gui::markHovered();
      if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && action == LoadAction::None)
      {
        if (overTrash)
        {
          action = LoadAction::Delete;
          ui.index = static_cast<int>(i);
        }
        else if (overRow)
        {
          action = LoadAction::Load;
          ui.index = static_cast<int>(i);
        }
      }
    }
    EndScissorMode();
  }

  gui::setInputEnabled(ui.inputEnabled);
  if (gui::button({x, inner.y + inner.height - PADDING - BUTTON_HEIGHT, innerWidth, BUTTON_HEIGHT}, "Zpět") &&
      action == LoadAction::None)
    action = LoadAction::Back;
  gui::setInputEnabled(true);
  return action;
}

ConfirmResult drawConfirmDelete(const std::string& name)
{
  dimScreen();
  ConfirmResult result = ConfirmResult::None;
  if (IsKeyPressed(KEY_ESCAPE))
    result = ConfirmResult::No;

  const float screenWidth = static_cast<float>(GetScreenWidth());
  const float screenHeight = static_cast<float>(GetScreenHeight());
  const float width = std::min(480.0f, screenWidth - 32.0f);
  const float contentHeight = 2 * 24.0f + 16 + BUTTON_HEIGHT;
  const float height = panelHeightFor(contentHeight);
  const Rectangle panel = {(screenWidth - width) * 0.5f, (screenHeight - height) * 0.5f, width, height};
  const Rectangle inner = gui::drawPanel(panel, "Smazat hru");
  const float x = inner.x + PADDING;
  float y = inner.y + PADDING;
  const std::string question = "Opravdu chceš smazat hru „" + name + "“?";
  drawShadowText(gui::boldFont(), question.c_str(), {x, y}, gui::BOLD_FONT_SIZE, gui::color::text);
  y += 24;
  DrawTextEx(gui::regularFont(), "Nedá se to vrátit.", {x, y + 2}, gui::REGULAR_FONT_SIZE, 0.0f,
             Color{255, 160, 150, 255});
  y += 24 + 16;

  const float buttonWidth = (inner.width - 2 * PADDING - BUTTON_GAP) * 0.5f;
  if (gui::button({x, y, buttonWidth, BUTTON_HEIGHT}, "Ne") && result == ConfirmResult::None)
    result = ConfirmResult::No;
  if (gui::button({x + buttonWidth + BUTTON_GAP, y, buttonWidth, BUTTON_HEIGHT}, "Ano, smazat",
                  gui::ButtonStyle::Danger) &&
      result == ConfirmResult::None)
    result = ConfirmResult::Yes;
  return result;
}
