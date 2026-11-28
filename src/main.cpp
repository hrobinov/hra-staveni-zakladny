#include <raylib.h>

#include <string>

#include "game_state.h"
#include "gui.h"
#include "save.h"

namespace
{
const char* const GAME_TITLE = "Stavění základny";
const char* const GAME_VERSION = "verze 0.1.0";

const float MENU_WIDTH = 380.0f;
const float BUTTON_HEIGHT = 44.0f;
const float BUTTON_GAP = 10.0f;
const float INNER_PADDING = 14.0f;
const float SEPARATOR_BLOCK = 24.0f;

enum class MenuAction
{
  None,
  StartGame,
  Upgrades,
  Buildings,
  Heroes,
  Exit,
};

// Výška panelu, do kterého se vejde `contentHeight` obsahu.
float panelHeightFor(float contentHeight)
{
  return contentHeight + 2 * INNER_PADDING + gui::PANEL_TITLE_HEIGHT + gui::PANEL_PADDING + 4;
}

MenuAction drawMainMenu(const std::string& savedAt)
{
  const float screenWidth = static_cast<float>(GetScreenWidth());
  const float screenHeight = static_cast<float>(GetScreenHeight());

  const float contentHeight = 5 * BUTTON_HEIGHT + 3 * BUTTON_GAP + SEPARATOR_BLOCK;
  const float panelHeight = panelHeightFor(contentHeight);
  const float titleHeight = 80.0f;
  const float infoHeight = 20.0f;
  const float totalHeight = titleHeight + 28 + panelHeight + 16 + infoHeight;

  float y = (screenHeight - totalHeight) * 0.5f;
  gui::drawGameTitle(GAME_TITLE, {screenWidth * 0.5f, y + titleHeight * 0.5f}, gui::TITLE_FONT_SIZE);
  y += titleHeight + 28;

  const Rectangle panel = {(screenWidth - MENU_WIDTH) * 0.5f, y, MENU_WIDTH, panelHeight};
  const Rectangle inner = gui::drawPanel(panel, "Hlavní menu");

  const float x = inner.x + INNER_PADDING;
  const float width = inner.width - 2 * INNER_PADDING;
  float buttonY = inner.y + INNER_PADDING;
  MenuAction action = MenuAction::None;

  auto menuButton = [&](const char* label, MenuAction result, gui::ButtonStyle style = gui::ButtonStyle::Normal) {
    if (gui::button({x, buttonY, width, BUTTON_HEIGHT}, label, style))
      action = result;
    buttonY += BUTTON_HEIGHT + BUTTON_GAP;
  };

  menuButton("Začít hru", MenuAction::StartGame);
  menuButton("Dlouhodobá vylepšení", MenuAction::Upgrades);
  menuButton("Budovy", MenuAction::Buildings);
  menuButton("Hrdinové", MenuAction::Heroes);

  // Místo běžné mezery oddělovač mezi menu a tlačítkem Konec.
  buttonY -= BUTTON_GAP;
  gui::drawSeparator(x, buttonY + SEPARATOR_BLOCK * 0.5f - 1, width);
  buttonY += SEPARATOR_BLOCK;
  menuButton("Konec", MenuAction::Exit, gui::ButtonStyle::Danger);

  const std::string info = savedAt.empty() ? "Zatím žádná uložená hra" : "Naposledy uloženo: " + savedAt;
  gui::drawTextCentered(gui::regularFont(), info.c_str(),
                        {screenWidth * 0.5f, panel.y + panel.height + 16 + infoHeight * 0.5f},
                        gui::REGULAR_FONT_SIZE, gui::color::textDim);
  return action;
}

enum class SaveFailedChoice
{
  None,
  Back,
  QuitWithoutSaving,
};

SaveFailedChoice drawSaveFailedDialog()
{
  const float screenWidth = static_cast<float>(GetScreenWidth());
  const float screenHeight = static_cast<float>(GetScreenHeight());
  DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{0, 0, 0, 170});

  const float width = 420.0f;
  const float contentHeight = 2 * 22.0f + 16 + BUTTON_HEIGHT;
  const float height = panelHeightFor(contentHeight);
  const Rectangle panel = {(screenWidth - width) * 0.5f, (screenHeight - height) * 0.5f, width, height};
  const Rectangle inner = gui::drawPanel(panel, "Uložení selhalo");

  const float x = inner.x + INNER_PADDING;
  float y = inner.y + INNER_PADDING;
  DrawTextEx(gui::regularFont(), "Hru se nepodařilo uložit.", {x, y}, gui::REGULAR_FONT_SIZE, 0.0f, gui::color::text);
  y += 22;
  DrawTextEx(gui::regularFont(), "Chceš přesto ukončit hru bez uložení?", {x, y}, gui::REGULAR_FONT_SIZE, 0.0f,
             gui::color::text);
  y += 22 + 16;

  const float buttonWidth = (inner.width - 2 * INNER_PADDING - BUTTON_GAP) * 0.5f;
  SaveFailedChoice choice = SaveFailedChoice::None;
  if (gui::button({x, y, buttonWidth, BUTTON_HEIGHT}, "Zpět"))
    choice = SaveFailedChoice::Back;
  if (gui::button({x + buttonWidth + BUTTON_GAP, y, buttonWidth, BUTTON_HEIGHT}, "Ukončit", gui::ButtonStyle::Danger))
    choice = SaveFailedChoice::QuitWithoutSaving;
  return choice;
}
struct App
{
  GameState state;
  std::string savedAt;
  bool running = true;
  bool saveFailed = false;
};

// Jeden snímek: vykreslí obrazovku a zpracuje kliknutí.
void updateAndDraw(App& app)
{
  gui::beginFrame();
  gui::drawBackground();

  // Když je otevřený dialog, menu se kreslí, ale nereaguje na myš.
  gui::setInputEnabled(!app.saveFailed);
  const MenuAction action = drawMainMenu(app.savedAt);
  gui::setInputEnabled(true);
  if (!app.saveFailed)
  {
    switch (action)
    {
      case MenuAction::StartGame:
      case MenuAction::Upgrades:
      case MenuAction::Buildings:
      case MenuAction::Heroes:
        // Zatím nic nedělají.
        break;
      case MenuAction::Exit:
        if (saveGame(app.state, app.savedAt))
          app.running = false;
        else
          app.saveFailed = true;
        break;
      case MenuAction::None:
        break;
    }
  }
  else
  {
    switch (drawSaveFailedDialog())
    {
      case SaveFailedChoice::Back:
        app.saveFailed = false;
        break;
      case SaveFailedChoice::QuitWithoutSaving:
        app.running = false;
        break;
      case SaveFailedChoice::None:
        break;
    }
  }

  const Vector2 versionSize = MeasureTextEx(gui::regularFont(), GAME_VERSION, gui::REGULAR_FONT_SIZE, 0.0f);
  DrawTextEx(gui::regularFont(), GAME_VERSION,
             {GetScreenWidth() - versionSize.x - 12, GetScreenHeight() - versionSize.y - 8},
             gui::REGULAR_FONT_SIZE, 0.0f, gui::color::textDim);

  gui::endFrame();
}

// Vývojářská pomůcka: vykreslí jeden snímek do obrázku a skončí.
// Funguje i bez viditelného okna.  Použití: hra-staveni-zakladny.exe --screenshot menu.png
void renderScreenshot(App& app, const char* path)
{
  RenderTexture2D target = LoadRenderTexture(GetScreenWidth(), GetScreenHeight());
  BeginTextureMode(target);
  updateAndDraw(app);
  EndTextureMode();

  Image image = LoadImageFromTexture(target.texture);
  ImageFlipVertical(&image);
  ExportImage(image, path);
  UnloadImage(image);
  UnloadRenderTexture(target);
}
} // namespace

int main(int argc, char** argv)
{
  const char* screenshotPath = nullptr;
  for (int i = 1; i + 1 < argc; ++i)
    if (std::string(argv[i]) == "--screenshot")
      screenshotPath = argv[i + 1];

  SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT);
  InitWindow(1280, 720, GAME_TITLE);
  SetWindowMinSize(640, 520);
  SetExitKey(KEY_NULL); // Esc nemá zavírat hru
  SetTargetFPS(60);
  gui::loadFonts();

  App app;
  loadGame(app.state, app.savedAt);

  if (screenshotPath)
  {
    renderScreenshot(app, screenshotPath);
    app.running = false;
  }

  while (app.running)
  {
    // Zavření okna křížkem nebo Alt+F4: taky uložit.
    if (WindowShouldClose())
    {
      saveGame(app.state, app.savedAt);
      break;
    }

    BeginDrawing();
    updateAndDraw(app);
    EndDrawing();
  }

  gui::unloadFonts();
  CloseWindow();
  return 0;
}
