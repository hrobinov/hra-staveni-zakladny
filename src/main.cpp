#include <raylib.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>

#include "game.h"
#include "game_state.h"
#include "gui.h"
#include "hero_shop.h"
#include "base_screen.h"
#include "buildings_shop.h"
#include "save.h"

namespace
{
const char* const GAME_TITLE = "Stavění základny";
const char* const GAME_VERSION = "verze 0.5.0";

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
  Base,
  Exit,
};

// Výška panelu, do kterého se vejde `contentHeight` obsahu.
float panelHeightFor(float contentHeight)
{
  return contentHeight + 2 * INNER_PADDING + gui::PANEL_TITLE_HEIGHT + gui::PANEL_PADDING + 4;
}

MenuAction drawMainMenu(const GameState& state, const std::string& savedAt)
{
  const float screenWidth = static_cast<float>(GetScreenWidth());
  const float screenHeight = static_cast<float>(GetScreenHeight());

  const float contentHeight = 6 * BUTTON_HEIGHT + 4 * BUTTON_GAP + SEPARATOR_BLOCK;
  const float panelHeight = panelHeightFor(contentHeight);
  const float titleHeight = 80.0f;
  const float earningsHeight = 26.0f;
  const float infoHeight = 20.0f;
  const float totalHeight = titleHeight + 28 + panelHeight + 16 + earningsHeight + infoHeight;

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
  menuButton("Tvoje základna", MenuAction::Base);

  // Místo běžné mezery oddělovač mezi menu a tlačítkem Konec.
  buttonY -= BUTTON_GAP;
  gui::drawSeparator(x, buttonY + SEPARATOR_BLOCK * 0.5f - 1, width);
  buttonY += SEPARATOR_BLOCK;
  menuButton("Konec", MenuAction::Exit, gui::ButtonStyle::Danger);

  // Celkové výdělky (penízek za každého zabitého zombíka).
  const std::string earnings = "Celkové výdělky: " + std::to_string(state.totalEarnings);
  const float earningsY = panel.y + panel.height + 16 + earningsHeight * 0.5f;
  const Vector2 earningsSize = MeasureTextEx(gui::boldFont(), earnings.c_str(), gui::BOLD_FONT_SIZE, 0.0f);
  const float coinX = screenWidth * 0.5f - earningsSize.x * 0.5f - 6;
  DrawCircleV({coinX, earningsY}, 10, Color{168, 116, 18, 255});
  DrawCircleV({coinX, earningsY}, 8, Color{245, 190, 40, 255});
  gui::drawTextCentered(gui::boldFont(), earnings.c_str(), {screenWidth * 0.5f + 12, earningsY + 1},
                        gui::BOLD_FONT_SIZE, BLACK);
  gui::drawTextCentered(gui::boldFont(), earnings.c_str(), {screenWidth * 0.5f + 12, earningsY},
                        gui::BOLD_FONT_SIZE, Color{255, 228, 130, 255});

  const std::string info = savedAt.empty() ? "Zatím žádná uložená hra" : "Naposledy uloženo: " + savedAt;
  gui::drawTextCentered(gui::regularFont(), info.c_str(),
                        {screenWidth * 0.5f, panel.y + panel.height + 16 + earningsHeight + infoHeight * 0.5f},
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
  std::unique_ptr<game::Game> game; // běžící hra, nebo nullptr v menu
  bool allowSave = true;            // ve vývojářském režimu --screenshot se neukládá
  bool inHeroShop = false;          // otevřený obchod Hrdinové
  bool inBaseScreen = false;        // otevřená obrazovka Tvoje základna
  bool inBuildingsShop = false;     // otevřený obchod Budovy
};

bool saveIfAllowed(App& app)
{
  return app.allowSave && saveGame(app.state, app.savedAt);
}

// Jeden snímek: vykreslí obrazovku a zpracuje kliknutí.
void updateAndDraw(App& app)
{
  gui::beginFrame();

  if (app.game)
  {
    app.game->update(std::min(GetFrameTime(), 0.1f));
    const game::Result result = app.game->draw();
    // Konec hry: výdělky hned uložit.
    if (app.game->consumeSaveRequest())
      saveIfAllowed(app);
    if (result == game::Result::BackToMenu)
    {
      saveIfAllowed(app);
      app.game.reset();
    }
    gui::endFrame();
    return;
  }

  gui::drawBackground();

  if (app.inBuildingsShop)
  {
    switch (drawBuildingsShop(app.state))
    {
      case BuildingsShopResult::Purchased:
        saveIfAllowed(app);  // koupené se hned uloží
        break;
      case BuildingsShopResult::Back:
        app.inBuildingsShop = false;
        break;
      case BuildingsShopResult::None:
        break;
    }
    gui::endFrame();
    return;
  }

  if (app.inBaseScreen)
  {
    switch (drawBaseScreen(app.state))
    {
      case BaseScreenResult::Purchased:
        saveIfAllowed(app);  // koupené políčko se hned uloží
        break;
      case BaseScreenResult::Back:
        app.inBaseScreen = false;
        break;
      case BaseScreenResult::None:
        break;
    }
    gui::endFrame();
    return;
  }

  if (app.inHeroShop)
  {
    switch (drawHeroShop(app.state))
    {
      case HeroShopResult::Purchased:
        saveIfAllowed(app);  // koupený hrdina se hned uloží
        break;
      case HeroShopResult::Back:
        app.inHeroShop = false;
        break;
      case HeroShopResult::None:
        break;
    }
    gui::endFrame();
    return;
  }

  // Když je otevřený dialog, menu se kreslí, ale nereaguje na myš.
  gui::setInputEnabled(!app.saveFailed);
  const MenuAction action = drawMainMenu(app.state, app.savedAt);
  gui::setInputEnabled(true);
  if (!app.saveFailed)
  {
    switch (action)
    {
      case MenuAction::StartGame:
        app.game = std::make_unique<game::Game>(app.state);
        break;
      case MenuAction::Heroes:
        app.inHeroShop = true;
        break;
      case MenuAction::Base:
        app.inBaseScreen = true;
        break;
      case MenuAction::Buildings:
        app.inBuildingsShop = true;
        break;
      case MenuAction::Upgrades:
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
// Funguje i bez viditelného okna. Nic se neukládá.
//
//   hra-staveni-zakladny.exe --screenshot menu.png
//   hra-staveni-zakladny.exe --screenshot hra.png --play 40 [--auto-soldiers] [--auto-merge]
//
// --play N spustí hru a odsimuluje N sekund; --auto-soldiers při tom kupuje
// vojáky na volná políčka, kdykoli je na ně zlato; --auto-merge spojuje
// vojáky stejné úrovně, když jsou všechna políčka plná.
void renderScreenshot(App& app, const char* path)
{
  RenderTexture2D target = LoadRenderTexture(GetScreenWidth(), GetScreenHeight());
  BeginTextureMode(target);
  updateAndDraw(app);
  EndTextureMode();

  Image image = LoadImageFromTexture(target.texture);
  ImageFlipVertical(&image);
  // Poloprůhledné kreslení snižuje alfu v textuře; obrázek má být neprůhledný.
  if (image.format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8)
  {
    Color* pixels = static_cast<Color*>(image.data);
    for (int i = 0; i < image.width * image.height; ++i)
      pixels[i].a = 255;
  }
  ExportImage(image, path);
  UnloadImage(image);
  UnloadRenderTexture(target);
}

void simulateGame(App& app, float seconds, bool autoSoldiers, bool autoMerge, bool autoRockets, bool autoEarners)
{
  if (autoRockets)
    app.state.heroes["raketometnik"] = 1;  // jen v paměti, nic se neukládá
  if (autoEarners)
    app.state.buildings["vydelavarna"] = 1;
  app.game = std::make_unique<game::Game>(app.state);
  const float dt = 1.0f / 60.0f;
  for (float t = 0.0f; t < seconds && !app.game->isGameOver() && !app.game->isVictory(); t += dt)
  {
    if (autoSoldiers || autoRockets || autoEarners)
      for (int y = -1; y <= 1; ++y)
        for (int x = -1; x <= 1; ++x)
        {
          if (autoEarners && app.game->isTileFree({x, y}))
            app.game->tryBuyBuilding(game::BuildingType::Earner, {x, y});
          if (autoRockets && app.game->isTileFree({x, y}))
            app.game->tryBuyUnit(game::UnitType::Rocketeer, {x, y});
          if (autoSoldiers)
            app.game->tryBuyUnit(game::UnitType::Soldier, {x, y});
        }
    if (autoMerge && app.game->getSoldierCount() == 8 &&
        app.game->getGold() >= game::unitInfo(game::UnitType::Soldier).cost)
    {
      bool merged = false;
      for (int a = 0; a < 9 && !merged; ++a)
        for (int b = 0; b < 9 && !merged; ++b)
        {
          const game::Tile from = {a % 3 - 1, a / 3 - 1};
          const game::Tile to = {b % 3 - 1, b / 3 - 1};
          merged = app.game->canMerge(from, to) && app.game->moveSoldier(from, to) == game::MoveResult::Merged;
        }
    }
    app.game->update(dt);
  }
  const game::Game& g = *app.game;
  int levels[4] = {};
  int rockets = 0;
  for (int i = 0; i < 9; ++i)
    if (const game::Soldier* unit = g.soldierAt({i % 3 - 1, i / 3 - 1}))
    {
      if (unit->type == game::UnitType::Rocketeer)
        ++rockets;
      else
        ++levels[unit->level];
    }
  std::printf("SIMULACE: cas=%.1f s, vlna=%d, zabito=%d, zlato=%d, zivoty=%d, vojaci uroven 1/2/3=%d/%d/%d, "
              "raketometnici=%d, budovy=%zu, zombiku=%zu, konec=%s\n",
              g.getTime(), g.getWave(), g.getKills(), g.getGold(), g.getBaseHp(), levels[1], levels[2], levels[3],
              rockets, g.getBuildingCount(), g.getZombieCount(), g.isGameOver() ? "prohra" : (g.isVictory() ? "vyhra" : "ne"));
  std::fflush(stdout);
}
} // namespace

int main(int argc, char** argv)
{
  const char* screenshotPath = nullptr;
  float playSeconds = -1.0f;
  bool autoSoldiers = false;
  bool autoMerge = false;
  bool autoRockets = false;
  bool autoEarners = false;
  bool openShop = false;
  bool openBaseScreen = false;
  bool openBuildingsShop = false;
  int houseLevelForTest = 0;
  int extraTilesForTest = 0;
  for (int i = 1; i < argc; ++i)
  {
    const std::string arg = argv[i];
    if (arg == "--screenshot" && i + 1 < argc)
      screenshotPath = argv[++i];
    else if (arg == "--play" && i + 1 < argc)
      playSeconds = static_cast<float>(std::atof(argv[++i]));
    else if (arg == "--auto-soldiers")
      autoSoldiers = true;
    else if (arg == "--auto-merge")
      autoMerge = true;
    else if (arg == "--auto-rockets")
      autoRockets = true;
    else if (arg == "--auto-earners")
      autoEarners = true;
    else if (arg == "--shop")
      openShop = true;
    else if (arg == "--base")
      openBaseScreen = true;
    else if (arg == "--buildings")
      openBuildingsShop = true;
    else if (arg == "--house-level" && i + 1 < argc)
      houseLevelForTest = std::atoi(argv[++i]);
    else if (arg == "--extra-tiles" && i + 1 < argc)
      extraTilesForTest = std::atoi(argv[++i]);
  }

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
    app.allowSave = false;
    app.inHeroShop = openShop;
    app.inBaseScreen = openBaseScreen;
    app.inBuildingsShop = openBuildingsShop;
    if (houseLevelForTest > 0)
      app.state.upgrades[game::HOUSE_UPGRADE_KEY] = houseLevelForTest;  // jen v paměti
    // Pro test rozšíření: přidá políčka doprava od základny (jen v paměti).
    for (int i = 0; i < extraTilesForTest; ++i)
      app.state.extraTiles[std::to_string(2 + i / 3) + "," + std::to_string(i % 3 - 1)] = 1;
    if (playSeconds >= 0.0f)
      simulateGame(app, playSeconds, autoSoldiers, autoMerge, autoRockets, autoEarners);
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
