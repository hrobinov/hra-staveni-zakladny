// Kreslení hry a ovládání myší. Simulace je v game.cpp.

#include "game.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "gui.h"

namespace game
{
namespace
{
const float CONTENT_PADDING = 14.0f;
const float LINE_HEIGHT = 28.0f;
const float BUTTON_HEIGHT = 44.0f;
const float BUTTON_GAP = 10.0f;

const Color GRASS_DARK = {66, 102, 47, 255};
const Color GRASS_LIGHT = {80, 120, 56, 255};
const Color GRASS_BLADE = {52, 84, 37, 255};
const Color GRASS_BLADE_LIGHT = {98, 140, 66, 255};
const Color PLOT = {98, 76, 49, 255};
const Color PLOT_EDGE = {60, 45, 28, 255};
const Color PAD = {126, 99, 66, 255};
const Color PAD_LIGHT = {150, 120, 82, 255};
const Color PAD_DARK = {86, 66, 42, 255};
const Color WOOD = {139, 90, 43, 255};
const Color WOOD_LIGHT = {166, 113, 60, 255};
const Color WOOD_DARK = {101, 63, 29, 255};
const Color WOOD_OUTLINE = {52, 32, 15, 255};
const Color LOG_END = {196, 150, 96, 255};
const Color ROOF = {112, 48, 30, 255};
const Color ROOF_DARK = {80, 33, 20, 255};
const Color ROOF_LIGHT = {150, 72, 44, 255};
const Color STONE = {116, 110, 104, 255};
const Color STONE_DARK = {70, 66, 62, 255};
const Color COIN_GOLD = {245, 190, 40, 255};
const Color COIN_DARK = {168, 116, 18, 255};
const Color COIN_LIGHT = {255, 228, 130, 255};
const Color HEART = {214, 52, 52, 255};
const Color HEART_EMPTY = {70, 40, 40, 255};
const Color SKIN = {232, 190, 150, 255};
const Color ACCENT = {242, 163, 58, 255};
const Color DANGER = {221, 72, 60, 255};
const Color MERGE = {120, 220, 90, 255};

struct SoldierLook
{
  Color uniform;
  Color uniformDark;
  Color helmet;
  Color helmetLight;
};

SoldierLook unitLook(UnitType type, int level)
{
  if (type == UnitType::Rocketeer)
  {
    if (level >= 3)  // černá uniforma a zlatá helma
      return {{38, 36, 34, 255}, {12, 12, 12, 255}, {204, 160, 46, 255}, {255, 228, 130, 255}};
    if (level == 2)  // stříbrný
      return {{168, 172, 180, 255}, {92, 96, 106, 255}, {150, 156, 166, 255}, {232, 236, 242, 255}};
    return {{150, 102, 52, 255}, {84, 54, 24, 255}, {98, 86, 52, 255}, {156, 140, 96, 255}};
  }
  if (type == UnitType::Sniper)  // maskovací šedozelená s kapucí
    return {{92, 100, 74, 255}, {46, 52, 36, 255}, {70, 78, 56, 255}, {120, 130, 98, 255}};
  if (level >= 3)
    return {{128, 46, 46, 255}, {70, 22, 22, 255}, {44, 44, 48, 255}, {120, 120, 130, 255}};
  if (level == 2)
    return {{62, 92, 132, 255}, {34, 52, 78, 255}, {44, 66, 98, 255}, {98, 130, 170, 255}};
  return {{88, 114, 54, 255}, {44, 58, 26, 255}, {66, 88, 40, 255}, {112, 140, 74, 255}};
}

// Text na střed, zmenšený, aby se vešel do šířky.
void drawFittedCentered(const Font& font, const char* text, Vector2 center, float size, float maxWidth, Color color)
{
  const Vector2 measured = MeasureTextEx(font, text, size, 0.0f);
  if (measured.x > maxWidth)
    size *= maxWidth / measured.x;
  gui::drawTextCentered(font, text, center, size, color);
}

const Color ZOMBIE_SKINS[] = {{124, 156, 98, 255}, {142, 160, 108, 255}, {106, 140, 104, 255}};
const Color ZOMBIE_SHIRTS[] = {{84, 66, 96, 255}, {98, 76, 58, 255}, {58, 76, 98, 255}};

unsigned hashTile(int x, int y)
{
  unsigned h = static_cast<unsigned>(x) * 73856093u ^ static_cast<unsigned>(y) * 19349663u;
  h ^= h >> 13;
  h *= 0x5bd1e995u;
  h ^= h >> 15;
  return h;
}

Color lerpColor(Color a, Color b, float f)
{
  return {static_cast<unsigned char>(a.r + (b.r - a.r) * f), static_cast<unsigned char>(a.g + (b.g - a.g) * f),
          static_cast<unsigned char>(a.b + (b.b - a.b) * f), static_cast<unsigned char>(a.a + (b.a - a.a) * f)};
}

Vector2 add(Vector2 a, Vector2 b, float scale = 1.0f)
{
  return {a.x + b.x * scale, a.y + b.y * scale};
}

float panelHeightFor(float contentHeight)
{
  return contentHeight + 2 * CONTENT_PADDING + gui::PANEL_TITLE_HEIGHT + gui::PANEL_PADDING + 4;
}

void drawCoin(Vector2 center, float radius, float alpha = 1.0f)
{
  DrawCircleV({center.x, center.y + radius * 0.15f}, radius, Fade(Color{90, 60, 10, 255}, alpha));
  DrawCircleV(center, radius, Fade(COIN_DARK, alpha));
  DrawCircleV(center, radius * 0.8f, Fade(COIN_GOLD, alpha));
  DrawCircleV({center.x - radius * 0.28f, center.y - radius * 0.28f}, radius * 0.28f, Fade(COIN_LIGHT, alpha));
}

// Fialová mince = dlouhodobý výdělek.
const Color EARN_LIGHT = {214, 190, 255, 255};
void drawEarningsCoin(Vector2 center, float radius, float alpha = 1.0f)
{
  DrawCircleV({center.x, center.y + radius * 0.15f}, radius, Fade(Color{44, 22, 80, 255}, alpha));
  DrawCircleV(center, radius, Fade(Color{98, 58, 168, 255}, alpha));
  DrawCircleV(center, radius * 0.8f, Fade(Color{156, 112, 238, 255}, alpha));
  DrawCircleV({center.x - radius * 0.28f, center.y - radius * 0.28f}, radius * 0.28f, Fade(EARN_LIGHT, alpha));
}

void drawTargetIcon(Vector2 c, float r, TargetMode mode, float alpha = 1.0f)
{
  if (mode == TargetMode::Nearest)
  {
    DrawCircleV(c, r, Fade(Color{30, 30, 34, 230}, alpha));
    DrawRing(c, r * 0.55f, r * 0.78f, 0.0f, 360.0f, 20, Fade(Color{230, 230, 230, 255}, alpha));
    DrawLineEx({c.x - r * 0.95f, c.y}, {c.x - r * 0.35f, c.y}, std::max(1.5f, r * 0.16f), Fade(WHITE, alpha));
    DrawLineEx({c.x + r * 0.35f, c.y}, {c.x + r * 0.95f, c.y}, std::max(1.5f, r * 0.16f), Fade(WHITE, alpha));
    DrawLineEx({c.x, c.y - r * 0.95f}, {c.x, c.y - r * 0.35f}, std::max(1.5f, r * 0.16f), Fade(WHITE, alpha));
    DrawLineEx({c.x, c.y + r * 0.35f}, {c.x, c.y + r * 0.95f}, std::max(1.5f, r * 0.16f), Fade(WHITE, alpha));
    DrawCircleV(c, r * 0.16f, Fade(WHITE, alpha));
  }
  else
  {
    DrawCircleV(c, r, Fade(Color{40, 8, 8, 230}, alpha));
    DrawCircleV(c, r * 0.82f, Fade(Color{210, 40, 32, 255}, alpha));
    DrawLineEx({c.x, c.y - r * 0.5f}, {c.x, c.y + r * 0.12f}, std::max(2.0f, r * 0.24f), Fade(WHITE, alpha));
    DrawCircleV({c.x, c.y + r * 0.42f}, std::max(1.2f, r * 0.13f), Fade(WHITE, alpha));
  }
}

const char* targetName(TargetMode mode)
{
  return mode == TargetMode::Nearest ? "Nejbližší" : "Nejnebezpečnější";
}

void drawHeart(Vector2 center, float size, Color color)
{
  const float r = size * 0.28f;
  DrawCircleV({center.x - r, center.y - r * 0.4f}, r, color);
  DrawCircleV({center.x + r, center.y - r * 0.4f}, r, color);
  DrawTriangle({center.x - 2 * r, center.y - r * 0.1f}, {center.x, center.y + size * 0.5f},
               {center.x + 2 * r, center.y - r * 0.1f}, color);
  DrawCircleV({center.x - r * 1.2f, center.y - r * 0.7f}, r * 0.35f, Fade(WHITE, color.r > 150 ? 0.45f : 0.0f));
}

void drawLabel(const char* text, Vector2 position, Color color = gui::color::text, const Font* font = nullptr,
               float size = gui::BOLD_FONT_SIZE)
{
  const Font& f = font ? *font : gui::boldFont();
  DrawTextEx(f, text, {position.x, position.y + 1}, size, 0.0f, BLACK);
  DrawTextEx(f, text, position, size, 0.0f, color);
}

void formatTime(char* buffer, size_t size, float seconds)
{
  const int total = static_cast<int>(seconds);
  std::snprintf(buffer, size, "%d:%02d", total / 60, total % 60);
}

void dimScreen()
{
  DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{0, 0, 0, 160});
}

void drawPadlock(Vector2 center, float size, Color color)
{
  DrawRing({center.x, center.y - size * 0.1f}, size * 0.2f, size * 0.29f, 180.0f, 360.0f, 16, color);
  DrawRectangleRounded({center.x - size * 0.34f, center.y - size * 0.1f, size * 0.68f, size * 0.5f}, 0.25f, 6,
                       color);
  DrawCircleV({center.x, center.y + size * 0.1f}, size * 0.07f, Color{30, 30, 30, 255});
}

// Bublina u myši.
void drawBubble(const char* text, Color border, bool withCoin, Color textColor = gui::color::text)
{
  const Vector2 mouse = GetMousePosition();
  const Vector2 size = MeasureTextEx(gui::boldFont(), text, gui::BOLD_FONT_SIZE, 0.0f);
  const float iconWidth = withCoin ? 24.0f : 0.0f;
  Rectangle bubble = {mouse.x + 18, mouse.y + 14, size.x + 20 + iconWidth, size.y + 10};
  bubble.x = std::min(bubble.x, GetScreenWidth() - bubble.width - 4);
  bubble.y = std::min(bubble.y, GetScreenHeight() - bubble.height - 4);
  DrawRectangleRec({bubble.x + 3, bubble.y + 3, bubble.width, bubble.height}, Color{0, 0, 0, 90});
  DrawRectangleRec(bubble, Color{40, 39, 38, 240});
  DrawRectangleLinesEx(bubble, 2.0f, border);
  if (withCoin)
    drawCoin({bubble.x + 18, bubble.y + bubble.height / 2}, 9);
  drawLabel(text, {bubble.x + 10 + iconWidth, bubble.y + 5}, textColor);
}

const float HERO_BAR_PADDING = 10.0f;
const float HERO_SLOT_GAP = 10.0f;

float heroSlotSize()
{
  return std::clamp(GetScreenHeight() * 0.13f, 72.0f, 120.0f);
}

float heroSlotWidth()
{
  return heroSlotSize() * 1.6f;
}
} // namespace

// ---------- Souřadnice a rozvržení ----------

static float buildingSlotHeight()
{
  return heroSlotSize() * 0.8f;
}

// Výška dole zabraná lištou hrdinů, lištou budov a nápovědou.
static float bottomReserved()
{
  return heroSlotSize() + 2 * HERO_BAR_PADDING + 12.0f + buildingSlotHeight() + 2 * HERO_BAR_PADDING + 8.0f + 30.0f;
}

float Game::baseTileSize() const
{
  // Od nejvzdálenějšího políčka plochy musí být vidět aspoň VIEW_MARGIN políček
  // do každé strany; čím větší plocha, tím víc oddálené.
  const float usableHeight = GetScreenHeight() - bottomReserved();
  const float visibleY = this->bounds.height() + 2.0f * VIEW_MARGIN;
  const float visibleX = this->bounds.width() + 2.0f * VIEW_MARGIN;
  return std::min(usableHeight / visibleY, GetScreenWidth() / visibleX);
}

float Game::tileSize() const
{
  return this->baseTileSize() * this->zoom;
}

// Kamera míří na střed plochy na stavění (ne na domeček), takže když se plocha
// rozšíří jen na jednu stranu, pohled se posune tam. Hráč ji může posunout.
Vector2 Game::cameraCenter() const
{
  const Vector2 center = this->bounds.center();
  return {center.x + this->cameraOffset.x, center.y + this->cameraOffset.y};
}

// Bod na obrazovce, kam se kreslí střed kamery (nad lištou hrdinů).
Vector2 Game::viewCenter() const
{
  return {GetScreenWidth() * 0.5f, (GetScreenHeight() - bottomReserved()) * 0.5f};
}

Vector2 Game::toScreen(Vector2 world) const
{
  const float t = this->tileSize();
  const Vector2 camera = this->cameraCenter();
  const Vector2 view = this->viewCenter();
  return {view.x + (world.x - camera.x) * t, view.y + (world.y - camera.y) * t};
}

Vector2 Game::toWorld(Vector2 point) const
{
  const float t = this->tileSize();
  const Vector2 camera = this->cameraCenter();
  const Vector2 view = this->viewCenter();
  return {(point.x - view.x) / t + camera.x, (point.y - view.y) / t + camera.y};
}

Tile Game::tileUnderMouse() const
{
  const Vector2 world = this->toWorld(GetMousePosition());
  return {static_cast<int>(std::floor(world.x + 0.5f)), static_cast<int>(std::floor(world.y + 0.5f))};
}

void Game::updateCamera()
{
  const float dt = GetFrameTime();

  // Kolečko: přiblížit / oddálit k místu pod myší.
  const float wheel = GetMouseWheelMove();
  if (wheel != 0.0f && !this->isMouseOverHeroBar())
  {
    const Vector2 before = this->toWorld(GetMousePosition());
    this->zoom = std::clamp(this->zoom * (1.0f + 0.12f * wheel), MIN_ZOOM, MAX_ZOOM);
    const Vector2 after = this->toWorld(GetMousePosition());
    this->cameraOffset.x += before.x - after.x;
    this->cameraOffset.y += before.y - after.y;
  }

  // W A S D a šipky.
  Vector2 move{};
  if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))
    move.y -= 1.0f;
  if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))
    move.y += 1.0f;
  if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))
    move.x -= 1.0f;
  if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT))
    move.x += 1.0f;
  if (this->keyboardBlocked)
    move = {};
  const float speed = 700.0f / this->tileSize();  // políček za sekundu (na obrazovce vždy stejně rychle)
  this->cameraOffset.x += move.x * speed * dt;
  this->cameraOffset.y += move.y * speed * dt;

  // Tažení myší (levým tlačítkem po prázdném místě, nebo prostředním kdekoli).
  if (this->panning && !IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    this->panning = false;
  if (this->panning || IsMouseButtonDown(MOUSE_BUTTON_MIDDLE))
  {
    const Vector2 delta = GetMouseDelta();
    this->cameraOffset.x -= delta.x / this->tileSize();
    this->cameraOffset.y -= delta.y / this->tileSize();
  }

  // Mezerník: zpátky na střed.
  if (!this->keyboardBlocked && IsKeyPressed(KEY_SPACE))
  {
    this->cameraOffset = {};
    this->zoom = 1.0f;
  }

  // Ať se nedá odjet úplně pryč.
  const float limit = std::max(this->bounds.width(), this->bounds.height()) * 0.5f + 2.0f * VIEW_MARGIN;
  this->cameraOffset.x = std::clamp(this->cameraOffset.x, -limit, limit);
  this->cameraOffset.y = std::clamp(this->cameraOffset.y, -limit, limit);
}

Rectangle Game::heroBarRect() const
{
  const float s = heroSlotSize();
  const float width = HERO_SLOT_COUNT * heroSlotWidth() + (HERO_SLOT_COUNT - 1) * HERO_SLOT_GAP + 2 * HERO_BAR_PADDING;
  const float height = s + 2 * HERO_BAR_PADDING;
  return {(GetScreenWidth() - width) * 0.5f, GetScreenHeight() - height - 12.0f, width, height};
}

Rectangle Game::heroSlotRect(int index) const
{
  const Rectangle bar = this->heroBarRect();
  const float s = heroSlotSize();
  const float w = heroSlotWidth();
  return {bar.x + HERO_BAR_PADDING + index * (w + HERO_SLOT_GAP), bar.y + HERO_BAR_PADDING, w, s};
}

Rectangle Game::buildingBarRect() const
{
  const Rectangle heroBar = this->heroBarRect();
  const float height = buildingSlotHeight() + 2 * HERO_BAR_PADDING;
  return {heroBar.x, heroBar.y - height - 8.0f, heroBar.width, height};
}

Rectangle Game::buildingSlotRect(int index) const
{
  const Rectangle bar = this->buildingBarRect();
  const float w = heroSlotWidth();
  return {bar.x + HERO_BAR_PADDING + index * (w + HERO_SLOT_GAP), bar.y + HERO_BAR_PADDING, w, buildingSlotHeight()};
}

// Je myš nad lištou hrdinů nebo budov (tam se neklikne do mapy)?
bool Game::isMouseOverHeroBar() const
{
  return CheckCollisionPointRec(GetMousePosition(), this->heroBarRect()) ||
         CheckCollisionPointRec(GetMousePosition(), this->buildingBarRect()) ||
         (this->isSpeedUnlocked() && CheckCollisionPointRec(GetMousePosition(), this->speedButtonRect()));
}

// Tlačítko „2×“ vpravo od lišty hrdinů (jen s dlouhodobým vylepšením).
Rectangle Game::speedButtonRect() const
{
  const Rectangle bar = this->heroBarRect();
  const float width = std::max(96.0f, heroSlotSize() * 1.05f);
  return {bar.x + bar.width + 10, bar.y, width, bar.height};
}

// ---------- Ovládání ----------

void Game::handleInput()
{
  this->updateCamera();

  for (int i = 0; i < UNIT_TYPE_COUNT; ++i)
    if (!this->keyboardBlocked && IsKeyPressed(KEY_ONE + i) && this->isUnlocked(static_cast<UnitType>(i)))
    {
      this->selectedHero = this->selectedHero == i ? -1 : i;
      this->selectedBuilding = -1;
      this->dragging = false;
    }
  for (int i = 0; i < BUILDING_TYPE_COUNT; ++i)
    if (!this->keyboardBlocked && IsKeyPressed(BUILDING_KEYS[i]) &&
        this->isBuildingUnlocked(static_cast<BuildingType>(i)))
    {
      this->selectedBuilding = this->selectedBuilding == i ? -1 : i;
      this->selectedHero = -1;
      this->dragging = false;
    }
  if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
  {
    // Pravé tlačítko zruší výběr; na hrdinovi nebo budově nabídne prodej (a u hrdiny cíl),
    // na liště nastavení: cíl nově stavěných hrdinů / úroveň budovy.
    this->selectedHero = -1;
    this->selectedBuilding = -1;
    this->dragging = false;
    const Vector2 mouse = GetMousePosition();
    if (this->isMouseOverHeroBar())
    {
      for (int i = 0; i < UNIT_TYPE_COUNT; ++i)
        if (this->isUnlocked(static_cast<UnitType>(i)) && CheckCollisionPointRec(mouse, this->heroSlotRect(i)))
        {
          this->slotMenuHero = i;
          this->slotMenuBuilding = -1;
          this->screen = Screen::SlotMenu;
          return;
        }
      for (int i = 0; i < BUILDING_TYPE_COUNT; ++i)
        if (this->isBuildingUnlocked(static_cast<BuildingType>(i)) &&
            buildingInfo(static_cast<BuildingType>(i)).levelCount > 1 &&
            CheckCollisionPointRec(mouse, this->buildingSlotRect(i)))
        {
          this->slotMenuBuilding = i;
          this->slotMenuHero = -1;
          this->screen = Screen::SlotMenu;
          return;
        }
    }
    else if (this->openSellDialog(this->tileUnderMouse()))
      return;
  }

  // Přetahovaný voják mezitím umřel.
  if (this->dragging && !this->soldierAt(this->dragFrom))
    this->dragging = false;

  if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
  {
    if (this->isSpeedUnlocked() && CheckCollisionPointRec(GetMousePosition(), this->speedButtonRect()))
    {
      this->toggleFast();
      return;
    }
    if (this->isMouseOverHeroBar())
    {
      for (int i = 0; i < HERO_SLOT_COUNT; ++i)
        if (i < UNIT_TYPE_COUNT && this->isUnlocked(static_cast<UnitType>(i)) &&
            CheckCollisionPointRec(GetMousePosition(), this->heroSlotRect(i)))
        {
          this->selectedHero = this->selectedHero == i ? -1 : i;
          this->selectedBuilding = -1;
          this->dragging = false;
        }
      for (int i = 0; i < BUILDING_TYPE_COUNT; ++i)
        if (this->isBuildingUnlocked(static_cast<BuildingType>(i)) &&
            CheckCollisionPointRec(GetMousePosition(), this->buildingSlotRect(i)))
        {
          this->selectedBuilding = this->selectedBuilding == i ? -1 : i;
          this->selectedHero = -1;
          this->dragging = false;
        }
      return;
    }

    const Tile tile = this->tileUnderMouse();
    if (this->selectedBuilding >= 0)
    {
      if (this->canBuyBuilding(static_cast<BuildingType>(this->selectedBuilding), tile))
        this->tryBuyBuilding(static_cast<BuildingType>(this->selectedBuilding), tile);
      else
        this->panning = true;
    }
    else if (this->selectedHero >= 0 &&
        this->canBuy(static_cast<UnitType>(this->selectedHero), tile) != BuyResult::None)
      this->tryBuyUnit(static_cast<UnitType>(this->selectedHero), tile);
    else if (this->selectedHero < 0 && this->soldierAt(tile))
    {
      this->dragging = true;
      this->dragFrom = tile;
    }
    else
      this->panning = true;  // kliknutí mimo políčka: tažení mapy
  }

  if (this->dragging && IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
  {
    this->dragging = false;
    if (!this->isMouseOverHeroBar())
      this->moveSoldier(this->dragFrom, this->tileUnderMouse());
  }
}

// ---------- Hlavní kreslení ----------

Result Game::draw()
{
  if (!this->keyboardBlocked && IsKeyPressed(KEY_ESCAPE))
  {
    if (this->screen == Screen::Playing)
    {
      // Esc nejdřív zruší výběr / přetahování, teprve potom pauza.
      if (this->selectedHero >= 0 || this->selectedBuilding >= 0 || this->dragging)
      {
        this->selectedHero = -1;
        this->selectedBuilding = -1;
        this->dragging = false;
        this->panning = false;
      }
      else
        this->screen = Screen::Paused;
    }
    else if (this->screen == Screen::Paused || this->screen == Screen::ConfirmSell ||
             this->screen == Screen::SlotMenu)
      this->screen = Screen::Playing;
  }

  const bool playing = this->screen == Screen::Playing;
  if (playing)
    this->handleInput();

  ClearBackground(GRASS_DARK);
  this->drawGround();
  this->drawBuildTiles();
  if (playing)
    this->drawTileHighlight();
  this->drawHouse();

  const float t = this->tileSize();
  for (const Building& building : this->buildings)
  {
    const BuildingLevel& info = buildingLevel(building.type, building.level);
    const float pop = 1.0f + 0.3f * std::sin(building.popIn * PI);
    const Vector2 p = this->toScreen({static_cast<float>(building.tile.x), static_cast<float>(building.tile.y)});
    drawBuildingIcon(p, t * pop, building.type, 1.0f - building.timer / info.interval, 1.0f, building.level);
    if (building.hitFlash > 0.0f)
      DrawRectangleRec({p.x - 0.34f * t, p.y - 0.45f * t, 0.68f * t, 0.78f * t},
                       Color{255, 40, 40, static_cast<unsigned char>(building.hitFlash / 0.2f * 110)});
  }
  for (const Soldier& soldier : this->soldiers)
  {
    const bool held = this->dragging && soldier.tile == this->dragFrom;
    const Vector2 unitPosition =
      this->toScreen({static_cast<float>(soldier.tile.x), static_cast<float>(soldier.tile.y)});
    drawUnit(unitPosition, t, soldier, held ? 0.35f : 1.0f);
    if (soldier.target == TargetMode::Dangerous)  // červený vykřičník = střílí na nejnebezpečnější
      drawTargetIcon({unitPosition.x + 0.33f * t, unitPosition.y + 0.3f * t}, std::max(6.0f, 0.1f * t),
                     soldier.target, held ? 0.35f : 1.0f);
  }

  // Zombíci odshora dolů, ať se správně překrývají.
  std::vector<const Zombie*> sorted;
  sorted.reserve(this->zombies.size());
  for (const Zombie& zombie : this->zombies)
    sorted.push_back(&zombie);
  std::sort(sorted.begin(), sorted.end(),
            [](const Zombie* a, const Zombie* b) { return a->position.y < b->position.y; });
  for (const Zombie* zombie : sorted)
    this->drawZombie(*zombie);

  this->drawBullets();
  this->drawParticles();

  // Životy domečku: červená čárka s „5/5“ nad střechou.
  {
    const Vector2 center = this->toScreen({0.0f, -0.74f});
    const float width = 0.95f * t;
    const float height = std::max(16.0f, 0.2f * t);
    const Rectangle back = {center.x - width / 2, center.y - height / 2, width, height};
    const float ratio = std::clamp(static_cast<float>(this->baseHp) / static_cast<float>(this->baseMaxHp), 0.0f, 1.0f);
    DrawRectangleRounded({back.x - 2, back.y - 2, back.width + 4, back.height + 4}, 0.4f, 6, Color{15, 12, 10, 235});
    DrawRectangleRounded(back, 0.4f, 6, Color{70, 18, 18, 255});
    if (ratio > 0.0f)
    {
      const Rectangle fill = {back.x, back.y, back.width * ratio, back.height};
      DrawRectangleRounded(fill, 0.4f, 6, Color{214, 46, 40, 255});
      DrawRectangleRounded({fill.x + 2, fill.y + 2, std::max(0.0f, fill.width - 4), fill.height * 0.3f}, 1.0f, 4,
                           Color{255, 140, 130, 120});
    }
    const char* label = TextFormat("%d/%d", this->baseHp, this->baseMaxHp);
    const float fontSize = height * 0.95f;
    gui::drawTextCentered(gui::boldFont(), label, {center.x + 1, center.y + 2}, fontSize, BLACK);
    gui::drawTextCentered(gui::boldFont(), label, {center.x, center.y + 1}, fontSize, WHITE);
  }

  // Hrdinové, budovy i zombíci mají vždy čárku s nápisem „životy/maximum“ (zombíci červenou).
  for (const Soldier& soldier : this->soldiers)
    this->drawHpLabel({static_cast<float>(soldier.tile.x), soldier.tile.y - 0.4f}, static_cast<float>(soldier.hp),
                      static_cast<float>(unitMaxHp(soldier.type, soldier.level)));
  for (const Building& building : this->buildings)
    this->drawHpLabel({static_cast<float>(building.tile.x), building.tile.y - 0.47f}, static_cast<float>(building.hp),
                      static_cast<float>(buildingLevel(building.type, building.level).hp));
  for (const Zombie& zombie : this->zombies)
    if (zombie.riseAnim < 0.5f)  // až vyleze ze země
      this->drawHpLabel({zombie.position.x, zombie.position.y - 0.38f * ZOMBIE_TYPES[zombie.type].size}, zombie.hp,
                        ZOMBIE_TYPES[zombie.type].hp, true);

  this->drawCoinPopups();
  this->drawVignette();
  this->drawHud();

  // Velký bílý nápis „N. vlna“, když vlna začne; po chvilce zmizí.
  if (this->waveBanner > 0.0f && this->wave >= 1)
  {
    const float shown = WAVE_BANNER_TIME - this->waveBanner;
    const float alpha = std::clamp(std::min(shown * 4.0f, this->waveBanner / 0.7f), 0.0f, 1.0f);
    const float size = 96.0f * (1.0f + 0.15f * std::max(0.0f, 1.0f - shown * 4.0f));
    const char* banner = TextFormat("%d. vlna", this->wave);
    const Vector2 center = {GetScreenWidth() * 0.5f, GetScreenHeight() * 0.16f};
    gui::drawTextCentered(gui::titleFont(), banner, {center.x + 3, center.y + 5}, size, Fade(BLACK, alpha * 0.7f));
    gui::drawTextCentered(gui::titleFont(), banner, center, size, Fade(WHITE, alpha));
    char subtitle[128];
    describeWave(WAVES[this->wave - 1], subtitle, sizeof(subtitle));
    gui::drawTextCentered(gui::boldFont(), subtitle, {center.x + 1, center.y + size * 0.6f + 2}, gui::BOLD_FONT_SIZE,
                          Fade(BLACK, alpha * 0.7f));
    gui::drawTextCentered(gui::boldFont(), subtitle, {center.x, center.y + size * 0.6f}, gui::BOLD_FONT_SIZE,
                          Fade(WHITE, alpha));
  }
  this->drawBuildingBar();
  this->drawHeroBar();

  if (playing && this->dragging)
  {
    const Soldier* held = this->soldierAt(this->dragFrom);
    if (held)
      drawUnit(GetMousePosition(), t * 1.1f, *held, 0.9f);
  }
  if (playing)
    this->drawTooltip();

  if (this->screen == Screen::Paused)
    return this->drawPauseDialog();
  if (this->screen == Screen::ConfirmSell)
    this->drawSellDialog();
  if (this->screen == Screen::SlotMenu)
    this->drawSlotMenu();
  if (this->screen == Screen::GameOver || this->screen == Screen::Victory)
    return this->drawGameOverDialog();
  return Result::Continue;
}

// ---------- Svět ----------

void Game::drawGround() const
{
  const float t = this->tileSize();
  const Vector2 center = this->cameraCenter();
  const int halfX = static_cast<int>(GetScreenWidth() / t / 2) + 2;
  const int halfY = static_cast<int>(GetScreenHeight() / t / 2) + 2;
  const int cx = static_cast<int>(std::round(center.x));
  const int cy = static_cast<int>(std::round(center.y));
  for (int y = cy - halfY; y <= cy + halfY; ++y)
    for (int x = cx - halfX; x <= cx + halfX; ++x)
    {
      const unsigned h = hashTile(x, y);
      const Vector2 p = this->toScreen({x - 0.5f, y - 0.5f});
      DrawRectangleRec({p.x, p.y, t + 1, t + 1}, lerpColor(GRASS_DARK, GRASS_LIGHT, (h % 100) / 100.0f * 0.6f));

      // Tmavší a světlejší skvrny trávy.
      for (int i = 0; i < 2; ++i)
      {
        const unsigned g = hashTile(x * 7 + i, y * 13 - i);
        const Vector2 c = {p.x + (g % 101) / 101.0f * t, p.y + ((g / 101) % 103) / 103.0f * t};
        DrawCircleV(c, t * (0.12f + (g % 7) * 0.02f), Fade(i ? GRASS_LIGHT : GRASS_DARK, 0.3f));
      }

      // Stébla.
      for (int i = 0; i < 4; ++i)
      {
        const unsigned g = hashTile(x * 31 + i * 5, y * 17 + i);
        const float gx = p.x + (g % 97) / 97.0f * t;
        const float gy = p.y + ((g / 97) % 89) / 89.0f * t;
        const Color blade = (g & 1) ? GRASS_BLADE : GRASS_BLADE_LIGHT;
        DrawLineEx({gx, gy}, {gx - t * 0.035f, gy - t * 0.09f}, 2.0f, blade);
        DrawLineEx({gx + t * 0.02f, gy}, {gx + t * 0.04f, gy - t * 0.08f}, 2.0f, blade);
      }

      // Občas kytička nebo kámen.
      if (h % 13 == 0)
      {
        const Vector2 c = {p.x + ((h >> 8) % 60 + 20) / 100.0f * t, p.y + ((h >> 16) % 60 + 20) / 100.0f * t};
        const Color petal = (h & 0x100) ? Color{245, 240, 230, 255} : Color{240, 200, 70, 255};
        for (int i = 0; i < 5; ++i)
        {
          const float a = i * 2.0f * PI / 5.0f;
          DrawCircleV({c.x + std::cos(a) * t * 0.035f, c.y + std::sin(a) * t * 0.035f}, t * 0.028f, petal);
        }
        DrawCircleV(c, t * 0.022f, Color{230, 150, 40, 255});
      }
      else if (h % 19 == 0)
      {
        const Vector2 c = {p.x + ((h >> 8) % 60 + 20) / 100.0f * t, p.y + ((h >> 16) % 60 + 20) / 100.0f * t};
        DrawEllipse(static_cast<int>(c.x), static_cast<int>(c.y + t * 0.02f), t * 0.09f, t * 0.05f,
                    Color{0, 0, 0, 50});
        DrawEllipse(static_cast<int>(c.x), static_cast<int>(c.y), t * 0.08f, t * 0.055f, STONE);
        DrawEllipse(static_cast<int>(c.x - t * 0.02f), static_cast<int>(c.y - t * 0.015f), t * 0.035f, t * 0.02f,
                    Color{160, 155, 148, 255});
      }
    }
}

void Game::drawBuildTiles() const
{
  const float t = this->tileSize();

  // Udusaná hlína pod domečkem a všemi políčky (i koupenými).
  std::vector<Tile> plotTiles = this->buildTiles;
  plotTiles.push_back({0, 0});
  for (int pass = 0; pass < 3; ++pass)
    for (const Tile& tile : plotTiles)
    {
      const Vector2 p = this->toScreen({tile.x - 0.6f, tile.y - 0.6f});
      const Rectangle r = {p.x, p.y, 1.2f * t, 1.2f * t};
      if (pass == 0)
        DrawRectangleRounded({r.x + 4, r.y + 6, r.width, r.height}, 0.2f, 6, Color{0, 0, 0, 40});
      else if (pass == 1)
        DrawRectangleRounded(r, 0.2f, 6, PLOT_EDGE);
      else
        DrawRectangleRounded({r.x + 4, r.y + 4, r.width - 8, r.height - 8}, 0.18f, 6, PLOT);
    }

  for (const Tile& tile : this->buildTiles)
    {
      const int x = tile.x;
      const int y = tile.y;
      const Vector2 p = this->toScreen({x - 0.5f, y - 0.5f});
      const Rectangle pad = {p.x + 5, p.y + 5, t - 10, t - 10};
      DrawRectangleRounded(pad, 0.15f, 6, PAD_DARK);
      DrawRectangleRounded({pad.x, pad.y, pad.width, pad.height - 3}, 0.15f, 6, PAD);
      DrawRectangleRounded({pad.x + 3, pad.y + 2, pad.width - 6, 3}, 1.0f, 4, PAD_LIGHT);

      // Pár kamínků v hlíně.
      const unsigned h = hashTile(x + 50, y + 50);
      for (int i = 0; i < 3; ++i)
      {
        const unsigned g = h >> (i * 6);
        DrawCircleV({pad.x + (g % 80 + 10) / 100.0f * pad.width, pad.y + ((g >> 3) % 80 + 10) / 100.0f * pad.height},
                    t * 0.018f, PAD_DARK);
      }
    }
}

void Game::drawTileHighlight() const
{
  if (this->isMouseOverHeroBar())
    return;
  const Tile hovered = this->tileUnderMouse();
  if (hovered.x == 0 && hovered.y == 0 && this->selectedHero < 0 && this->selectedBuilding < 0 && !this->dragging)
  {
    // Najetí na domeček.
    const float t = this->tileSize();
    const Vector2 p = this->toScreen({-0.5f, -0.5f});
    DrawRectangleRoundedLinesEx({p.x + 3, p.y + 3, t - 6, t - 6}, 0.15f, 6, 3.0f, Color{255, 255, 255, 200});
    return;
  }
  if (!isBuildTile(hovered))
    return;

  Color color = BLANK;
  int range = 0;  // dosah hrdiny, který by tu stál
  if (this->selectedBuilding >= 0)
  {
    const BuildingType type = static_cast<BuildingType>(this->selectedBuilding);
    if (this->canBuyBuilding(type, hovered))
      color = this->gold >= buildingLevel(type, this->getBuildLevel(type)).cost ? ACCENT : DANGER;
  }
  else if (this->selectedHero >= 0)
  {
    const UnitType type = static_cast<UnitType>(this->selectedHero);
    range = unitInfo(type).range;
    const BuyResult buy = this->canBuy(type, hovered);
    const bool affordable = this->gold >= unitBuildCost(type, this->getHeroBuildLevel(type));
    if (buy == BuyResult::Place)
      color = affordable ? ACCENT : DANGER;
    else if (buy == BuyResult::Merge)
      color = affordable ? MERGE : DANGER;
  }
  else if (this->dragging)
  {
    if (hovered == this->dragFrom)
      return;
    if (const Soldier* held = this->soldierAt(this->dragFrom))
      range = unitInfo(held->type).range;
    if (this->isTileFree(hovered))
      color = ACCENT;
    else if (this->canMerge(this->dragFrom, hovered))
      color = MERGE;
    else
      color = DANGER;
  }
  else if (const Soldier* soldier = this->soldierAt(hovered))
  {
    color = Color{255, 255, 255, 200};
    range = unitInfo(soldier->type).range;
  }
  else if (this->buildingAt(hovered))
    color = Color{255, 255, 255, 200};

  if (color.a == 0)
    return;
  const float t = this->tileSize();

  // Dosah střelby: čtverec `range` políček do všech stran.
  if (!ColorIsEqual(color, DANGER) && range > 0)
  {
    const Vector2 corner = this->toScreen({hovered.x - range - 0.5f, hovered.y - range - 0.5f});
    const float size = (2 * range + 1) * t;
    DrawRectangleRec({corner.x, corner.y, size, size}, Color{255, 255, 255, 16});
    DrawRectangleLinesEx({corner.x, corner.y, size, size}, 2.0f, Color{255, 255, 255, 90});
  }

  const Vector2 p = this->toScreen({hovered.x - 0.5f, hovered.y - 0.5f});
  const float pulse = 0.5f + 0.5f * std::sin(static_cast<float>(GetTime()) * 6.0f);
  const Rectangle pad = {p.x + 3, p.y + 3, t - 6, t - 6};
  DrawRectangleRounded(pad, 0.15f, 6, Fade(color, 0.12f + 0.1f * pulse));
  DrawRectangleRoundedLinesEx(pad, 0.15f, 6, 3.0f, color);
}

void Game::drawHouse() const
{
  drawHouseShape(this->toScreen({0, 0}), this->tileSize(), this->houseLevel, this->baseHitFlash / 0.2f);
}

namespace
{
// 1. úroveň: chudé týpí z plachty a klacků.
void drawTeepee(Vector2 c, float t)
{
  const Vector2 apex = {c.x, c.y - 0.5f * t};
  const Vector2 baseLeft = {c.x - 0.4f * t, c.y + 0.38f * t};
  const Vector2 baseRight = {c.x + 0.4f * t, c.y + 0.38f * t};
  // Klacky trčí nahoře.
  for (int k = -1; k <= 1; ++k)
    DrawLineEx({apex.x + k * 0.03f * t, apex.y + 0.06f * t}, {apex.x + k * 0.12f * t, apex.y - 0.16f * t}, 0.03f * t,
               WOOD_OUTLINE);
  DrawTriangle({apex.x, apex.y - 3}, {baseLeft.x - 3, baseLeft.y + 2}, {baseRight.x + 3, baseRight.y + 2}, WOOD_OUTLINE);
  DrawTriangle(apex, baseLeft, baseRight, Color{206, 184, 140, 255});
  // Pruhy na plachtě.
  const float bands[] = {0.42f, 0.62f};
  const Color bandColors[] = {Color{170, 70, 50, 255}, Color{70, 100, 150, 255}};
  for (int b = 0; b < 2; ++b)
  {
    const float y = apex.y + (baseLeft.y - apex.y) * bands[b];
    const float half = (y - apex.y) / (baseLeft.y - apex.y) * 0.4f * t;
    DrawLineEx({c.x - half + 2, y}, {c.x + half - 2, y}, 0.035f * t, bandColors[b]);
  }
  // Záplata a švy.
  DrawRectangleRec({c.x + 0.1f * t, c.y + 0.02f * t, 0.1f * t, 0.09f * t}, Color{150, 130, 96, 255});
  DrawLineEx(apex, {c.x - 0.05f * t, baseLeft.y}, 1.5f, Color{160, 138, 100, 255});
  // Vchod.
  DrawTriangle({c.x, c.y + 0.02f * t}, {c.x - 0.13f * t, baseLeft.y}, {c.x + 0.13f * t, baseLeft.y},
               Color{60, 40, 24, 255});
  DrawLineEx({c.x, c.y + 0.02f * t}, {c.x + 0.15f * t, baseLeft.y}, 2.0f, Color{180, 156, 110, 255});
}

// 2. úroveň: srub z kulatin.
void drawCabin(Vector2 c, float t)
{
  // Stěny z kulatin.
  const float left = c.x - 0.38f * t;
  const float width = 0.76f * t;
  const float wallTop = c.y - 0.16f * t;
  const int logs = 5;
  const float logHeight = 0.112f * t;
  for (int i = 0; i < logs; ++i)
  {
    const float y = wallTop + i * logHeight;
    const Rectangle log = {left, y, width, logHeight};
    DrawRectangleRounded(log, 1.0f, 6, WOOD_OUTLINE);
    DrawRectangleRounded({log.x + 1, log.y + 1, log.width - 2, log.height - 2}, 1.0f, 6, (i & 1) ? WOOD : WOOD_DARK);
    DrawLineEx({log.x + 4, log.y + logHeight * 0.3f}, {log.x + log.width - 4, log.y + logHeight * 0.3f}, 1.5f,
               Fade(WOOD_LIGHT, 0.7f));
    for (int side = 0; side < 2; ++side)
    {
      const Vector2 end = {side ? log.x + log.width : log.x, y + logHeight / 2};
      DrawCircleV(end, logHeight * 0.55f, WOOD_OUTLINE);
      DrawCircleV(end, logHeight * 0.45f, LOG_END);
      DrawCircleLinesV(end, logHeight * 0.25f, WOOD_DARK);
    }
  }

  // Komín (vykukuje nad střechou).
  const Rectangle chimney = {c.x + 0.17f * t, c.y - 0.56f * t, 0.13f * t, 0.3f * t};
  DrawRectangleRec(chimney, STONE_DARK);
  DrawRectangleRec({chimney.x + 2, chimney.y + 2, chimney.width - 4, chimney.height - 2}, STONE);
  DrawLineEx({chimney.x, chimney.y + chimney.height * 0.33f},
             {chimney.x + chimney.width, chimney.y + chimney.height * 0.33f}, 1.5f, STONE_DARK);
  DrawRectangleRec({chimney.x - 2, chimney.y - 3, chimney.width + 4, 5}, STONE_DARK);

  // Střecha se šindeli.
  const Vector2 top = {c.x, c.y - 0.6f * t};
  const Vector2 roofLeft = {c.x - 0.52f * t, c.y - 0.1f * t};
  const Vector2 roofRight = {c.x + 0.52f * t, c.y - 0.1f * t};
  DrawTriangle({top.x, top.y - 2}, {roofLeft.x - 3, roofLeft.y + 3}, {roofRight.x + 3, roofRight.y + 3}, WOOD_OUTLINE);
  DrawTriangle(top, roofLeft, roofRight, ROOF);
  const float roofHeight = roofLeft.y - top.y;
  for (int row = 1; row <= 4; ++row)
  {
    const float y = top.y + roofHeight * row / 5.0f;
    const float half = (y - top.y) / roofHeight * 0.52f * t;
    DrawLineEx({c.x - half, y}, {c.x + half, y}, 2.0f, ROOF_DARK);
    // Svislé spáry mezi šindeli, v každé řadě posunuté.
    const float step = 0.11f * t;
    for (float sx = c.x - half + ((row & 1) ? step * 0.5f : step); sx < c.x + half - 2; sx += step)
      DrawLineEx({sx, y - roofHeight / 5.0f + 2}, {sx, y}, 1.0f, Fade(ROOF_DARK, 0.6f));
  }
  DrawLineEx(top, roofLeft, 3.0f, ROOF_LIGHT);
  DrawLineEx(top, roofRight, 3.0f, ROOF_DARK);

  // Dveře.
  const Rectangle door = {c.x - 0.1f * t, c.y + 0.1f * t, 0.2f * t, 0.3f * t};
  DrawRectangleRec({door.x - 3, door.y - 3, door.width + 6, door.height + 3}, WOOD_OUTLINE);
  DrawRectangleRec(door, Color{74, 44, 20, 255});
  DrawLineEx({door.x + door.width / 2, door.y}, {door.x + door.width / 2, door.y + door.height}, 1.5f,
             Color{50, 30, 12, 255});
  DrawCircleV({door.x + door.width * 0.78f, door.y + door.height * 0.55f}, 0.022f * t, COIN_GOLD);

  // Okno se světlem.
  const Rectangle window = {c.x + 0.16f * t, c.y + 0.0f * t, 0.15f * t, 0.15f * t};
  DrawCircleGradient(static_cast<int>(window.x + window.width / 2), static_cast<int>(window.y + window.height / 2),
                     0.2f * t, Color{255, 210, 120, 70}, Color{255, 210, 120, 0});
  DrawRectangleRec({window.x - 2, window.y - 2, window.width + 4, window.height + 4}, WOOD_OUTLINE);
  DrawRectangleGradientV(static_cast<int>(window.x), static_cast<int>(window.y), static_cast<int>(window.width),
                         static_cast<int>(window.height), Color{255, 236, 170, 255}, Color{240, 180, 90, 255});
  DrawLineEx({window.x + window.width / 2, window.y}, {window.x + window.width / 2, window.y + window.height}, 2.0f,
             WOOD_OUTLINE);
  DrawLineEx({window.x, window.y + window.height / 2}, {window.x + window.width, window.y + window.height / 2}, 2.0f,
             WOOD_OUTLINE);

}

// 3. úroveň: kamenný dům s břidlicovou střechou.
void drawStoneHouse(Vector2 c, float t)
{
  const Rectangle walls = {c.x - 0.4f * t, c.y - 0.16f * t, 0.8f * t, 0.58f * t};
  DrawRectangleRec({walls.x - 2, walls.y - 2, walls.width + 4, walls.height + 4}, STONE_DARK);
  DrawRectangleRec(walls, Color{158, 154, 148, 255});
  // Kamenné kvádry, každá řada posunutá.
  const float rowHeight = walls.height / 5.0f;
  for (int row = 0; row < 5; ++row)
  {
    const float y = walls.y + row * rowHeight;
    if (row > 0)
      DrawLineEx({walls.x, y}, {walls.x + walls.width, y}, 1.5f, Color{108, 104, 100, 255});
    const float blockWidth = 0.16f * t;
    for (float x = walls.x + ((row & 1) ? blockWidth * 0.5f : blockWidth); x < walls.x + walls.width - 2;
         x += blockWidth)
      DrawLineEx({x, y}, {x, y + rowHeight}, 1.5f, Color{108, 104, 100, 255});
  }

  // Kamenný komín.
  const Rectangle chimney = {c.x + 0.2f * t, c.y - 0.6f * t, 0.14f * t, 0.34f * t};
  DrawRectangleRec(chimney, STONE_DARK);
  DrawRectangleRec({chimney.x + 2, chimney.y + 2, chimney.width - 4, chimney.height - 2}, STONE);
  DrawRectangleRec({chimney.x - 2, chimney.y - 3, chimney.width + 4, 5}, STONE_DARK);

  // Břidlicová střecha.
  const Vector2 top = {c.x, c.y - 0.64f * t};
  const Vector2 roofLeft = {c.x - 0.54f * t, c.y - 0.12f * t};
  const Vector2 roofRight = {c.x + 0.54f * t, c.y - 0.12f * t};
  DrawTriangle({top.x, top.y - 2}, {roofLeft.x - 3, roofLeft.y + 3}, {roofRight.x + 3, roofRight.y + 3},
               Color{30, 34, 42, 255});
  DrawTriangle(top, roofLeft, roofRight, Color{72, 82, 98, 255});
  const float roofHeight = roofLeft.y - top.y;
  for (int row = 1; row <= 4; ++row)
  {
    const float y = top.y + roofHeight * row / 5.0f;
    const float half = (y - top.y) / roofHeight * 0.54f * t;
    DrawLineEx({c.x - half, y}, {c.x + half, y}, 1.5f, Color{48, 56, 68, 255});
  }
  DrawLineEx(top, roofLeft, 3.0f, Color{110, 122, 140, 255});

  // Klenuté dveře.
  const Rectangle door = {c.x - 0.1f * t, c.y + 0.14f * t, 0.2f * t, 0.28f * t};
  DrawCircleV({door.x + door.width / 2, door.y}, door.width / 2 + 3, Color{60, 56, 52, 255});
  DrawRectangleRec({door.x - 3, door.y, door.width + 6, door.height}, Color{60, 56, 52, 255});
  DrawCircleV({door.x + door.width / 2, door.y}, door.width / 2, Color{96, 60, 30, 255});
  DrawRectangleRec(door, Color{96, 60, 30, 255});
  DrawCircleV({door.x + door.width * 0.78f, door.y + door.height * 0.5f}, 0.022f * t, COIN_GOLD);

  // Dvě svítící okna.
  for (int k = -1; k <= 1; k += 2)
  {
    const Rectangle window = {c.x + k * 0.25f * t - 0.065f * t, c.y - 0.06f * t, 0.13f * t, 0.14f * t};
    DrawCircleGradient(static_cast<int>(window.x + window.width / 2), static_cast<int>(window.y + window.height / 2),
                       0.18f * t, Color{255, 210, 120, 70}, Color{255, 210, 120, 0});
    DrawRectangleRec({window.x - 2, window.y - 2, window.width + 4, window.height + 4}, Color{60, 56, 52, 255});
    DrawRectangleGradientV(static_cast<int>(window.x), static_cast<int>(window.y), static_cast<int>(window.width),
                           static_cast<int>(window.height), Color{255, 236, 170, 255}, Color{240, 180, 90, 255});
    DrawLineEx({window.x + window.width / 2, window.y}, {window.x + window.width / 2, window.y + window.height}, 2.0f,
               Color{60, 56, 52, 255});
  }
}
} // namespace

void drawHouseShape(Vector2 c, float t, int level, float hitFlash)
{
  DrawEllipse(static_cast<int>(c.x + 0.04f * t), static_cast<int>(c.y + 0.42f * t), 0.5f * t, 0.11f * t,
              Color{0, 0, 0, 70});
  if (level <= 1)
    drawTeepee(c, t);
  else if (level == 2)
    drawCabin(c, t);
  else
    drawStoneHouse(c, t);

  if (hitFlash > 0.0f)
  {
    const unsigned char alpha = static_cast<unsigned char>(std::clamp(hitFlash, 0.0f, 1.0f) * 120);
    DrawRectangleRec({c.x - 0.42f * t, c.y - 0.16f * t, 0.84f * t, 0.58f * t}, Color{255, 40, 40, alpha});
    DrawTriangle({c.x, c.y - 0.6f * t}, {c.x - 0.52f * t, c.y - 0.1f * t}, {c.x + 0.52f * t, c.y - 0.1f * t},
                 Color{255, 40, 40, alpha});
  }
}

void drawUnit(Vector2 p, float t, const Soldier& soldier, float alpha)
{
  const SoldierLook look = unitLook(soldier.type, soldier.level);
  const float s = t * (1.0f + 0.3f * std::sin(soldier.popIn * PI));
  const Vector2 dir = {std::cos(soldier.aimAngle), std::sin(soldier.aimAngle)};
  const Vector2 side = {-dir.y, dir.x};
  auto c = [&](Color color) { return Fade(color, alpha * color.a / 255.0f); };

  DrawEllipse(static_cast<int>(p.x), static_cast<int>(p.y + 0.22f * s), 0.24f * s, 0.075f * s,
              c(Color{0, 0, 0, 80}));

  // Tělo a ramena.
  for (int k = -1; k <= 1; k += 2)
  {
    DrawCircleV(add(p, side, k * 0.15f * s), 0.09f * s, c(look.uniformDark));
    DrawCircleV(add(p, side, k * 0.15f * s), 0.075f * s, c(look.uniform));
  }
  DrawCircleV(p, 0.2f * s, c(look.uniformDark));
  DrawCircleV(p, 0.18f * s, c(look.uniform));

  Vector2 barrelEnd;
  if (soldier.type == UnitType::Rocketeer)
  {
    // Raketomet na rameni.
    const Vector2 shoulder = add(p, side, 0.12f * s);
    const Vector2 back = add(shoulder, dir, -0.2f * s);
    barrelEnd = add(shoulder, dir, 0.42f * s);
    // Barva raketometu podle úrovně: olivový, stříbrný, černý se zlatými pruhy.
    const Color tubeDark = soldier.level >= 3 ? Color{8, 8, 10, 255}
                                              : (soldier.level == 2 ? Color{70, 74, 84, 255} : Color{46, 52, 30, 255});
    const Color tube = soldier.level >= 3 ? Color{34, 34, 38, 255}
                                          : (soldier.level == 2 ? Color{176, 182, 192, 255} : Color{88, 100, 58, 255});
    DrawLineEx(back, barrelEnd, 0.13f * s, c(tubeDark));
    DrawLineEx(back, barrelEnd, 0.1f * s, c(tube));
    if (soldier.level == 2)  // odlesk na stříbře
      DrawLineEx(add(back, side, -0.025f * s), add(barrelEnd, side, -0.025f * s), 0.025f * s,
                 c(Color{235, 240, 248, 255}));
    if (soldier.level >= 3)  // zlaté pruhy
      for (float k : {0.05f, 0.3f})
      {
        const Vector2 bandA = add(add(shoulder, dir, -0.2f * s + k * 0.62f * s), side, -0.065f * s);
        const Vector2 bandB = add(add(shoulder, dir, -0.2f * s + k * 0.62f * s), side, 0.065f * s);
        DrawLineEx(bandA, bandB, 0.045f * s, c(Color{226, 180, 60, 255}));
      }
    DrawCircleV(back, 0.05f * s, c(soldier.level >= 3 ? Color{226, 180, 60, 255} : Color{30, 30, 30, 255}));
    DrawCircleV(barrelEnd, 0.06f * s, c(soldier.level >= 3 ? Color{226, 180, 60, 255} : tubeDark));
    if (soldier.cooldown < 1.0f)
      DrawCircleV(barrelEnd, 0.04f * s, c(Color{200, 50, 40, 255}));  // nabitá raketa
    DrawCircleV(add(shoulder, dir, 0.12f * s), 0.045f * s, c(SKIN));
  }
  else if (soldier.type == UnitType::Sniper)
  {
    // Dlouhá odstřelovací puška s puškohledem.
    const Vector2 grip = add(p, side, 0.07f * s);
    const Vector2 stockEnd = add(grip, dir, 0.16f * s);
    barrelEnd = add(grip, dir, 0.62f * s);
    DrawLineEx(add(grip, dir, -0.06f * s), stockEnd, 0.08f * s, c(Color{70, 60, 44, 255}));
    DrawLineEx(stockEnd, barrelEnd, 0.04f * s, c(Color{32, 34, 36, 255}));
    const Vector2 scopeA = add(add(grip, dir, 0.1f * s), side, -0.05f * s);
    const Vector2 scopeB = add(add(grip, dir, 0.3f * s), side, -0.05f * s);
    DrawLineEx(scopeA, scopeB, 0.065f * s, c(Color{20, 20, 22, 255}));
    DrawCircleV(scopeB, 0.035f * s, c(Color{120, 200, 255, 255}));
    DrawCircleV(add(grip, dir, 0.0f), 0.045f * s, c(SKIN));
    DrawCircleV(add(grip, dir, 0.24f * s), 0.04f * s, c(SKIN));
  }
  else
  {
    // Puška v pravé ruce.
    const Vector2 grip = add(p, side, 0.08f * s);
    const Vector2 stockEnd = add(grip, dir, 0.2f * s);
    barrelEnd = add(grip, dir, 0.46f * s);
    DrawLineEx(add(grip, dir, -0.02f * s), stockEnd, 0.085f * s, c(Color{110, 72, 38, 255}));
    DrawLineEx(stockEnd, barrelEnd, 0.05f * s, c(Color{42, 42, 46, 255}));
    DrawCircleV(add(grip, dir, 0.03f * s), 0.045f * s, c(SKIN));
    DrawCircleV(add(grip, dir, 0.24f * s), 0.04f * s, c(SKIN));
  }

  // Helma.
  DrawCircleV(p, 0.145f * s, c(look.uniformDark));
  DrawCircleV(p, 0.13f * s, c(look.helmet));
  DrawCircleV(add(p, Vector2{-0.045f, -0.045f}, s), 0.045f * s, c(look.helmetLight));

  if (soldier.muzzleFlash > 0.0f)
  {
    const float f = soldier.muzzleFlash / 0.08f;
    const float big = soldier.type == UnitType::Rocketeer ? 1.8f : 1.0f;
    const Vector2 muzzle = add(barrelEnd, dir, 0.04f * s);
    DrawCircleV(muzzle, 0.09f * s * f * big, c(Color{255, 190, 60, 200}));
    DrawCircleV(muzzle, 0.045f * s * f * big, c(Color{255, 250, 220, 255}));
  }

  // Úroveň: odznáček s číslem.
  if (soldier.level >= 2)
  {
    const Vector2 badge = {p.x + 0.22f * s, p.y + 0.2f * s};
    DrawCircleV(badge, 0.11f * s, c(COIN_DARK));
    DrawCircleV(badge, 0.09f * s, c(COIN_GOLD));
    char text[8];
    std::snprintf(text, sizeof(text), "%d", soldier.level);
    gui::drawTextCentered(gui::boldFont(), text, {badge.x, badge.y}, std::max(12.0f, 0.16f * s),
                          c(Color{60, 35, 5, 255}));
  }

  if (soldier.hitFlash > 0.0f)
    DrawCircleV(p, 0.21f * s, c(Color{255, 40, 40, static_cast<unsigned char>(soldier.hitFlash / 0.15f * 140)}));
}

// Kolečko s počtem dílků podle velikosti: malá kolečka nepotřebují 36 trojúhelníků.
void drawFastCircle(Vector2 center, float radius, Color color)
{
  const int segments = radius < 4.0f ? 6 : (radius < 10.0f ? 10 : (radius < 24.0f ? 16 : 24));
  DrawCircleSector(center, radius, 0.0f, 360.0f, segments, color);
}

void Game::drawZombie(const Zombie& zombie) const
{
  const bool big = zombie.type == ZOMBIE_BIG;
  const bool small = zombie.type == ZOMBIE_SMALL;
  float t = this->tileSize() * ZOMBIE_TYPES[zombie.type].size;
  // Velký zombík: tmavší kůže a hnědé roztrhané triko. Malá svině: celá černá s kápí.
  const Color skin = big ? Color{98, 128, 78, 255} : (small ? Color{58, 60, 64, 255} : ZOMBIE_SKINS[zombie.id % 3]);
  const Color shirt = big ? Color{92, 60, 40, 255} : (small ? Color{22, 22, 26, 255} : ZOMBIE_SHIRTS[(zombie.id / 3) % 3]);
  const Color skinDark = lerpColor(skin, BLACK, 0.35f);
  const Vector2 f = zombie.facing;
  const Vector2 side = {-f.y, f.x};
  const float wobble = std::sin(zombie.walkPhase) * 0.03f;
  const float lunge = zombie.attackAnim / 0.2f * 0.12f;
  const Vector2 world = {zombie.position.x + side.x * wobble + f.x * lunge,
                         zombie.position.y + side.y * wobble + f.y * lunge};
  const Vector2 p = this->toScreen(world);
  // Mimo obrazovku nekreslit (při tisících zombíků to hodně ušetří).
  if (p.x < -t || p.y < -t || p.x > GetScreenWidth() + t || p.y > GetScreenHeight() + t)
    return;
  if (zombie.riseAnim > 0.0f)
  {
    // Vylézá ze země: hromádka hlíny a zombík roste.
    DrawEllipse(static_cast<int>(p.x), static_cast<int>(p.y + 0.1f * t), 0.28f * t, 0.12f * t,
                Fade(Color{86, 64, 40, 255}, zombie.riseAnim));
    t *= 1.0f - zombie.riseAnim * 0.7f;
  }

  DrawEllipse(static_cast<int>(p.x), static_cast<int>(p.y + 0.2f * t), 0.21f * t, 0.065f * t, Color{0, 0, 0, 80});

  // Nohy (šourají se střídavě).
  for (int k = -1; k <= 1; k += 2)
  {
    const float stride = std::sin(zombie.walkPhase) * 0.1f * k;
    const Vector2 foot = add(add(p, side, k * 0.08f * t), f, stride * t);
    drawFastCircle(foot, 0.065f * t, Color{44, 40, 50, 255});
  }

  // Natažené ruce.
  const float armSwing = std::sin(zombie.walkPhase * 0.5f) * 0.04f;
  for (int k = -1; k <= 1; k += 2)
  {
    const Vector2 shoulder = add(p, side, k * 0.13f * t);
    const float reach = 0.3f + armSwing * k + lunge;
    const Vector2 hand = add(shoulder, f, reach * t);
    DrawLineEx(shoulder, hand, 0.075f * t, skinDark);
    DrawLineEx(shoulder, hand, 0.055f * t, skin);
    drawFastCircle(hand, 0.04f * t, skin);
  }

  // Trup s roztrhanou košilí.
  drawFastCircle(p, 0.185f * t, Color{30, 26, 34, 255});
  drawFastCircle(p, 0.17f * t, shirt);
  drawFastCircle(add(add(p, side, 0.08f * t), f, -0.06f * t), 0.045f * t, skinDark);
  drawFastCircle(add(add(p, side, -0.09f * t), f, 0.03f * t), 0.03f * t, lerpColor(shirt, BLACK, 0.4f));

  // Hlava se svítícíma očima.
  const Vector2 head = add(p, f, 0.04f * t);
  if (small)
  {
    // Černá kápě: špička vzadu, uvnitř tmavý obličej.
    const Vector2 tip = add(head, f, -0.24f * t);
    DrawTriangle(add(head, side, 0.12f * t), tip, add(head, side, -0.12f * t), Color{14, 14, 16, 255});
    DrawTriangle(add(head, side, -0.12f * t), tip, add(head, side, 0.12f * t), Color{14, 14, 16, 255});
    drawFastCircle(head, 0.14f * t, Color{14, 14, 16, 255});
    drawFastCircle(head, 0.125f * t, Color{30, 30, 34, 255});
    drawFastCircle(add(head, f, 0.04f * t), 0.075f * t, Color{8, 8, 10, 255});
  }
  else
  {
    drawFastCircle(head, 0.125f * t, skinDark);
    drawFastCircle(head, 0.11f * t, skin);
    drawFastCircle(add(head, f, -0.04f * t), 0.06f * t, Fade(Color{40, 50, 30, 255}, 0.5f));
  }
  for (int k = -1; k <= 1; k += 2)
  {
    const Vector2 eye = add(add(head, f, 0.06f * t), side, k * 0.045f * t);
    drawFastCircle(eye, 0.035f * t, Color{255, 40, 20, 70});
    drawFastCircle(eye, 0.02f * t, Color{255, 70, 40, 255});
  }

  if (zombie.hitFlash > 0.0f)
    drawFastCircle(p, 0.2f * t, Color{255, 255, 255, static_cast<unsigned char>(zombie.hitFlash / 0.12f * 170)});
}

void Game::drawBullets() const
{
  const float t = this->tileSize();
  for (const Bullet& bullet : this->bullets)
  {
    const Vector2 p = this->toScreen(bullet.position);
    Vector2 back = this->toScreen(bullet.previous);
    const float dx = p.x - back.x;
    const float dy = p.y - back.y;
    const float length = std::hypot(dx, dy);
    if (length > 0.001f)
      back = {p.x - dx / length * 0.3f * t, p.y - dy / length * 0.3f * t};
    if (bullet.rocket)
    {
      const Vector2 tail = {p.x + (back.x - p.x) * 0.6f, p.y + (back.y - p.y) * 0.6f};
      DrawCircleV(tail, 0.07f * t, Color{255, 170, 40, 160});
      DrawCircleV(tail, 0.04f * t, Color{255, 240, 180, 255});
      DrawLineEx(tail, p, 0.08f * t, Color{60, 64, 60, 255});
      DrawCircleV(p, 0.045f * t, Color{200, 50, 40, 255});
      continue;
    }
    if (bullet.sniper)
    {
      // Rychlá střela s dlouhou světlou stopou.
      const Vector2 tail = {p.x + (back.x - p.x) * 2.0f, p.y + (back.y - p.y) * 2.0f};
      DrawLineEx(tail, p, 0.04f * t, Color{200, 230, 255, 70});
      DrawLineEx(tail, p, 0.016f * t, Color{240, 250, 255, 230});
      continue;
    }
    DrawLineEx(back, p, 0.05f * t, Color{255, 200, 90, 70});
    DrawLineEx(back, p, 0.022f * t, Color{255, 235, 160, 200});
    DrawCircleV(p, 0.03f * t, Color{255, 250, 220, 255});
  }
}

void Game::drawParticles() const
{
  const float t = this->tileSize();
  for (const Particle& particle : this->particles)
  {
    const float f = particle.age / particle.life;
    Color color = particle.color;
    color.a = static_cast<unsigned char>(color.a * (1.0f - f));
    DrawCircleV(this->toScreen(particle.position), particle.size * t * (1.0f + f * particle.grow), color);
  }
}

void Game::drawCoinPopups() const
{
  const float t = this->tileSize();
  for (const CoinPopup& popup : this->coinPopups)
  {
    const float alpha = std::clamp(1.0f - popup.age * popup.age, 0.0f, 1.0f);
    const float scale = 1.0f + 0.3f * std::max(0.0f, 1.0f - popup.age * 5.0f);
    const Vector2 p = this->toScreen({popup.position.x, popup.position.y - popup.age * 0.6f});
    const float radius = 0.13f * t * scale;
    if (popup.earnings)
      drawEarningsCoin({p.x - radius * 0.9f, p.y}, radius, alpha);
    else
      drawCoin({p.x - radius * 0.9f, p.y}, radius, alpha);
    const Vector2 textPosition = {p.x + radius * 0.4f, p.y - gui::BOLD_FONT_SIZE * 0.5f};
    const char* amount = TextFormat("+%d", popup.amount);
    DrawTextEx(gui::boldFont(), amount, {textPosition.x + 1, textPosition.y + 2}, gui::BOLD_FONT_SIZE, 0.0f,
               Fade(BLACK, alpha * 0.8f));
    DrawTextEx(gui::boldFont(), amount, textPosition, gui::BOLD_FONT_SIZE, 0.0f,
               Fade(popup.earnings ? EARN_LIGHT : COIN_LIGHT, alpha));
  }
}

void Game::drawHealthBar(Vector2 worldCenter, float worldWidth, float hp, float maxHp) const
{
  const float t = this->tileSize();
  const Vector2 c = this->toScreen(worldCenter);
  const float width = worldWidth * t;
  const float height = std::max(6.0f, 0.075f * t);
  const Rectangle back = {c.x - width / 2, c.y - height / 2, width, height};
  DrawRectangleRec({back.x - 2, back.y - 2, back.width + 4, back.height + 4}, Color{15, 15, 15, 230});
  DrawRectangleRec(back, Color{70, 20, 20, 255});
  const float ratio = std::clamp(hp / maxHp, 0.0f, 1.0f);
  const Color fill = ratio > 0.5f ? Color{90, 200, 70, 255} : (ratio > 0.25f ? Color{230, 190, 50, 255} : DANGER);
  DrawRectangleRec({back.x, back.y, back.width * ratio, back.height}, fill);
  DrawRectangleRec({back.x, back.y, back.width * ratio, back.height * 0.35f}, Fade(WHITE, 0.25f));
}

void Game::drawVignette() const
{
  const int w = GetScreenWidth();
  const int h = GetScreenHeight();
  const int band = h / 5;
  const Color dark = {0, 0, 0, 110};
  const Color clear = {0, 0, 0, 0};
  DrawRectangleGradientV(0, 0, w, band, dark, clear);
  DrawRectangleGradientV(0, h - band, w, band, clear, dark);
  DrawRectangleGradientH(0, 0, band, h, dark, clear);
  DrawRectangleGradientH(w - band, 0, band, h, clear, dark);
}

// ---------- HUD ----------

void Game::drawHud() const
{
  const float contentHeight = 5 * LINE_HEIGHT;
  const Rectangle panel = {16, 16, 340, panelHeightFor(contentHeight)};
  const Rectangle inner = gui::drawPanel(panel, "Základna");
  const float x = inner.x + CONTENT_PADDING;
  float y = inner.y + CONTENT_PADDING;
  char text[96];

  drawCoin({x + 10, y + 12}, 10);
  std::snprintf(text, sizeof(text), "Zlato: %d", this->gold);
  drawLabel(text, {x + 28, y}, COIN_LIGHT);
  y += LINE_HEIGHT;

  drawHeart({x + 10, y + 12}, 20, HEART);
  std::snprintf(text, sizeof(text), "Životy domečku: %d/%d", this->baseHp, this->baseMaxHp);
  drawLabel(text, {x + 28, y});
  y += LINE_HEIGHT;

  char timeLeft[32];
  if (this->betweenWaves && this->wave < WAVE_COUNT)
  {
    // Klid před další vlnou.
    const WaveInfo& next = WAVES[this->wave];
    formatTime(timeLeft, sizeof(timeLeft), std::max(0.0f, this->nextWaveTime - this->time) + 0.999f);
    if (this->wave == 0)
      std::snprintf(text, sizeof(text), "Příprava: ještě %s", timeLeft);
    else
      std::snprintf(text, sizeof(text), "Klid: další vlna za %s", timeLeft);
    drawLabel(text, {x, y});
    y += LINE_HEIGHT;
    std::snprintf(text, sizeof(text), "%d. vlna: %d %s", this->wave + 1, waveTotal(next),
                  zombiesWord(waveTotal(next)));
  }
  else
  {
    const WaveInfo& info = WAVES[this->wave - 1];
    formatTime(timeLeft, sizeof(timeLeft), std::max(0.0f, this->waveStartTime + info.duration - this->time) + 0.999f);
    std::snprintf(text, sizeof(text), "Vlna %d z %d  ·  zbývá %s", this->wave, WAVE_COUNT, timeLeft);
    drawLabel(text, {x, y});
    y += LINE_HEIGHT;
    std::snprintf(text, sizeof(text), "Přijde ještě %d z %d zombíků", waveTotal(info) - this->waveSpawned,
                  waveTotal(info));
  }
  drawLabel(text, {x, y}, Color{255, 170, 150, 255});
  y += LINE_HEIGHT;

  std::snprintf(text, sizeof(text), "Zabito: %d (výdělky +%d)", this->kills, this->earnedThisRun);
  drawLabel(text, {x, y}, gui::color::textDim);

  char timeText[32];
  formatTime(timeText, sizeof(timeText), this->time);
  const Vector2 size = MeasureTextEx(gui::boldFont(), timeText, gui::BOLD_FONT_SIZE, 0.0f);
  drawLabel(timeText, {GetScreenWidth() - size.x - 20, 20});
}

void Game::drawHeroBar() const
{
  const Rectangle bar = this->heroBarRect();
  const float s = heroSlotSize();

  // Rámeček lišty.
  DrawRectangleRec({bar.x + 4, bar.y + 6, bar.width, bar.height}, Color{0, 0, 0, 100});
  DrawRectangleRec(bar, gui::color::edgeDark);
  DrawRectangleRec({bar.x + 2, bar.y + 2, bar.width - 4, bar.height - 4}, gui::color::panel);
  DrawRectangleRec({bar.x + 2, bar.y + 2, bar.width - 4, 2}, gui::color::edgeLight);

  const Vector2 mouse = GetMousePosition();
  for (int i = 0; i < HERO_SLOT_COUNT; ++i)
  {
    const Rectangle r = this->heroSlotRect(i);
    const bool hover = this->screen == Screen::Playing && CheckCollisionPointRec(mouse, r);
    const bool selected = this->selectedHero == i;
    const bool exists = i < UNIT_TYPE_COUNT;
    const UnitType type = static_cast<UnitType>(exists ? i : 0);

    DrawRectangleRec(r, gui::color::edgeDark);
    const Rectangle inner = {r.x + 2, r.y + 2, r.width - 4, r.height - 4};
    const Vector2 iconCenter = {inner.x + inner.height * 0.42f, inner.y + inner.height * 0.5f};
    const float statsX = inner.x + inner.height * 0.82f;
    const float smallSize = 14.0f;
    const int heroLevel = exists ? this->getHeroBuildLevel(type) : 1;
    auto drawStats = [&](const UnitInfo& info, Color color) {
      const float lineY = inner.y + 21;
      const float step = smallSize + 1;
      const int k = heroLevel - 1;
      DrawTextEx(gui::regularFont(), TextFormat("%d %s", info.hp[k], livesWord(info.hp[k])), {statsX, lineY},
                 smallSize, 0.0f, color);
      DrawTextEx(gui::regularFont(), TextFormat("zranění %g", static_cast<double>(info.damage[k])),
                 {statsX, lineY + step}, smallSize, 0.0f, color);
      DrawTextEx(gui::regularFont(), TextFormat("střílí za %g s", static_cast<double>(info.attackInterval[k])),
                 {statsX, lineY + 2 * step}, smallSize, 0.0f, color);
    };
    if (!exists || !this->isUnlocked(type))
    {
      DrawRectangleRec(inner, Color{34, 33, 33, 255});
      const Color dim = {110, 108, 104, 255};
      if (exists)
      {
        drawPadlock(iconCenter, s * 0.42f, Color{90, 88, 85, 255});
        drawStats(unitInfo(type), dim);
      }
      else
        drawPadlock({inner.x + inner.width / 2, inner.y + inner.height * 0.42f}, s * 0.42f, Color{90, 88, 85, 255});
      drawFittedCentered(gui::regularFont(), exists ? unitInfo(type).name : "???",
                         {inner.x + inner.width / 2, inner.y + inner.height - 12}, gui::REGULAR_FONT_SIZE,
                         inner.width - 8, dim);
      continue;
    }
    const UnitInfo& hero = unitInfo(type);

    const Color top = selected ? Color{120, 84, 34, 255} : (hover ? Color{76, 74, 72, 255} : Color{62, 61, 60, 255});
    const Color bottom = selected ? Color{70, 48, 18, 255} : Color{42, 41, 41, 255};
    DrawRectangleGradientV(static_cast<int>(inner.x), static_cast<int>(inner.y), static_cast<int>(inner.width),
                           static_cast<int>(inner.height), top, bottom);

    Soldier icon;
    icon.type = type;
    icon.level = heroLevel;  // 2. úroveň má odznáček s číslem
    icon.aimAngle = -PI / 4;
    drawUnit(iconCenter, s * 0.8f, icon, 1.0f);
    drawStats(hero, Color{220, 218, 214, 255});

    // Číslo klávesy, cíl nově stavěných a cena.
    drawLabel(TextFormat("%d", i + 1), {inner.x + 5, inner.y + 2}, gui::color::textDim, &gui::regularFont(),
              gui::REGULAR_FONT_SIZE);
    drawTargetIcon({inner.x + 25, inner.y + 12}, 8.0f, this->getHeroTarget(type));
    const int heroCost = unitBuildCost(type, heroLevel);
    const bool affordable = this->gold >= heroCost;
    const char* cost = TextFormat("%d", heroCost);
    const Vector2 costSize = MeasureTextEx(gui::boldFont(), cost, gui::BOLD_FONT_SIZE, 0.0f);
    drawLabel(cost, {inner.x + inner.width - costSize.x - 6, inner.y + 1}, affordable ? COIN_LIGHT : DANGER);
    drawCoin({inner.x + inner.width - costSize.x - 17, inner.y + 13}, 8);

    drawFittedCentered(gui::boldFont(), hero.name, {inner.x + inner.width / 2, inner.y + inner.height - 12},
                       gui::REGULAR_FONT_SIZE + 2, inner.width - 8, gui::color::text);

    if (selected)
    {
      const float pulse = 0.5f + 0.5f * std::sin(static_cast<float>(GetTime()) * 5.0f);
      DrawRectangleLinesEx({r.x - 2, r.y - 2, r.width + 4, r.height + 4}, 3.0f, Fade(ACCENT, 0.7f + 0.3f * pulse));
    }
    else if (hover)
      DrawRectangleLinesEx(r, 2.0f, Color{200, 198, 194, 255});
  }

  // Rámeček se zlatem vlevo od lišty.
  {
    const float boxWidth = std::max(130.0f, s * 1.4f);
    const Rectangle box = {bar.x - boxWidth - 10, bar.y, boxWidth, bar.height};
    DrawRectangleRec({box.x + 4, box.y + 6, box.width, box.height}, Color{0, 0, 0, 100});
    DrawRectangleRec(box, gui::color::edgeDark);
    DrawRectangleRec({box.x + 2, box.y + 2, box.width - 4, box.height - 4}, gui::color::panel);
    DrawRectangleRec({box.x + 2, box.y + 2, box.width - 4, 2}, gui::color::edgeLight);
    const Rectangle inner = {box.x + HERO_BAR_PADDING, box.y + HERO_BAR_PADDING, box.width - 2 * HERO_BAR_PADDING,
                             box.height - 2 * HERO_BAR_PADDING};
    DrawRectangleRec(inner, gui::color::edgeDark);
    DrawRectangleGradientV(static_cast<int>(inner.x + 2), static_cast<int>(inner.y + 2),
                           static_cast<int>(inner.width - 4), static_cast<int>(inner.height - 4),
                           Color{62, 61, 60, 255}, Color{42, 41, 41, 255});
    gui::drawTextCentered(gui::regularFont(), "Zlato", {inner.x + inner.width / 2, inner.y + 14},
                          gui::REGULAR_FONT_SIZE, gui::color::textDim);
    const char* amount = TextFormat("%d", this->gold);
    const float amountSize = std::min(44.0f, inner.height * 0.5f);
    const Vector2 amountMeasure = MeasureTextEx(gui::titleFont(), amount, amountSize, 0.0f);
    const float coinRadius = amountSize * 0.32f;
    const float rowWidth = coinRadius * 2 + 8 + amountMeasure.x;
    const float rowX = inner.x + (inner.width - rowWidth) / 2;
    const float rowY = inner.y + inner.height * 0.6f;
    drawCoin({rowX + coinRadius, rowY}, coinRadius);
    const Vector2 amountPosition = {rowX + coinRadius * 2 + 8, rowY - amountMeasure.y / 2};
    DrawTextEx(gui::titleFont(), amount, {amountPosition.x + 1, amountPosition.y + 2}, amountSize, 0.0f, BLACK);
    DrawTextEx(gui::titleFont(), amount, amountPosition, amountSize, 0.0f, COIN_LIGHT);
  }

  // Tlačítko 2× vpravo od lišty.
  if (this->isSpeedUnlocked())
  {
    const Rectangle box = this->speedButtonRect();
    const bool hover = this->screen == Screen::Playing && CheckCollisionPointRec(mouse, box);
    DrawRectangleRec({box.x + 4, box.y + 6, box.width, box.height}, Color{0, 0, 0, 100});
    DrawRectangleRec(box, gui::color::edgeDark);
    DrawRectangleRec({box.x + 2, box.y + 2, box.width - 4, box.height - 4}, gui::color::panel);
    const Rectangle inner = {box.x + HERO_BAR_PADDING, box.y + HERO_BAR_PADDING, box.width - 2 * HERO_BAR_PADDING,
                             box.height - 2 * HERO_BAR_PADDING};
    DrawRectangleRec(inner, gui::color::edgeDark);
    const Color top = this->fast ? Color{120, 84, 34, 255} : (hover ? Color{76, 74, 72, 255} : Color{62, 61, 60, 255});
    const Color bottom = this->fast ? Color{70, 48, 18, 255} : Color{42, 41, 41, 255};
    DrawRectangleGradientV(static_cast<int>(inner.x + 2), static_cast<int>(inner.y + 2),
                           static_cast<int>(inner.width - 4), static_cast<int>(inner.height - 4), top, bottom);
    const float size = std::min(48.0f, inner.height * 0.5f);
    gui::drawTextCentered(gui::titleFont(), "2×", {inner.x + inner.width / 2 + 1, inner.y + inner.height * 0.42f + 2},
                          size, BLACK);
    gui::drawTextCentered(gui::titleFont(), "2×", {inner.x + inner.width / 2, inner.y + inner.height * 0.42f}, size,
                          this->fast ? COIN_LIGHT : gui::color::text);
    gui::drawTextCentered(gui::regularFont(), this->fast ? "zapnuto" : "vypnuto",
                          {inner.x + inner.width / 2, inner.y + inner.height - 14}, gui::REGULAR_FONT_SIZE,
                          this->fast ? COIN_LIGHT : gui::color::textDim);
    if (this->fast)
    {
      const float pulse = 0.5f + 0.5f * std::sin(static_cast<float>(GetTime()) * 5.0f);
      DrawRectangleLinesEx({box.x - 2, box.y - 2, box.width + 4, box.height + 4}, 3.0f, Fade(ACCENT, 0.6f + 0.4f * pulse));
    }
    else if (hover)
      DrawRectangleLinesEx(box, 2.0f, Color{200, 198, 194, 255});
  }

  // Nápověda nad lištou.
  const char* hint =
    this->selectedBuilding >= 0
      ? "Klikej na volná políčka a stav budovu  ·  pravé tlačítko nebo Esc = zrušit výběr"
      : this->selectedHero >= 0
          ? "Klikej na volná políčka, nebo rovnou na stejného hrdinu 1. úrovně  ·  pravé tlačítko nebo Esc = zrušit výběr"
          : "Vyber hrdinu (1, 2, 3) nebo budovu (Q, E)  ·  hrdiny přetahuj, dva stejné spoj  ·  pravé tlačítko = prodej, cíl, úroveň  ·  mapa: táhni / W A S D";
  const Vector2 hintSize = MeasureTextEx(gui::regularFont(), hint, gui::REGULAR_FONT_SIZE, 0.0f);
  drawLabel(hint, {(GetScreenWidth() - hintSize.x) / 2, this->buildingBarRect().y - hintSize.y - 8}, gui::color::text,
            &gui::regularFont(), gui::REGULAR_FONT_SIZE);
}

// „3“ nebo „3,1“ (zombíci můžou mít necelé životy po zásahu za 1,9).
static const char* formatHp(float value)
{
  const float rounded = std::round(value * 10.0f) / 10.0f;
  if (std::fabs(rounded - std::round(rounded)) < 0.05f)
    return TextFormat("%d", static_cast<int>(std::round(rounded)));
  const int whole = static_cast<int>(rounded);
  const int tenth = static_cast<int>(std::round((rounded - whole) * 10.0f));
  return TextFormat("%d,%d", whole, tenth);
}

void Game::drawHpLabel(Vector2 worldCenter, float hp, float maxHp, bool enemy) const
{
  const float t = this->tileSize();
  const Vector2 center = this->toScreen(worldCenter);
  if (center.x < -t || center.y < -t || center.x > GetScreenWidth() + t || center.y > GetScreenHeight() + t)
    return;  // mimo obrazovku
  const float width = (enemy ? 0.56f : 0.62f) * t;
  const float height = std::max(12.0f, 0.17f * t);
  const Rectangle back = {center.x - width / 2, center.y - height / 2, width, height};
  const float ratio = std::clamp(hp / maxHp, 0.0f, 1.0f);
  // Hrdinové a budovy zeleně (při málo životech žlutě/červeně), zombíci vždy červeně.
  const Color fill = enemy ? Color{196, 40, 36, 255}
                           : (ratio > 0.5f ? Color{70, 170, 60, 255} : (ratio > 0.25f ? Color{200, 160, 40, 255} : DANGER));
  DrawRectangleRounded({back.x - 2, back.y - 2, back.width + 4, back.height + 4}, 0.4f, 3, Color{15, 12, 10, 225});
  DrawRectangleRounded(back, 0.4f, 3, enemy ? Color{56, 20, 18, 255} : Color{40, 30, 26, 255});
  if (ratio > 0.0f)
    DrawRectangleRounded({back.x, back.y, back.width * ratio, back.height}, 0.4f, 3, fill);
  char hpText[16];
  std::snprintf(hpText, sizeof(hpText), "%s", formatHp(hp));
  const char* label = TextFormat("%s/%s", hpText, formatHp(maxHp));
  gui::drawTextCentered(gui::boldFont(), label, {center.x + 1, center.y + 2}, height * 0.95f, BLACK);
  gui::drawTextCentered(gui::boldFont(), label, {center.x, center.y + 1}, height * 0.95f, WHITE);
}

void Game::drawBuildingBar() const
{
  const Rectangle bar = this->buildingBarRect();
  const float h = buildingSlotHeight();

  DrawRectangleRec({bar.x + 4, bar.y + 6, bar.width, bar.height}, Color{0, 0, 0, 100});
  DrawRectangleRec(bar, gui::color::edgeDark);
  DrawRectangleRec({bar.x + 2, bar.y + 2, bar.width - 4, bar.height - 4}, gui::color::panel);
  DrawRectangleRec({bar.x + 2, bar.y + 2, bar.width - 4, 2}, gui::color::edgeLight);

  const Vector2 mouse = GetMousePosition();
  for (int i = 0; i < BUILDING_SLOT_COUNT; ++i)
  {
    const Rectangle r = this->buildingSlotRect(i);
    const bool hover = this->screen == Screen::Playing && CheckCollisionPointRec(mouse, r);
    const bool selected = this->selectedBuilding == i;
    DrawRectangleRec(r, gui::color::edgeDark);
    const Rectangle inner = {r.x + 2, r.y + 2, r.width - 4, r.height - 4};

    if (i >= BUILDING_TYPE_COUNT || !this->isBuildingUnlocked(static_cast<BuildingType>(i)))
    {
      DrawRectangleRec(inner, Color{34, 33, 33, 255});
      drawPadlock({inner.x + inner.width / 2, inner.y + inner.height * 0.42f}, h * 0.42f, Color{90, 88, 85, 255});
      const char* name = i < BUILDING_TYPE_COUNT ? buildingInfo(static_cast<BuildingType>(i)).shortName : "???";
      drawFittedCentered(gui::regularFont(), name, {inner.x + inner.width / 2, inner.y + inner.height - 11},
                         gui::REGULAR_FONT_SIZE, inner.width - 8, Color{110, 108, 104, 255});
      continue;
    }

    const BuildingType type = static_cast<BuildingType>(i);
    const BuildingInfo& kind = buildingInfo(type);
    const int level = this->getBuildLevel(type);
    const BuildingLevel& info = buildingLevel(type, level);
    const Color top = selected ? Color{120, 84, 34, 255} : (hover ? Color{76, 74, 72, 255} : Color{62, 61, 60, 255});
    const Color bottom = selected ? Color{70, 48, 18, 255} : Color{42, 41, 41, 255};
    DrawRectangleGradientV(static_cast<int>(inner.x), static_cast<int>(inner.y), static_cast<int>(inner.width),
                           static_cast<int>(inner.height), top, bottom);

    drawBuildingIcon({inner.x + inner.height * 0.45f, inner.y + inner.height * 0.52f}, h * 0.75f, type, 0.0f, 1.0f,
                     level);
    const float statsX = inner.x + inner.height * 0.9f;
    const float small = 14.0f;
    DrawTextEx(gui::regularFont(), TextFormat("%d %s", info.hp, livesWord(info.hp)), {statsX, inner.y + 20}, small,
               0.0f, Color{220, 218, 214, 255});
    DrawTextEx(gui::regularFont(), TextFormat("+%d za %g s", info.goldPerTick, static_cast<double>(info.interval)),
               {statsX, inner.y + 20 + small + 1}, small, 0.0f, kind.longTerm ? EARN_LIGHT : Color{220, 218, 214, 255});
    if (kind.levelCount > 1)
    {
      // Úroveň jako kolečko s číslem na obrázku budovy.
      const Vector2 badge = {inner.x + inner.height * 0.75f, inner.y + inner.height * 0.62f};
      DrawCircleV(badge, 9.0f, Color{30, 22, 10, 255});
      DrawCircleV(badge, 7.5f, level > 1 ? COIN_GOLD : Color{150, 146, 140, 255});
      gui::drawTextCentered(gui::boldFont(), TextFormat("%d", level), {badge.x, badge.y}, 14.0f, BLACK);
    }

    drawLabel(BUILDING_KEY_NAMES[i], {inner.x + 5, inner.y + 2}, gui::color::textDim, &gui::regularFont(),
              gui::REGULAR_FONT_SIZE);
    const bool affordable = this->gold >= info.cost;
    const char* cost = TextFormat("%d", info.cost);
    const Vector2 costSize = MeasureTextEx(gui::boldFont(), cost, gui::BOLD_FONT_SIZE, 0.0f);
    drawLabel(cost, {inner.x + inner.width - costSize.x - 6, inner.y + 1}, affordable ? COIN_LIGHT : DANGER);
    drawCoin({inner.x + inner.width - costSize.x - 17, inner.y + 13}, 8);
    drawFittedCentered(gui::boldFont(), kind.shortName, {inner.x + inner.width / 2, inner.y + inner.height - 11},
                       gui::REGULAR_FONT_SIZE + 1, inner.width - 8, gui::color::text);

    if (selected)
    {
      const float pulse = 0.5f + 0.5f * std::sin(static_cast<float>(GetTime()) * 5.0f);
      DrawRectangleLinesEx({r.x - 2, r.y - 2, r.width + 4, r.height + 4}, 3.0f, Fade(ACCENT, 0.7f + 0.3f * pulse));
    }
    else if (hover)
      DrawRectangleLinesEx(r, 2.0f, Color{200, 198, 194, 255});
  }
}

void drawBuildingIcon(Vector2 c, float t, BuildingType type, float progress, float alpha, int level)
{
  auto f = [&](Color color) { return Fade(color, alpha * color.a / 255.0f); };
  DrawEllipse(static_cast<int>(c.x), static_cast<int>(c.y + 0.34f * t), 0.4f * t, 0.09f * t, f(Color{0, 0, 0, 70}));

  // Kamenný základ a stěny z prken.
  DrawRectangleRec({c.x - 0.36f * t, c.y + 0.22f * t, 0.72f * t, 0.12f * t}, f(STONE_DARK));
  DrawRectangleRec({c.x - 0.34f * t, c.y + 0.23f * t, 0.68f * t, 0.09f * t}, f(STONE));
  const Rectangle walls = {c.x - 0.31f * t, c.y - 0.14f * t, 0.62f * t, 0.37f * t};
  const bool longTerm = buildingInfo(type).longTerm;  // dlouhodobá: kamenné stěny a fialová střecha
  DrawRectangleRec(walls, f(longTerm ? Color{150, 146, 150, 255} : Color{168, 122, 70, 255}));
  if (longTerm)
    for (float y = walls.y + 0.09f * t; y < walls.y + walls.height; y += 0.09f * t)
      DrawLineEx({walls.x, y}, {walls.x + walls.width, y}, 1.5f, f(Color{104, 100, 106, 255}));
  else
    for (float x = walls.x + 0.1f * t; x < walls.x + walls.width; x += 0.1f * t)
      DrawLineEx({x, walls.y}, {x, walls.y + walls.height}, 1.5f, f(Color{120, 84, 44, 255}));
  DrawRectangleLinesEx(walls, 2.0f, f(WOOD_OUTLINE));

  // Zelená střecha.
  const Vector2 top = {c.x, c.y - 0.46f * t};
  const Vector2 left = {c.x - 0.42f * t, c.y - 0.1f * t};
  const Vector2 right = {c.x + 0.42f * t, c.y - 0.1f * t};
  DrawTriangle({top.x, top.y - 2}, {left.x - 3, left.y + 2}, {right.x + 3, right.y + 2}, f(WOOD_OUTLINE));
  const bool better = level >= 2;  // lepší vydělávárna: červená střecha se zlatým lemem
  DrawTriangle(top, left, right,
               f(longTerm ? Color{98, 62, 150, 255} : (better ? Color{150, 52, 40, 255} : Color{58, 112, 92, 255})));
  DrawLineEx(top, left, 3.0f,
             f(longTerm ? Color{140, 100, 196, 255} : (better ? COIN_GOLD : Color{86, 150, 124, 255})));
  if (better)
    DrawLineEx(top, right, 3.0f, f(COIN_GOLD));

  // Zlatá mince na průčelí a kolem ní kroužek, jak se blíží další výdělek.
  const Vector2 emblem = {c.x, c.y + 0.05f * t};
  const float r = (level >= 2 ? 0.15f : 0.13f) * t;
  DrawCircleV(emblem, r * 1.45f, f(Color{40, 30, 20, 220}));
  if (progress > 0.0f)
    DrawRing(emblem, r * 1.15f, r * 1.42f, -90.0f, -90.0f + 360.0f * std::clamp(progress, 0.0f, 1.0f), 32,
             f(longTerm ? EARN_LIGHT : COIN_LIGHT));
  if (longTerm)
    drawEarningsCoin(emblem, r, alpha);
  else
    drawCoin(emblem, r, alpha);
}

void Game::drawTooltip() const
{
  const Vector2 mouse = GetMousePosition();
  if (this->isMouseOverHeroBar())
  {
    for (int i = 0; i < BUILDING_SLOT_COUNT; ++i)
      if (CheckCollisionPointRec(mouse, this->buildingSlotRect(i)))
      {
        if (i >= BUILDING_TYPE_COUNT)
          drawBubble("Zamčeno: brzy nová budova", Color{110, 108, 104, 255}, false);
        else
        {
          const BuildingType type = static_cast<BuildingType>(i);
          const BuildingInfo& kind = buildingInfo(type);
          const BuildingLevel& info = buildingLevel(type, this->getBuildLevel(type));
          if (this->isBuildingUnlocked(type))
            drawBubble(TextFormat("%s: %d zlaťáků  ·  %d %s  ·  vydělá %d %s %s %g s%s%s", kind.name, info.cost,
                                  info.hp, livesWord(info.hp), info.goldPerTick, incomeWord(kind, info.goldPerTick),
                                  everyWord(info.interval), static_cast<double>(info.interval),
                                  kind.longTerm ? " (na vylepšení v menu)" : "",
                                  buildingUnlockedLevel(this->persistent, type) > 1
                                    ? "  ·  pravé tlačítko = vybrat úroveň"
                                    : "  ·  nejde přesouvat"),
                       ACCENT, true);
          else
            drawBubble(TextFormat("%s: odemkni v menu Budovy za %d výdělků", kind.name, kind.levels[0].shopPrice),
                       Color{110, 108, 104, 255}, false);
        }
      }
    for (int i = 0; i < HERO_SLOT_COUNT; ++i)
      if (CheckCollisionPointRec(mouse, this->heroSlotRect(i)))
      {
        if (i >= UNIT_TYPE_COUNT)
          drawBubble("Zamčeno: brzy nový hrdina", Color{110, 108, 104, 255}, false);
        else
        {
          const UnitType type = static_cast<UnitType>(i);
          const UnitInfo& info = unitInfo(type);
          if (this->isUnlocked(type))
            drawBubble(TextFormat("%s: %d zlaťáků  ·  zranění %g  ·  střílí každé %g s  ·  dosah %d  ·  cíl: %s "
                                  "(pravé tlačítko = změnit)",
                                  info.name, info.cost, static_cast<double>(info.damage[0]),
                                  static_cast<double>(info.attackInterval[0]), info.range,
                                  targetName(this->getHeroTarget(type))),
                       ACCENT, true);
          else
            drawBubble(TextFormat("%s: odemkni v menu Hrdinové za %d výdělků", info.name, info.shopPrice),
                       Color{110, 108, 104, 255}, false);
        }
      }
    return;
  }

  const Tile hovered = this->tileUnderMouse();
  if (hovered.x == 0 && hovered.y == 0 && this->selectedHero < 0 && this->selectedBuilding < 0 && !this->dragging)
  {
    drawBubble(TextFormat("Domeček (základna) %d. úrovně  ·  životy %d/%d  ·  vydělá %d %s každé %g s  ·  když padne, "
                          "prohraješ  ·  vylepšuje se v menu Budovy",
                          this->houseLevel, this->baseHp, this->baseMaxHp, this->goldPerTick, goldWord(this->goldPerTick),
                          static_cast<double>(this->goldInterval)),
               Color{200, 198, 194, 255}, false);
    return;
  }
  if (!isBuildTile(hovered))
    return;

  if (this->dragging)
  {
    if (hovered == this->dragFrom)
      return;
    const Soldier* held = this->soldierAt(this->dragFrom);
    if (!held)
      return;
    if (this->isTileFree(hovered))
      drawBubble("Přesunout sem", ACCENT, false);
    else if (this->canMerge(this->dragFrom, hovered))
      drawBubble(TextFormat("Spojit: %s %d. úrovně (zranění %g)", unitInfo(held->type).name, held->level + 1,
                            static_cast<double>(unitDamage(held->type, held->level + 1))),
                 MERGE, false, Color{200, 255, 180, 255});
    else
      drawBubble("Tady spojit nejde", DANGER, false, Color{255, 160, 150, 255});
    return;
  }

  if (this->selectedBuilding >= 0)
  {
    const BuildingType type = static_cast<BuildingType>(this->selectedBuilding);
    const BuildingLevel& info = buildingLevel(type, this->getBuildLevel(type));
    if (!this->canBuyBuilding(type, hovered))
      return;
    const bool canAfford = this->gold >= info.cost;
    drawBubble(TextFormat(canAfford ? "%s: %d" : "%s: %d (málo zlata)", buildingInfo(type).name, info.cost),
               canAfford ? ACCENT : DANGER,
               true, canAfford ? gui::color::text : Color{255, 160, 150, 255});
    return;
  }

  if (const Building* building = this->buildingAt(hovered))
  {
    const BuildingInfo& kind = buildingInfo(building->type);
    const BuildingLevel& info = buildingLevel(building->type, building->level);
    drawBubble(TextFormat("%s%s  ·  životy %d/%d  ·  vydělá %d %s %s %g s%s  ·  další za %d s  ·  nejde přesouvat",
                          kind.name, kind.levelCount > 1 ? TextFormat(" (%d. úroveň)", building->level) : "",
                          building->hp, info.hp, info.goldPerTick, incomeWord(kind, info.goldPerTick),
                          everyWord(info.interval), static_cast<double>(info.interval),
                          kind.longTerm ? " (na vylepšení v menu)" : "", static_cast<int>(std::ceil(building->timer))),
               Color{200, 198, 194, 255}, false);
    return;
  }

  if (this->selectedHero >= 0)
  {
    const UnitType type = static_cast<UnitType>(this->selectedHero);
    const UnitInfo& info = unitInfo(type);
    const BuyResult buy = this->canBuy(type, hovered);
    if (buy == BuyResult::None)
      return;
    const int level = this->getHeroBuildLevel(type);
    const int cost = unitBuildCost(type, level);
    const bool canAfford = this->gold >= cost;
    const Color textColor = canAfford ? gui::color::text : Color{255, 160, 150, 255};
    const char* name = level > 1 ? TextFormat("%s %d. úrovně", info.name, level) : info.name;
    if (buy == BuyResult::Place)
      drawBubble(TextFormat(canAfford ? "%s: %d" : "%s: %d (málo zlata)", name, cost), canAfford ? ACCENT : DANGER,
                 true, textColor);
    else
      drawBubble(canAfford ? TextFormat("%s: %d  ·  rovnou %d. úroveň", name, cost, level + 1)
                           : TextFormat("%s: %d (málo zlata)", name, cost),
                 canAfford ? MERGE : DANGER, true, textColor);
    return;
  }

  if (const Soldier* soldier = this->soldierAt(hovered))
    drawBubble(TextFormat("%s %d. úrovně  ·  životy %d/%d  ·  zranění %g  ·  střílí každé %g s  ·  dosah %d  ·  cíl: %s",
                          unitInfo(soldier->type).name, soldier->level, soldier->hp, unitMaxHp(soldier->type, soldier->level),
                          static_cast<double>(unitDamage(soldier->type, soldier->level)),
                          static_cast<double>(unitAttackInterval(soldier->type, soldier->level)), unitInfo(soldier->type).range,
                          targetName(soldier->target)),
               Color{200, 198, 194, 255}, false);
}

// ---------- Dialogy ----------

Result Game::drawPauseDialog()
{
  dimScreen();
  const float width = 360.0f;
  const float contentHeight = 2 * BUTTON_HEIGHT + BUTTON_GAP;
  const float height = panelHeightFor(contentHeight);
  const Rectangle panel = {(GetScreenWidth() - width) / 2, (GetScreenHeight() - height) / 2, width, height};
  const Rectangle inner = gui::drawPanel(panel, "Pauza");
  const float x = inner.x + CONTENT_PADDING;
  const float buttonWidth = inner.width - 2 * CONTENT_PADDING;
  float y = inner.y + CONTENT_PADDING;

  if (gui::button({x, y, buttonWidth, BUTTON_HEIGHT}, "Pokračovat"))
    this->screen = Screen::Playing;
  y += BUTTON_HEIGHT + BUTTON_GAP;
  if (gui::button({x, y, buttonWidth, BUTTON_HEIGHT}, "Ukončit hru", gui::ButtonStyle::Danger))
    return Result::BackToMenu;
  return Result::Continue;
}

void Game::drawSellDialog()
{
  const int price = this->sellPriceAt(this->sellTile);
  if (price < 0)
  {
    this->screen = Screen::Playing;
    return;
  }
  char what[96];
  if (const Soldier* soldier = this->soldierAt(this->sellTile))
  {
    if (unitInfo(soldier->type).maxLevel > 1)
      std::snprintf(what, sizeof(what), "%s %d. úrovně", unitInfo(soldier->type).name, soldier->level);
    else
      std::snprintf(what, sizeof(what), "%s", unitInfo(soldier->type).name);
  }
  else
  {
    const Building* building = this->buildingAt(this->sellTile);
    const BuildingInfo& kind = buildingInfo(building->type);
    if (kind.levelCount > 1)
      std::snprintf(what, sizeof(what), "%s (%d. úroveň)", kind.name, building->level);
    else
      std::snprintf(what, sizeof(what), "%s", kind.name);
  }
  const Soldier* hero = this->soldierAt(this->sellTile);

  dimScreen();
  const float width = 480.0f;
  const float targetHeight = hero ? LINE_HEIGHT + BUTTON_HEIGHT + 22 : 0.0f;
  const float contentHeight = targetHeight + 2 * LINE_HEIGHT + 12 + BUTTON_HEIGHT;
  const float height = panelHeightFor(contentHeight);
  const Rectangle panel = {(GetScreenWidth() - width) / 2, (GetScreenHeight() - height) / 2, width, height};
  const Rectangle inner = gui::drawPanel(panel, what);
  const float x = inner.x + CONTENT_PADDING;
  const float buttonWidth = (inner.width - 2 * CONTENT_PADDING - BUTTON_GAP) / 2;
  float y = inner.y + CONTENT_PADDING;
  char text[160];

  if (hero)
  {
    // Na koho střílí: kliknutím se nastaví a okno se zavře.
    drawLabel("Na koho střílí:", {x, y});
    y += LINE_HEIGHT;
    for (int k = 0; k < 2; ++k)
    {
      const TargetMode mode = k == 0 ? TargetMode::Nearest : TargetMode::Dangerous;
      const Rectangle button = {x + k * (buttonWidth + BUTTON_GAP), y, buttonWidth, BUTTON_HEIGHT};
      const bool clicked = gui::button(button, TextFormat("     %s", targetName(mode)));
      drawTargetIcon({button.x + 24, button.y + button.height / 2}, 11.0f, mode);
      if (hero->target == mode)
        DrawRectangleLinesEx({button.x - 3, button.y - 3, button.width + 6, button.height + 6}, 3.0f, ACCENT);
      if (clicked)
      {
        this->setSoldierTarget(this->sellTile, mode);
        this->screen = Screen::Playing;
        return;
      }
    }
    y += BUTTON_HEIGHT + 22;
  }

  drawLabel("Chceš to opravdu prodat?", {x, y});
  y += LINE_HEIGHT;
  drawCoin({x + 10, y + 12}, 10);
  std::snprintf(text, sizeof(text), "%s za %d %s", what, price, goldWord(price));
  drawLabel(text, {x + 28, y}, COIN_LIGHT);
  y += LINE_HEIGHT + 12;

  if (gui::button({x, y, buttonWidth, BUTTON_HEIGHT}, "Ano", gui::ButtonStyle::Danger) ||
      (!this->keyboardBlocked && IsKeyPressed(KEY_ENTER)))
  {
    this->sellAt(this->sellTile);
    this->screen = Screen::Playing;
  }
  else if (gui::button({x + buttonWidth + BUTTON_GAP, y, buttonWidth, BUTTON_HEIGHT}, "Ne"))
    this->screen = Screen::Playing;
}

// Pravé tlačítko na liště: u hrdiny na koho budou střílet nově postavení a jakou úroveň stavět,
// u budovy jakou úroveň stavět.
void Game::drawSlotMenu()
{
  const bool hero = this->slotMenuHero >= 0;
  dimScreen();
  const float width = 560.0f;
  const UnitType heroType = static_cast<UnitType>(hero ? this->slotMenuHero : 0);
  const bool heroLevels = hero && unitInfo(heroType).maxLevel >= 2;
  const int levelOptions = hero ? (heroLevels ? 2 : 0)
                                : buildingInfo(static_cast<BuildingType>(this->slotMenuBuilding)).levelCount;
  float contentHeight = 10 + BUTTON_HEIGHT;  // Zavřít
  if (hero)
    contentHeight += LINE_HEIGHT + BUTTON_HEIGHT + 18;
  if (levelOptions > 0)
    contentHeight += LINE_HEIGHT + levelOptions * (BUTTON_HEIGHT + BUTTON_GAP) - BUTTON_GAP + 8;
  const float height = panelHeightFor(contentHeight);
  const Rectangle panel = {(GetScreenWidth() - width) / 2, (GetScreenHeight() - height) / 2, width, height};
  const char* title = hero ? unitInfo(heroType).name : buildingInfo(static_cast<BuildingType>(this->slotMenuBuilding)).name;
  const Rectangle inner = gui::drawPanel(panel, title);
  const float x = inner.x + CONTENT_PADDING;
  const float buttonWidth = inner.width - 2 * CONTENT_PADDING;
  float y = inner.y + CONTENT_PADDING;
  auto highlight = [](const Rectangle& r) {
    DrawRectangleLinesEx({r.x - 3, r.y - 3, r.width + 6, r.height + 6}, 3.0f, ACCENT);
  };
  auto lockedButton = [](const Rectangle& r, const char* label) {
    DrawRectangleRec(r, Color{34, 33, 33, 255});
    DrawRectangleLinesEx(r, 2.0f, gui::color::edgeDark);
    gui::drawTextCentered(gui::regularFont(), label, {r.x + r.width / 2, r.y + r.height / 2}, gui::REGULAR_FONT_SIZE,
                          Color{120, 118, 114, 255});
  };

  if (hero)
  {
    // Na koho střílí (dvě tlačítka vedle sebe); okno zůstane otevřené.
    drawLabel("Na koho budou střílet nově postavení:", {x, y});
    y += LINE_HEIGHT;
    const float half = (buttonWidth - BUTTON_GAP) / 2;
    for (int k = 0; k < 2; ++k)
    {
      const TargetMode mode = k == 0 ? TargetMode::Nearest : TargetMode::Dangerous;
      const Rectangle button = {x + k * (half + BUTTON_GAP), y, half, BUTTON_HEIGHT};
      if (gui::button(button, TextFormat("     %s", targetName(mode))))
        this->setHeroTarget(heroType, mode);
      drawTargetIcon({button.x + 24, button.y + button.height / 2}, 11.0f, mode);
      if (this->getHeroTarget(heroType) == mode)
        highlight(button);
    }
    y += BUTTON_HEIGHT + 18;
  }

  if (levelOptions > 0)
  {
    drawLabel("Jakou úroveň stavět:", {x, y});
    y += LINE_HEIGHT;
    for (int k = 0; k < levelOptions; ++k)
    {
      const int level = k + 1;
      const Rectangle button = {x, y, buttonWidth, BUTTON_HEIGHT};
      if (hero)
      {
        const UnitInfo& info = unitInfo(heroType);
        const bool unlocked = level <= heroMaxBuildLevel(this->persistent, heroType);
        if (unlocked)
        {
          const char* label = TextFormat("%d. úroveň  ·  %d zlaťáků  ·  %d %s  ·  zranění %g  ·  za %g s", level,
                                         unitBuildCost(heroType, level), info.hp[k], livesWord(info.hp[k]),
                                         static_cast<double>(info.damage[k]),
                                         static_cast<double>(info.attackInterval[k]));
          if (gui::button(button, label))
            this->setHeroBuildLevel(heroType, level);
          if (this->getHeroBuildLevel(heroType) == level)
            highlight(button);
        }
        else
          lockedButton(button, TextFormat("%d. úroveň  ·  zamčeno (Hrdinové, %d výdělků)", level, HERO_BUILD_L2_PRICE));
      }
      else
      {
        const BuildingType type = static_cast<BuildingType>(this->slotMenuBuilding);
        const BuildingLevel& info = buildingLevel(type, level);
        const bool unlocked = level <= buildingUnlockedLevel(this->persistent, type);
        if (unlocked)
        {
          const char* label = TextFormat("%d. úroveň  ·  %d zlaťáků  ·  %d %s  ·  +%d za %g s", level, info.cost,
                                         info.hp, livesWord(info.hp), info.goldPerTick,
                                         static_cast<double>(info.interval));
          if (gui::button(button, label))
          {
            this->setBuildLevel(type, level);
            this->selectedBuilding = this->slotMenuBuilding;  // rovnou vybraná na stavění
            this->screen = Screen::Playing;
            return;
          }
          if (this->getBuildLevel(type) == level)
            highlight(button);
        }
        else
          lockedButton(button, TextFormat("%d. úroveň  ·  zamčeno (Budovy, %d výdělků)", level, info.shopPrice));
      }
      y += BUTTON_HEIGHT + BUTTON_GAP;
    }
    y += 8 - BUTTON_GAP;
  }

  y += 10;
  if (gui::button({x, y, buttonWidth, BUTTON_HEIGHT}, "Zavřít"))
    this->screen = Screen::Playing;
}

Result Game::drawGameOverDialog()
{
  dimScreen();
  const float width = 420.0f;
  const float contentHeight = 4 * LINE_HEIGHT + 12 + BUTTON_HEIGHT;
  const float height = panelHeightFor(contentHeight);
  const Rectangle panel = {(GetScreenWidth() - width) / 2, (GetScreenHeight() - height) / 2, width, height};
  const bool won = this->screen == Screen::Victory;
  const Rectangle inner = gui::drawPanel(panel, won ? "Vítězství! Základna ubráněna" : "Základna zničena");
  const float x = inner.x + CONTENT_PADDING;
  float y = inner.y + CONTENT_PADDING;
  char text[96];
  char timeText[32];

  formatTime(timeText, sizeof(timeText), this->time);
  std::snprintf(text, sizeof(text), "Vydržel jsi: %s", timeText);
  drawLabel(text, {x, y});
  y += LINE_HEIGHT;
  if (won)
    std::snprintf(text, sizeof(text), "Ubránil jsi všech %d vln!", WAVE_COUNT);
  else
    std::snprintf(text, sizeof(text), "Došel jsi do vlny: %d z %d", this->wave, WAVE_COUNT);
  drawLabel(text, {x, y});
  y += LINE_HEIGHT;
  std::snprintf(text, sizeof(text), "Zabitých zombíků: %d", this->kills);
  drawLabel(text, {x, y});
  y += LINE_HEIGHT;
  drawCoin({x + 10, y + 12}, 10);
  std::snprintf(text, sizeof(text), "Výdělky: +%d (celkem %lld)", this->earnedThisRun,
                static_cast<long long>(this->persistent.totalEarnings));
  drawLabel(text, {x + 28, y}, COIN_LIGHT);
  y += LINE_HEIGHT + 12;

  if (gui::button({x, y, inner.width - 2 * CONTENT_PADDING, BUTTON_HEIGHT}, "Zpět do menu"))
    return Result::BackToMenu;
  return Result::Continue;
}
} // namespace game
