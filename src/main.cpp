#include <raylib.h>

#include <algorithm>
#include <chrono>
#include <thread>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <filesystem>
#include <string>
#include <vector>

#include "game.h"
#include "game_state.h"
#include "gui.h"
#include "hero_shop.h"
#include "base_screen.h"
#include "buildings_shop.h"
#include "save.h"
#include "start_screens.h"

namespace
{
const char* const GAME_TITLE = "Stavění základny";
const char* const GAME_VERSION = "verze 0.6.0";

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
  const std::string panelTitle = "Hra: " + (state.name.empty() ? std::string("bez jména") : state.name);
  const Rectangle inner = gui::drawPanel(panel, panelTitle.c_str());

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
  DrawTextEx(gui::regularFont(), "Chceš přesto odejít bez uložení?", {x, y}, gui::REGULAR_FONT_SIZE, 0.0f,
             gui::color::text);
  y += 22 + 16;

  const float buttonWidth = (inner.width - 2 * INNER_PADDING - BUTTON_GAP) * 0.5f;
  SaveFailedChoice choice = SaveFailedChoice::None;
  if (gui::button({x, y, buttonWidth, BUTTON_HEIGHT}, "Zpět"))
    choice = SaveFailedChoice::Back;
  if (gui::button({x + buttonWidth + BUTTON_GAP, y, buttonWidth, BUTTON_HEIGHT}, "Odejít", gui::ButtonStyle::Danger))
    choice = SaveFailedChoice::QuitWithoutSaving;
  return choice;
}
enum class AppScreen
{
  Start,    // Vytvořit hru / Načíst hru / Konec
  NewGame,  // zadání jména
  Load,     // seznam uložených her
  Menu,     // hlavní menu otevřené hry (a obchody, hra…)
};

struct App
{
  AppScreen screen = AppScreen::Start;
  std::filesystem::path savePath;   // soubor otevřené hry (prázdné = žádná otevřená)
  std::string newGameName;
  std::vector<SaveSlot> slots;      // seznam v Načíst hru
  LoadScreenState loadUi;
  int confirmDelete = -1;           // index hry, u které se ptáme na smazání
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
  if (!app.allowSave || app.savePath.empty())
    return false;
  app.state.lastPlayed = currentUnixTime();
  return saveGame(app.savePath, app.state, app.savedAt);
}

void openSlot(App& app, const std::filesystem::path& path)
{
  GameState loaded;
  std::string savedAt;
  if (!loadGame(path, loaded, savedAt))
    return;
  app.state = std::move(loaded);
  app.savedAt = savedAt;
  app.savePath = path;
  saveIfAllowed(app);  // posune hru v seznamu nahoru
  app.screen = AppScreen::Menu;
}

void createSlot(App& app, std::string name)
{
  app.savePath = newSavePath();
  if (name.empty())
    name = app.savePath.stem().string() == "hra-1" ? "Moje základna" : "Hra " + app.savePath.stem().string().substr(4);
  app.state = GameState{};
  app.state.name = name;
  app.savedAt.clear();
  saveIfAllowed(app);
  app.screen = AppScreen::Menu;
}

// Zavře otevřenou hru a vrátí se na úvodní obrazovku.
void closeSlot(App& app)
{
  app.game.reset();
  app.inHeroShop = app.inBaseScreen = app.inBuildingsShop = false;
  app.saveFailed = false;
  app.savePath.clear();
  app.state = GameState{};
  app.savedAt.clear();
  app.screen = AppScreen::Start;
}

void refreshSlots(App& app)
{
  app.slots = listSaves();
  app.loadUi = {};
}

void drawVersion()
{
  const Vector2 versionSize = MeasureTextEx(gui::regularFont(), GAME_VERSION, gui::REGULAR_FONT_SIZE, 0.0f);
  DrawTextEx(gui::regularFont(), GAME_VERSION,
             {GetScreenWidth() - versionSize.x - 12, GetScreenHeight() - versionSize.y - 8}, gui::REGULAR_FONT_SIZE,
             0.0f, gui::color::textDim);
}

// Úvodní obrazovky před hlavním menu. Vrací true, když se nějaká kreslila.
bool updateStartScreens(App& app)
{
  switch (app.screen)
  {
    case AppScreen::Start:
      switch (drawStartScreen())
      {
        case StartAction::NewGame:
          app.newGameName.clear();
          app.screen = AppScreen::NewGame;
          break;
        case StartAction::LoadGame:
          refreshSlots(app);
          app.screen = AppScreen::Load;
          break;
        case StartAction::Quit:
          app.running = false;
          break;
        case StartAction::None:
          break;
      }
      return true;

    case AppScreen::NewGame:
      switch (drawNewGameScreen(app.newGameName))
      {
        case NewGameResult::Create:
          createSlot(app, app.newGameName);
          break;
        case NewGameResult::Back:
          app.screen = AppScreen::Start;
          break;
        case NewGameResult::None:
          break;
      }
      return true;

    case AppScreen::Load:
    {
      app.loadUi.inputEnabled = app.confirmDelete < 0;
      const LoadAction action = drawLoadScreen(app.slots, app.loadUi);
      if (app.confirmDelete >= 0)
      {
        switch (drawConfirmDelete(app.slots[app.confirmDelete].name))
        {
          case ConfirmResult::Yes:
            deleteSave(app.slots[app.confirmDelete].path);
            app.confirmDelete = -1;
            refreshSlots(app);
            break;
          case ConfirmResult::No:
            app.confirmDelete = -1;
            break;
          case ConfirmResult::None:
            break;
        }
        return true;
      }
      switch (action)
      {
        case LoadAction::Load:
          openSlot(app, app.slots[app.loadUi.index].path);
          break;
        case LoadAction::Delete:
          app.confirmDelete = app.loadUi.index;
          break;
        case LoadAction::Back:
          app.screen = AppScreen::Start;
          break;
        case LoadAction::None:
          break;
      }
      return true;
    }

    case AppScreen::Menu:
      return false;
  }
  return false;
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

  if (updateStartScreens(app))
  {
    drawVersion();
    gui::endFrame();
    return;
  }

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
        // Uložit a zpátky na úvodní obrazovku (Vytvořit hru / Načíst hru / Konec).
        if (!app.allowSave || saveIfAllowed(app))
          closeSlot(app);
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
        closeSlot(app);
        break;
      case SaveFailedChoice::None:
        break;
    }
  }

  drawVersion();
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
// Vývojářský test ukládání (spouštět s HRA_SAVES_DIR = testovací složka):
// vytvoří dvě hry, jednu otevře, jednu smaže a vypíše, co v seznamu zbylo.
int runSaveSelfTest()
{
  App app;
  auto printSlots = [](const char* label) {
    std::printf("%s:", label);
    for (const SaveSlot& slot : listSaves())
      std::printf(" [%s | výdělky %lld | %s]", slot.name.c_str(), static_cast<long long>(slot.totalEarnings),
                  slot.path.filename().string().c_str());
    std::printf("\n");
  };

  createSlot(app, "První hra");
  app.state.totalEarnings = 42;
  saveIfAllowed(app);
  closeSlot(app);
  std::this_thread::sleep_for(std::chrono::milliseconds(1100));
  createSlot(app, "Druhá hra s dlouhým");
  closeSlot(app);
  printSlots("po vytvoření (nejnovější nahoře)");

  std::this_thread::sleep_for(std::chrono::milliseconds(1100));
  refreshSlots(app);
  openSlot(app, app.slots.back().path);  // otevře starší hru, ta má skočit nahoru
  std::printf("otevřená: %s, výdělky %lld\n", app.state.name.c_str(), static_cast<long long>(app.state.totalEarnings));
  closeSlot(app);
  printSlots("po otevření první hry");

  refreshSlots(app);
  deleteSave(app.slots.back().path);
  printSlots("po smazání spodní hry");
  std::fflush(stdout);
  return 0;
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
  std::string openScreen;  // --start / --new-game / --load-list
  int houseLevelForTest = 0;
  int extraTilesForTest = 0;
  for (int i = 1; i < argc; ++i)
    if (std::string(argv[i]) == "--selftest-saves")
      return runSaveSelfTest();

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
    else if (arg == "--start" || arg == "--new-game" || arg == "--load-list" || arg == "--confirm-delete")
      openScreen = arg;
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

  if (screenshotPath)
  {
    // Vývojářský snímek: hlavní menu nové (neuložené) hry, nebo zvolená úvodní obrazovka.
    app.allowSave = false;
    app.state.name = "Test";
    app.screen = AppScreen::Menu;
    if (openScreen == "--start")
      app.screen = AppScreen::Start;
    else if (openScreen == "--new-game")
    {
      app.screen = AppScreen::NewGame;
      app.newGameName = "Moje první hra";
    }
    else if (openScreen == "--load-list" || openScreen == "--confirm-delete")
    {
      refreshSlots(app);
      app.screen = AppScreen::Load;
      if (openScreen == "--confirm-delete" && !app.slots.empty())
        app.confirmDelete = 0;
    }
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
    // Zavření okna křížkem nebo Alt+F4: otevřenou hru taky uložit.
    if (WindowShouldClose())
    {
      saveIfAllowed(app);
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
