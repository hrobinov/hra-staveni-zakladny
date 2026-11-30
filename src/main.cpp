#include <raylib.h>
#include <rlgl.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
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
#include "upgrades_screen.h"
#include "save.h"
#include "start_screens.h"
#include "waves_screen.h"
#include "zombies_screen.h"

namespace
{
const char* const GAME_TITLE = "Stavění základny";
const char* const GAME_VERSION = "verze 0.11.0";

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
  Waves,
  Zombies,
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

  const float contentHeight = 8 * BUTTON_HEIGHT + 6 * BUTTON_GAP + SEPARATOR_BLOCK;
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
  menuButton("Vlny", MenuAction::Waves);
  menuButton("Typy zombíků", MenuAction::Zombies);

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
  bool inUpgradesScreen = false;    // otevřená Dlouhodobá vylepšení
  bool inWavesScreen = false;       // otevřená obrazovka Vlny
  bool inZombiesScreen = false;     // otevřená obrazovka Typy zombíků

  // Psaní po stisku F3 (tajné heslo).
  bool consoleOpen = false;
  std::string consoleText;
  std::string toastText;            // krátká zpráva nahoře (např. „+1000 zlaťáků“)
  float toastTime = 0.0f;
};

// Tajné heslo se v kódu neukládá čitelně, jen jeho otisk (FNV-1a), protože
// kód je na GitHubu veřejný.
const uint64_t SECRET_HASH = 0xbe568c334eb9860aull;
const int SECRET_REWARD = 1000;
const int CONSOLE_MAX_LENGTH = 30;

uint64_t hashText(const std::string& text)
{
  uint64_t hash = 0xcbf29ce484222325ull;
  for (unsigned char ch : text)
  {
    hash ^= ch;
    hash *= 0x100000001b3ull;
  }
  return hash;
}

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
  app.inHeroShop = app.inBaseScreen = app.inBuildingsShop = app.inWavesScreen = app.inZombiesScreen =
    app.inUpgradesScreen = false;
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

// Heslo zadané po F3. Špatný text neudělá nic.
void runConsoleCommand(App& app, const std::string& text)
{
  if (hashText(text) != SECRET_HASH)
    return;
  if (app.game)
  {
    app.game->addGold(SECRET_REWARD);
    app.toastText = "+" + std::to_string(SECRET_REWARD) + " zlaťáků!";
  }
  else if (app.screen == AppScreen::Menu)
  {
    app.state.totalEarnings += SECRET_REWARD;
    saveIfAllowed(app);
    app.toastText = "+" + std::to_string(SECRET_REWARD) + " výdělků!";
  }
  else
    return;  // na úvodní obrazovce není kam peníze dát
  app.toastTime = 2.5f;
}

void updateConsole(App& app)
{
  // Při zadávání jména nové hry se F3 nepoužívá (písmena patří do jména).
  if (app.screen != AppScreen::NewGame && IsKeyPressed(KEY_F3))
  {
    app.consoleOpen = !app.consoleOpen;
    app.consoleText.clear();
  }
  if (!app.consoleOpen)
    return;

  for (int ch = GetCharPressed(); ch > 0; ch = GetCharPressed())
    if (ch >= 32 && ch != 127 && static_cast<int>(app.consoleText.size()) < CONSOLE_MAX_LENGTH * 4)
    {
      int size = 0;
      const char* utf8 = CodepointToUTF8(ch, &size);
      app.consoleText.append(utf8, static_cast<size_t>(size));
    }
  if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE))
  {
    while (!app.consoleText.empty() && (static_cast<unsigned char>(app.consoleText.back()) & 0xC0) == 0x80)
      app.consoleText.pop_back();
    if (!app.consoleText.empty())
      app.consoleText.pop_back();
  }
  if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER))
  {
    runConsoleCommand(app, app.consoleText);
    app.consoleOpen = false;
    app.consoleText.clear();
  }
  else if (IsKeyPressed(KEY_ESCAPE))
  {
    app.consoleOpen = false;
    app.consoleText.clear();
  }
}

void drawConsoleAndToast(App& app)
{
  const float screenWidth = static_cast<float>(GetScreenWidth());
  if (app.consoleOpen)
  {
    const float width = std::min(460.0f, screenWidth - 32.0f);
    const Rectangle box = {(screenWidth - width) / 2, 16, width, 48};
    DrawRectangleRec({box.x + 4, box.y + 5, box.width, box.height}, Color{0, 0, 0, 120});
    DrawRectangleRec(box, gui::color::edgeDark);
    DrawRectangleRec({box.x + 2, box.y + 2, box.width - 4, box.height - 4}, Color{24, 23, 22, 245});
    DrawRectangleLinesEx({box.x + 2, box.y + 2, box.width - 4, box.height - 4}, 2.0f, Color{242, 163, 58, 255});
    const Vector2 labelSize = MeasureTextEx(gui::regularFont(), "F3 >", gui::REGULAR_FONT_SIZE, 0.0f);
    DrawTextEx(gui::regularFont(), "F3 >", {box.x + 12, box.y + (box.height - labelSize.y) / 2},
               gui::REGULAR_FONT_SIZE, 0.0f, gui::color::textDim);
    const float textX = box.x + 20 + labelSize.x;
    const float textY = box.y + (box.height - gui::BOLD_FONT_SIZE) / 2;
    DrawTextEx(gui::boldFont(), app.consoleText.c_str(), {textX, textY}, gui::BOLD_FONT_SIZE, 0.0f, gui::color::text);
    const Vector2 textSize = MeasureTextEx(gui::boldFont(), app.consoleText.c_str(), gui::BOLD_FONT_SIZE, 0.0f);
    if (std::fmod(GetTime(), 1.0) < 0.55)
      DrawRectangleRec({textX + textSize.x + 2, box.y + 12, 2, box.height - 24}, gui::color::text);
  }

  if (app.toastTime > 0.0f)
  {
    app.toastTime -= GetFrameTime();
    const float alpha = std::clamp(app.toastTime, 0.0f, 1.0f);
    const float size = 40.0f;
    const Vector2 center = {screenWidth / 2, 110};
    gui::drawTextCentered(gui::titleFont(), app.toastText.c_str(), {center.x + 2, center.y + 3}, size,
                          Fade(BLACK, alpha));
    gui::drawTextCentered(gui::titleFont(), app.toastText.c_str(), center, size, Fade(Color{255, 228, 130, 255}, alpha));
  }
}

void updateAndDrawScreens(App& app);

// Jeden snímek: vykreslí obrazovku a zpracuje kliknutí.
void updateAndDraw(App& app)
{
  updateConsole(app);
  if (app.game)
    app.game->setKeyboardBlocked(app.consoleOpen);
  updateAndDrawScreens(app);
  drawConsoleAndToast(app);
}

void updateAndDrawScreens(App& app)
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

  if (app.inZombiesScreen)
  {
    if (drawZombiesScreen(app.state))
      app.inZombiesScreen = false;
    drawVersion();
    gui::endFrame();
    return;
  }

  if (app.inWavesScreen)
  {
    if (drawWavesScreen(app.state))
      app.inWavesScreen = false;
    drawVersion();
    gui::endFrame();
    return;
  }

  if (app.inUpgradesScreen)
  {
    switch (drawUpgradesScreen(app.state))
    {
      case UpgradesScreenResult::Purchased:
        saveIfAllowed(app);  // koupené se hned uloží
        break;
      case UpgradesScreenResult::Back:
        app.inUpgradesScreen = false;
        break;
      case UpgradesScreenResult::None:
        break;
    }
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
      case MenuAction::Waves:
        app.inWavesScreen = true;
        break;
      case MenuAction::Zombies:
        app.inZombiesScreen = true;
        break;
      case MenuAction::Buildings:
        app.inBuildingsShop = true;
        break;
      case MenuAction::Upgrades:
        app.inUpgradesScreen = true;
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
bool godModeForTest = false;
bool fastForTest = false;
bool unitGalleryForTest = false;  // --unit-gallery: místo hry obrázek všech hrdinů     // --fast: odemkne a zapne rychlost 2×
int slotMenuForTest = -1;     // --slot-menu N: nabídka pravého tlačítka (0–2 hrdina, 10+ budova)  // --god: domeček v simulaci nejde zničit (zkouška rychlosti)

void renderScreenshot(App& app, const char* path)
{
  RenderTexture2D target = LoadRenderTexture(GetScreenWidth(), GetScreenHeight());
  // Vykreslí se 3×, změří se poslední (první snímek bývá pomalejší kvůli přípravě).
  double drawStart = 0.0;
  for (int pass = 0; pass < 3; ++pass)
  {
    drawStart = GetTime();
    BeginTextureMode(target);
    updateAndDraw(app);
    EndTextureMode();
    rlDrawRenderBatchActive();
  }
  if (app.game)
  {
    std::printf("SNIMEK: vykresleni %.1f ms, zombiku %zu\n", (GetTime() - drawStart) * 1000.0,
                app.game->getZombieCount());
    std::fflush(stdout);
  }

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

// Vývojářský obrázek všech hrdinů ve všech úrovních (--unit-gallery cesta.png).
void renderUnitGallery(const char* path)
{
  RenderTexture2D target = LoadRenderTexture(GetScreenWidth(), GetScreenHeight());
  BeginTextureMode(target);
  ClearBackground(Color{74, 104, 52, 255});
  const float size = 170.0f;
  for (int type = 0; type < game::UNIT_TYPE_COUNT; ++type)
    for (int level = 1; level <= game::unitInfo(static_cast<game::UnitType>(type)).maxLevel; ++level)
    {
      game::Soldier unit;
      unit.type = static_cast<game::UnitType>(type);
      unit.level = level;
      unit.aimAngle = -PI / 4;
      const Vector2 center = {200.0f + (level - 1) * 400.0f, 120.0f + type * 220.0f};
      game::drawUnit(center, size, unit, 1.0f);
      const char* label = TextFormat("%s %d", game::unitInfo(unit.type).name, level);
      DrawTextEx(gui::boldFont(), label, {center.x - 60, center.y + 80}, gui::BOLD_FONT_SIZE, 0.0f, WHITE);
    }
  EndTextureMode();
  Image image = LoadImageFromTexture(target.texture);
  ImageFlipVertical(&image);
  ExportImage(image, path);
  UnloadImage(image);
  UnloadRenderTexture(target);
}

void simulateGame(App& app, float seconds, bool autoSoldiers, bool autoMerge, bool autoRockets, bool autoEarners,
                  bool autoSnipers, bool autoLongEarners)
{
  if (autoRockets)
    app.state.heroes["raketometnik"] = 1;  // jen v paměti, nic se neukládá
  if (autoSnipers)
    app.state.heroes["sniper"] = 1;
  if (autoEarners)
    app.state.buildings["vydelavarna"] = 1;
  if (autoLongEarners)
    app.state.buildings["dlouha_vydelavarna"] = 1;
  const int64_t earningsBefore = app.state.totalEarnings;
  app.game = std::make_unique<game::Game>(app.state);
  app.game->setInvincibleForTest(godModeForTest);
  if (fastForTest)
  {
    app.state.upgrades[game::SPEED_UPGRADE_KEY] = 1;  // jen v paměti
    app.game->toggleFast();
  }
  double slowestUpdate = 0.0;
  size_t mostZombies = 0;
  const float dt = 1.0f / 60.0f;
  for (float t = 0.0f; t < seconds && !app.game->isGameOver() && !app.game->isVictory(); t += dt)
  {
    if (autoSoldiers || autoRockets || autoEarners || autoSnipers || autoLongEarners)
      for (int y = -1; y <= 1; ++y)
        for (int x = -1; x <= 1; ++x)
        {
          if (autoLongEarners && app.game->isTileFree({x, y}))
            app.game->tryBuyBuilding(game::BuildingType::LongEarner, {x, y});
          if (autoEarners && app.game->isTileFree({x, y}))
            app.game->tryBuyBuilding(game::BuildingType::Earner, {x, y});
          if (autoSnipers && app.game->isTileFree({x, y}))
            app.game->tryBuyUnit(game::UnitType::Sniper, {x, y});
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
    const double updateStart = GetTime();
    app.game->update(dt);
    slowestUpdate = std::max(slowestUpdate, GetTime() - updateStart);
    mostZombies = std::max(mostZombies, app.game->getZombieCount());
  }
  std::printf("RYCHLOST: nejpomalejsi krok simulace %.2f ms, nejvic zombiku najednou %zu\n", slowestUpdate * 1000.0,
              mostZombies);
  const game::Game& g = *app.game;
  int levels[4] = {};
  int rockets = 0;
  for (int i = 0; i < 9; ++i)
    if (const game::Soldier* unit = g.soldierAt({i % 3 - 1, i / 3 - 1}))
    {
      if (unit->type != game::UnitType::Soldier)
        ++rockets;
      else
        ++levels[unit->level];
    }
  std::printf("SIMULACE: cas=%.1f s, vlna=%d, zabito=%d, zlato=%d, zivoty=%d, vojaci uroven 1/2/3=%d/%d/%d, "
              "ostatni hrdinove=%d, budovy=%zu, zombiku=%zu, dohrane vlny=%lld, konec=%s\n",
              g.getTime(), g.getWave(), g.getKills(), g.getGold(), g.getBaseHp(), levels[1], levels[2], levels[3],
              rockets, g.getBuildingCount(), g.getZombieCount(), static_cast<long long>(app.state.wavesCompleted), g.isGameOver() ? "prohra" : (g.isVictory() ? "vyhra" : "ne"));
  std::printf("VYDELKY: +%lld (celkem %lld)\n", static_cast<long long>(app.state.totalEarnings - earningsBefore),
              static_cast<long long>(app.state.totalEarnings));
  std::fflush(stdout);
}
// Vývojářský test ukládání (spouštět s HRA_SAVES_DIR = testovací složka):
// vytvoří dvě hry, jednu otevře, jednu smaže a vypíše, co v seznamu zbylo.
// Vývojářský test jednotek (nic neukládá): spojování raketometníků a dlouhodobá vydělávárna.
int runUnitSelfTest()
{
  GameState state;
  state.heroes["raketometnik"] = 1;
  state.buildings["dlouha_vydelavarna"] = 1;
  game::Game g(state);
  g.addGold(1000);
  auto show = [&](game::Tile tile, const char* what) {
    const game::Soldier* s = g.soldierAt(tile);
    if (!s)
    {
      std::printf("%s: nic\n", what);
      return;
    }
    std::printf("%s: uroven %d, zivoty %d/%d, zraneni %g, strili za %g s, prodej %d\n", what, s->level, s->hp,
                game::unitMaxHp(s->type, s->level), static_cast<double>(game::unitDamage(s->type, s->level)),
                static_cast<double>(game::unitAttackInterval(s->type, s->level)), g.sellPriceAt(tile));
  };
  const game::UnitType rocket = game::UnitType::Rocketeer;
  g.tryBuyUnit(rocket, {-1, -1});
  g.tryBuyUnit(rocket, {0, -1});
  show({-1, -1}, "1. uroven");
  std::printf("spojeni 1+1: %d\n", static_cast<int>(g.moveSoldier({-1, -1}, {0, -1})));
  show({0, -1}, "po spojeni 1+1");
  g.tryBuyUnit(rocket, {1, -1});
  g.tryBuyUnit(rocket, {1, -1});  // postavení na 1. úroveň = rovnou 2. úroveň
  show({1, -1}, "postaveny na sebe");
  std::printf("spojeni 2+2: %d\n", static_cast<int>(g.moveSoldier({0, -1}, {1, -1})));
  show({1, -1}, "po spojeni 2+2");
  g.tryBuyUnit(rocket, {-1, 1});
  g.tryBuyUnit(rocket, {-1, 1});
  g.tryBuyUnit(rocket, {0, 1});
  g.tryBuyUnit(rocket, {0, 1});
  g.moveSoldier({-1, 1}, {0, 1});
  std::printf("spojeni 3+3 (nema jit): %d\n", static_cast<int>(g.canMerge({1, -1}, {0, 1})));

  // Cílení: voják s nejbližším a s nejnebezpečnějším; blíž je základní, dál velký zombík.
  for (int mode = 0; mode < 2; ++mode)
  {
    GameState targetState;
    game::Game tg(targetState);
    tg.tryBuyUnit(game::UnitType::Soldier, {0, -1});
    tg.setSoldierTarget({0, -1}, mode == 0 ? game::TargetMode::Nearest : game::TargetMode::Dangerous);
    const int near = tg.spawnZombieForTest(game::ZOMBIE_BASIC, {0.0f, -2.6f});
    const int far = tg.spawnZombieForTest(game::ZOMBIE_BIG, {0.0f, -4.2f});
    for (int i = 0; i < 60 * 4; ++i)
      tg.update(1.0f / 60.0f);
    std::printf("cil %s: zakladni %g/5, velky %g/20\n", mode == 0 ? "nejblizsi" : "nejnebezpecnejsi",
                static_cast<double>(tg.zombieHpForTest(near)), static_cast<double>(tg.zombieHpForTest(far)));
  }

  // Stavění rovnou 2. úrovně (vylepšení za 1000 v obchodě Hrdinové).
  {
    GameState s4;
    s4.heroes["raketometnik"] = 1;
    s4.upgrades[game::heroBuildL2Key(game::UnitType::Soldier)] = 1;
    s4.upgrades[game::heroBuildL2Key(game::UnitType::Rocketeer)] = 1;
    game::Game g4(s4);
    g4.addGold(200);
    int before4 = g4.getGold();
    g4.tryBuyUnit(game::UnitType::Soldier, {-1, -1});
    const game::Soldier* a = g4.soldierAt({-1, -1});
    std::printf("vojak rovnou 2: stal %d, uroven %d, zivoty %d\n", before4 - g4.getGold(), a ? a->level : 0,
                a ? a->hp : 0);
    before4 = g4.getGold();
    g4.tryBuyUnit(game::UnitType::Soldier, {-1, -1});
    std::printf("2 na 2: stal %d, uroven %d\n", before4 - g4.getGold(), a ? g4.soldierAt({-1, -1})->level : 0);
    before4 = g4.getGold();
    g4.tryBuyUnit(game::UnitType::Rocketeer, {1, -1});
    const game::Soldier* r = g4.soldierAt({1, -1});
    std::printf("raketometnik rovnou 2: stal %d, uroven %d, zivoty %d\n", before4 - g4.getGold(), r ? r->level : 0,
                r ? r->hp : 0);
    g4.setHeroBuildLevel(game::UnitType::Soldier, 1);
    g4.tryBuyUnit(game::UnitType::Soldier, {0, -1});
    std::printf("zpet na 1: uroven %d; 1 na 2 nejde: %d\n", g4.soldierAt({0, -1})->level,
                static_cast<int>(g4.canBuy(game::UnitType::Soldier, {1, -1})));
    GameState s5;
    game::Game g5(s5);
    g5.setHeroBuildLevel(game::UnitType::Soldier, 2);
    std::printf("bez vylepseni stavi uroven %d\n", g5.getHeroBuildLevel(game::UnitType::Soldier));
  }

  // Lepší vydělávárna (2. úroveň), kamenný domeček a rychlost 2×.
  {
    GameState s2;
    s2.buildings["vydelavarna"] = 2;
    s2.upgrades[game::HOUSE_UPGRADE_KEY] = 3;
    s2.upgrades[game::SPEED_UPGRADE_KEY] = 1;
    game::Game g2(s2);
    g2.addGold(100);
    const int startGold = g2.getGold();
    std::printf("domecek 3. uroven: zivoty %d, stavi se vydelavarna %d. urovne\n", g2.getBaseHp(),
                g2.getBuildLevel(game::BuildingType::Earner));
    g2.tryBuyBuilding(game::BuildingType::Earner, {1, 0});
    const int afterBuy = g2.getGold();
    for (int i = 0; i < 60 * 5 + 3; ++i)
      g2.update(1.0f / 60.0f);
    std::printf("vydelavarna 2: zlato %d -> %d (koupe) -> %d za 5 s (domek +3, vydelavarna +2), prodej %d\n", startGold,
                afterBuy, g2.getGold(), g2.sellPriceAt({1, 0}));
    const float t0 = g2.getTime();
    g2.toggleFast();
    for (int i = 0; i < 60; ++i)
      g2.update(1.0f / 60.0f);
    std::printf("rychlost 2x: za 1 s skutecneho casu ubehlo %.2f s hry\n", static_cast<double>(g2.getTime() - t0));
    GameState s3;
    game::Game g3(s3);
    g3.toggleFast();
    std::printf("bez vylepseni jde zrychlit: %d\n", g3.isFast());
  }

  const int64_t before = state.totalEarnings;
  const int goldBefore = g.getGold();
  std::printf("dlouhodoba vydelavarna koupena: %d\n", g.tryBuyBuilding(game::BuildingType::LongEarner, {1, 1}));
  const int goldAfterBuy = g.getGold();
  for (int i = 0; i < 60 * 9 + 6; ++i)  // 9,1 s (ještě před první vlnou)
    g.update(1.0f / 60.0f);
  std::printf("za 9,1 s: vydelky +%lld, zlato %d -> %d (koupe) -> %d, prodej %d\n",
              static_cast<long long>(state.totalEarnings - before), goldBefore, goldAfterBuy, g.getGold(),
              g.sellPriceAt({1, 1}));
  std::fflush(stdout);
  return 0;
}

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
  bool autoSnipers = false;
  bool autoLongEarners = false;
  int sellTest = 0;  // --sell: otevře prodej prvního hrdiny, --sell-now: rovnou prodá
  bool openShop = false;
  bool openBaseScreen = false;
  bool openBuildingsShop = false;
  bool openUpgrades = false;
  int startGoldLevelForTest = -1;
  int wavesDoneForTest = -1;
  int zombiesScreenForTest = -1;  // --zombies 0/1: obrazovka Typy zombíků (viděl / neviděl)
  const char* typeText = nullptr;     // --type: jako by se po F3 napsalo a dalo Enter
  const char* consoleText = nullptr;  // --console: otevřené psaní s textem
  std::string openScreen;  // --start / --new-game / --load-list
  int houseLevelForTest = 0;
  int extraTilesForTest = 0;
  for (int i = 1; i < argc; ++i)
    if (std::string(argv[i]) == "--selftest-units")
      return runUnitSelfTest();
    else if (std::string(argv[i]) == "--selftest-saves")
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
    else if (arg == "--auto-snipers")
      autoSnipers = true;
    else if (arg == "--auto-long-earners")
      autoLongEarners = true;
    else if (arg == "--god")
      godModeForTest = true;
    else if (arg == "--fast")
      fastForTest = true;
    else if (arg == "--unit-gallery")
      unitGalleryForTest = true;
    else if (arg == "--slot-menu" && i + 1 < argc)
      slotMenuForTest = std::atoi(argv[++i]);
    else if (arg == "--sell")
      sellTest = 1;
    else if (arg == "--sell-now")
      sellTest = 2;
    else if (arg == "--shop")
      openShop = true;
    else if (arg == "--base")
      openBaseScreen = true;
    else if (arg == "--buildings")
      openBuildingsShop = true;
    else if (arg == "--upgrades")
      openUpgrades = true;
    else if (arg == "--start-gold" && i + 1 < argc)
      startGoldLevelForTest = std::atoi(argv[++i]);
    else if (arg == "--type" && i + 1 < argc)
      typeText = argv[++i];
    else if (arg == "--console" && i + 1 < argc)
      consoleText = argv[++i];
    else if (arg == "--zombies" && i + 1 < argc)
      zombiesScreenForTest = std::atoi(argv[++i]);
    else if (arg == "--waves" && i + 1 < argc)
      wavesDoneForTest = std::atoi(argv[++i]);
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
    app.inUpgradesScreen = openUpgrades;
    if (startGoldLevelForTest >= 0)
      app.state.upgrades[game::START_GOLD_UPGRADE_KEY] = startGoldLevelForTest;  // jen v paměti
    if (zombiesScreenForTest >= 0)
    {
      app.inZombiesScreen = true;
      for (int k = 0; k < zombiesScreenForTest && k < game::ZOMBIE_TYPE_COUNT; ++k)
        app.state.zombiesSeen[game::ZOMBIE_TYPES[k].key] = 1;  // jen v paměti
    }
    if (wavesDoneForTest >= 0)
    {
      app.inWavesScreen = true;
      app.state.wavesCompleted = wavesDoneForTest;  // jen v paměti
    }
    if (houseLevelForTest > 0)
      app.state.upgrades[game::HOUSE_UPGRADE_KEY] = houseLevelForTest;  // jen v paměti
    // Pro test rozšíření: přidá políčka doprava od základny (jen v paměti).
    for (int i = 0; i < extraTilesForTest; ++i)
      app.state.extraTiles[std::to_string(2 + i / 3) + "," + std::to_string(i % 3 - 1)] = 1;
    if (playSeconds >= 0.0f)
      simulateGame(app, playSeconds, autoSoldiers, autoMerge, autoRockets, autoEarners, autoSnipers, autoLongEarners);
    if (fastForTest)
      app.state.upgrades[game::SPEED_UPGRADE_KEY] = 1;  // jen v paměti
    if (slotMenuForTest >= 0 && app.game)
      app.game->openSlotMenu(slotMenuForTest < 10 ? slotMenuForTest : -1,
                             slotMenuForTest >= 10 ? slotMenuForTest - 10 : -1);
    if (sellTest > 0 && app.game)
      for (int i = 0; i < 9; ++i)
      {
        const game::Tile tile = {i % 3 - 1, i / 3 - 1};
        const int price = app.game->sellPriceAt(tile);
        if (price < 0)
          continue;
        const int goldBefore = app.game->getGold();
        const size_t units = app.game->getSoldierCount() + app.game->getBuildingCount();
        if (sellTest == 1)
          app.game->openSellDialog(tile);
        else
          app.game->sellAt(tile);
        std::printf("PRODEJ: policko %d,%d cena=%d, zlato %d -> %d, hrdinu+budov %zu -> %zu\n", tile.x, tile.y, price,
                    goldBefore, app.game->getGold(), units,
                    app.game->getSoldierCount() + app.game->getBuildingCount());
        std::fflush(stdout);
        break;
      }
    if (typeText)
    {
      runConsoleCommand(app, typeText);
      std::printf("PSANI: \"%s\" -> zlato=%d, vydelky=%lld\n", typeText, app.game ? app.game->getGold() : -1,
                  static_cast<long long>(app.state.totalEarnings));
      std::fflush(stdout);
    }
    if (consoleText)
    {
      app.consoleOpen = true;
      app.consoleText = consoleText;
    }
    if (unitGalleryForTest)
      renderUnitGallery(screenshotPath);
    else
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
