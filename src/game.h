#pragma once

#include <raylib.h>

#include <random>
#include <vector>

#include "game_state.h"

// Jedna hra: domeček (základna) uprostřed, kolem něj políčka na stavění (8 + koupená),
// zlato přibývá každou sekundu, za zlato se kupují hrdinové (voják, raketometník…)
// a ze všech stran chodí zombíci ve vlnách, kterých je čím dál víc.
//
// Souřadnice světa jsou v políčkách; domeček je na [0, 0].

namespace game
{
// ---------- Pravidla (zatím natvrdo, později je budou měnit vylepšení) ----------
inline constexpr int START_GOLD = 3;             // domeček má hned na začátku na prvního vojáka
inline constexpr int MAX_LEVEL = 3;
inline constexpr float ZOMBIE_MAX_HP = 5.0f;     // voják 1. úrovně ho dá na 5 ran
inline constexpr int ZOMBIE_DAMAGE = 1;
inline constexpr float ATTACK_INTERVAL = 2.0f;   // jak často zombík bouchá (= jak často střílí voják)
inline constexpr float ZOMBIE_SPEED = 0.6f;      // políček za sekundu
inline constexpr float SPAWN_MARGIN = 9.0f;      // jak daleko za plochou se objevují zombíci (vylézají ze země)
inline constexpr int VIEW_MARGIN = 5;            // kolik políček za nejvzdálenějším políčkem plochy je vždy vidět
inline constexpr float MIN_ZOOM = 0.5f;          // kolečkem myši: nejvíc oddálit
inline constexpr float MAX_ZOOM = 2.0f;          //                nejvíc přiblížit
inline constexpr int EARNINGS_PER_KILL = 1;
inline constexpr int TILE_PRICE = 50;            // další políčko na stavění (Dlouhodobá vylepšení, výdělky)

// ---------- Vlny ----------
// Zombíci každé vlny se rozloží rovnoměrně přes celou její délku.
// Vlny jdou hned po sobě; po poslední vlně (a posledním zombíkovi) je vítězství.
inline constexpr float PREPARATION_TIME = 10.0f;  // klid před první vlnou na postavení vojáků

struct WaveInfo
{
  int zombies;
  float duration;  // sekund
};

inline constexpr WaveInfo WAVES[] = {
  {3, 20.0f},     // 1. vlna: 20 s
  {10, 30.0f},    // 2. vlna: 30 s
  {30, 60.0f},    // 3. vlna: 1 minuta
  {50, 90.0f},    // 4. vlna: 1,5 minuty
  {70, 120.0f},   // 5. vlna: 2 minuty
};
inline constexpr int WAVE_COUNT = static_cast<int>(sizeof(WAVES) / sizeof(WAVES[0]));

// ---------- Hrdinové (jednotky, které se staví na políčka) ----------
enum class UnitType
{
  Soldier,
  Rocketeer,
};

struct UnitInfo
{
  const char* name;
  const char* heroKey;          // klíč v GameState::heroes; nullptr = odemčený od začátku
  int shopPrice;                // cena v obchodě Hrdinové (celkové výdělky)
  int cost;                     // cena ve hře (zlaťáky)
  int hp[MAX_LEVEL];            // životy podle úrovně
  int range;                    // dosah: kolik políček do všech stran (i šikmo)
  float attackInterval;         // sekund mezi výstřely
  int maxLevel;                 // 2 stejné jednotky stejné úrovně = 1 o úroveň výš
  float damage[MAX_LEVEL];      // zranění jedné střely podle úrovně
  float projectileSpeed;        // políček za sekundu
  const char* description;
};

inline constexpr UnitInfo UNIT_INFO[] = {
  {"Voják", nullptr, 0, 3, {3, 5, 8}, 3, ATTACK_INTERVAL, 3, {1.0f, 1.9f, 2.8f}, 12.0f,
   "Střílí na nejbližšího zombíka. Dva stejné spojíš do vyšší úrovně."},
  {"Raketometník", "raketometnik", 50, 10, {2, 2, 2}, 2, ATTACK_INTERVAL * 2, 1, {5.0f, 5.0f, 5.0f}, 7.0f,
   "Raketa za 5 zabije zombíka jednou ranou, ale střílí 2× pomaleji."},
};
inline constexpr int UNIT_TYPE_COUNT = static_cast<int>(sizeof(UNIT_INFO) / sizeof(UNIT_INFO[0]));

inline const UnitInfo& unitInfo(UnitType type)
{
  return UNIT_INFO[static_cast<int>(type)];
}

inline float unitDamage(UnitType type, int level)
{
  return unitInfo(type).damage[level - 1];
}

inline int unitMaxHp(UnitType type, int level)
{
  return unitInfo(type).hp[level - 1];
}

// ---------- Domeček (základna) ----------
// Úrovně domečku; vylepšuje se v menu Budovy za celkové výdělky.
struct HouseLevel
{
  int hp;          // životy
  float interval;  // jak často vydělá (s)
  int gold;        // kolik zlaťáků vydělá
};

inline constexpr HouseLevel HOUSE_LEVELS[] = {
  {5, 3.0f, 1},   // 1. úroveň: 5 životů, 1 zlaťák každé 3 s
  {10, 5.0f, 2},  // 2. úroveň: 10 životů, 2 zlaťáky každých 5 s
};
inline constexpr int HOUSE_MAX_LEVEL = static_cast<int>(sizeof(HOUSE_LEVELS) / sizeof(HOUSE_LEVELS[0]));
inline constexpr int HOUSE_UPGRADE_PRICES[] = {30};  // cena vylepšení na 2., 3., … úroveň (výdělky)
inline constexpr const char* HOUSE_UPGRADE_KEY = "domecek";

inline int houseLevel(const GameState& state)
{
  auto it = state.upgrades.find(HOUSE_UPGRADE_KEY);
  const int level = it == state.upgrades.end() ? 1 : static_cast<int>(it->second);
  return level < 1 ? 1 : (level > HOUSE_MAX_LEVEL ? HOUSE_MAX_LEVEL : level);
}

inline const HouseLevel& houseStats(int level)
{
  return HOUSE_LEVELS[level - 1];
}

// „1 zlaťák“, „2 zlaťáky“, „5 zlaťáků“.
inline const char* goldWord(int count)
{
  if (count == 1)
    return "zlaťák";
  if (count >= 2 && count <= 4)
    return "zlaťáky";
  return "zlaťáků";
}

// „1 život“, „2 životy“, „5 životů“.
inline const char* livesWord(int count)
{
  if (count == 1)
    return "život";
  if (count >= 2 && count <= 4)
    return "životy";
  return "životů";
}

// Je hrdina odemčený (koupený v obchodě Hrdinové)?
inline bool isUnitUnlocked(const GameState& state, UnitType type)
{
  const UnitInfo& info = unitInfo(type);
  if (!info.heroKey)
    return true;
  auto it = state.heroes.find(info.heroKey);
  return it != state.heroes.end() && it->second > 0;
}

// Kam zombík dojde, než začne bouchat (vzdálenost středů).
inline constexpr float BASE_REACH = 0.85f;
inline constexpr float SOLDIER_REACH = 0.65f;

struct Tile
{
  int x = 0;
  int y = 0;
  bool operator==(const Tile&) const = default;
};

// ---------- Plocha na stavění ----------
// 8 políček kolem domečku + políčka koupená v Dlouhodobých vylepšeních.
struct AreaBounds
{
  int minX = -1;
  int minY = -1;
  int maxX = 1;
  int maxY = 1;
  Vector2 center() const { return {(minX + maxX) * 0.5f, (minY + maxY) * 0.5f}; }
  int width() const { return maxX - minX + 1; }
  int height() const { return maxY - minY + 1; }
};

std::vector<Tile> getBuildTiles(const GameState& state);
bool isOwnedTile(const GameState& state, Tile tile);              // domeček nebo políčko na stavění
std::vector<Tile> getExpansionCandidates(const GameState& state); // kde jde koupit další políčko
bool buyExtraTile(GameState& state, Tile tile);                   // odečte TILE_PRICE z výdělků
AreaBounds getAreaBounds(const GameState& state);

// Je bod (např. zombík) v dosahu jednotky na políčku `tile`? Dosah je čtverec
// `range` políček do všech stran.
inline bool isInRange(Tile tile, int range, Vector2 point)
{
  const float reach = range + 0.5f;
  return point.x >= tile.x - reach && point.x <= tile.x + reach && point.y >= tile.y - reach &&
         point.y <= tile.y + reach;
}

// Jednotka na políčku (voják, raketometník…).
struct Soldier
{
  UnitType type = UnitType::Soldier;
  Tile tile;
  int level = 1;
  int hp = 3;
  float cooldown = 0.0f;
  float aimAngle = -PI / 2;
  float hitFlash = 0.0f;
  float muzzleFlash = 0.0f;
  float popIn = 0.0f;  // animace po postavení / spojení (1 → 0)
};

struct Zombie
{
  int id = 0;
  Vector2 position{};
  Vector2 facing{0, 1};
  float hp = ZOMBIE_MAX_HP;
  float attackCooldown = ATTACK_INTERVAL * 0.5f;
  float walkPhase = 0.0f;
  float hitFlash = 0.0f;
  float attackAnim = 0.0f;
  float riseAnim = 1.0f;  // vylézání ze země po objevení (1 → 0)
};

struct Bullet
{
  Vector2 position{};
  Vector2 previous{};
  int targetId = 0;
  float damage = 1.0f;
  float speed = 12.0f;
  bool rocket = false;
};

// Čistě vizuální efekty (cákance, prach, kouř).
struct Particle
{
  Vector2 position{};
  Vector2 velocity{};
  float age = 0.0f;
  float life = 0.5f;
  float size = 0.05f;
  float grow = 0.3f;  // o kolik se za život zvětší (kouř hodně)
  Color color = WHITE;
};

struct CoinPopup
{
  Vector2 position{-0.15f, -1.0f};  // kde vyskočí (výchozí: nad domečkem)
  int amount = 1;
  float age = 0.0f;
};

// ---------- Budovy (stojí na políčkách jako hrdinové, ale nestřílí a nejdou přesouvat) ----------
enum class BuildingType
{
  Earner,
};

struct BuildingInfo
{
  const char* name;
  const char* shortName;  // do lišty
  const char* unlockKey;  // klíč v GameState::buildings; nullptr = odemčená od začátku
  int shopPrice;          // cena odemčení v menu Budovy (celkové výdělky)
  int cost;               // cena ve hře (zlaťáky)
  int hp;                 // životy
  float interval;         // jak často vydělá (s)
  int goldPerTick;        // kolik vydělá
  const char* description;
};

inline constexpr BuildingInfo BUILDING_INFO[] = {
  {"Základní vydělávárna", "Vydělávárna", "vydelavarna", 100, 15, 3, 5.0f, 1,
   "Postav ji ve hře na políčko a každých 5 s ti vydělá 1 zlaťák. Nejde přesouvat."},
};
inline constexpr int BUILDING_TYPE_COUNT = static_cast<int>(sizeof(BUILDING_INFO) / sizeof(BUILDING_INFO[0]));
inline constexpr int BUILDING_SLOT_COUNT = 5;  // lišta budov: zbytek jsou místa pro budoucí budovy
inline constexpr float BUILDING_REACH = 0.7f;  // kam zombík dojde, než začne bouchat do budovy

inline const BuildingInfo& buildingInfo(BuildingType type)
{
  return BUILDING_INFO[static_cast<int>(type)];
}

// Je budova odemčená (koupená v menu Budovy)?
inline bool isBuildingUnlocked(const GameState& state, BuildingType type)
{
  const BuildingInfo& info = buildingInfo(type);
  if (!info.unlockKey)
    return true;
  auto it = state.buildings.find(info.unlockKey);
  return it != state.buildings.end() && it->second > 0;
}

struct Building
{
  BuildingType type = BuildingType::Earner;
  Tile tile;
  int hp = 3;
  float timer = 0.0f;  // čas do dalšího výdělku
  float hitFlash = 0.0f;
  float popIn = 0.0f;
};

// Kreslení budovy (i v liště). `progress` 0–1 = jak blízko je další výdělek.
void drawBuildingIcon(Vector2 screen, float tileSize, BuildingType type, float progress, float alpha);

// Lišta hrdinů dole: políčko i = hrdina UnitType(i), zbytek jsou místa pro budoucí hrdiny.
inline constexpr int HERO_SLOT_COUNT = 5;

enum class Screen
{
  Playing,
  Paused,
  GameOver,
  Victory,
};

enum class Result
{
  Continue,
  BackToMenu,
};

enum class MoveResult
{
  None,
  Moved,
  Merged,
};

enum class BuyResult
{
  None,    // tady stavět nejde
  Place,   // volné políčko
  Merge,   // na jednotku stejného druhu 1. úrovně: rovnou vznikne 2. úroveň
};

// Kreslení jednotky (i mimo hru, např. v obchodě).
void drawUnit(Vector2 screen, float tileSize, const Soldier& unit, float alpha);

class Game
{
public:
  explicit Game(GameState& persistent);

  // Posune simulaci o dt sekund (v pauze a po prohře nedělá nic).
  void update(float dt);

  // Vykreslí hru a zpracuje myš/klávesy. Vrací BackToMenu, když se hráč vrací do menu.
  Result draw();

  // True jednou poté, co hra skončila (aby se hned uložily výdělky).
  bool consumeSaveRequest();

  // Dá se na políčko stavět? (8 kolem domečku + koupená)
  bool isBuildTile(Tile tile) const;
  bool isTileFree(Tile tile) const;
  const Soldier* soldierAt(Tile tile) const;

  // Koupí jednotku na volné políčko, nebo rovnou na jednotku stejného druhu 1. úrovně.
  BuyResult canBuy(UnitType type, Tile tile) const;
  bool tryBuyUnit(UnitType type, Tile tile);
  bool isUnlocked(UnitType type) const { return isUnitUnlocked(this->persistent, type); }

  // Přesune vojáka na volné políčko, nebo ho spojí s vojákem stejné úrovně.
  MoveResult moveSoldier(Tile from, Tile to);
  bool canMerge(Tile from, Tile to) const;

  // Budovy: staví se jen na volné políčko.
  const Building* buildingAt(Tile tile) const;
  bool canBuyBuilding(BuildingType type, Tile tile) const;
  bool isBuildingUnlocked(BuildingType type) const { return game::isBuildingUnlocked(this->persistent, type); }
  bool tryBuyBuilding(BuildingType type, Tile tile);
  size_t getBuildingCount() const { return this->buildings.size(); }

  bool isGameOver() const { return this->screen == Screen::GameOver; }
  bool isVictory() const { return this->screen == Screen::Victory; }
  float getTime() const { return this->time; }
  int getWave() const { return this->wave; }
  int getKills() const { return this->kills; }
  int getGold() const { return this->gold; }
  int getBaseHp() const { return this->baseHp; }
  size_t getSoldierCount() const { return this->soldiers.size(); }
  size_t getZombieCount() const { return this->zombies.size(); }

private:
  Soldier* findSoldier(Tile tile);
  Building* findBuilding(Tile tile);
  void updateBuildings(float dt);
  void spawnZombie();
  void updateSoldiers(float dt);
  void updateBullets(float dt);
  void updateZombies(float dt);
  void updateParticles(float dt);
  Zombie* findZombie(int id);
  void killZombie(Zombie& zombie);
  void burst(Vector2 position, int count, Color color, float speed, float size, float life);

  // Ovládání a kreslení (game_draw.cpp).
  void handleInput();
  void updateCamera();
  float baseTileSize() const;
  float tileSize() const;
  Vector2 cameraCenter() const;
  Vector2 viewCenter() const;
  Vector2 toScreen(Vector2 world) const;
  Vector2 toWorld(Vector2 point) const;
  Tile tileUnderMouse() const;
  Rectangle heroSlotRect(int index) const;
  Rectangle heroBarRect() const;
  Rectangle buildingSlotRect(int index) const;
  Rectangle buildingBarRect() const;
  bool isMouseOverHeroBar() const;
  void drawGround() const;
  void drawBuildTiles() const;
  void drawTileHighlight() const;
  void drawHouse() const;
  void drawZombie(const Zombie& zombie) const;
  void drawBullets() const;
  void drawParticles() const;
  void drawCoinPopups() const;
  void drawHealthBar(Vector2 worldCenter, float worldWidth, float hp, float maxHp) const;
  void drawVignette() const;
  void drawHud() const;
  void drawHeroBar() const;
  void drawBuildingBar() const;
  void drawHpLabel(Vector2 worldCenter, int hp, int maxHp) const;
  void drawTooltip() const;
  Result drawPauseDialog();
  Result drawGameOverDialog();

  GameState& persistent;
  std::mt19937 random;
  std::vector<Tile> buildTiles;
  AreaBounds bounds;

  Screen screen = Screen::Playing;
  float time = 0.0f;
  int gold = START_GOLD;
  float goldTimer = 0.0f;
  int houseLevel = 1;                 // úroveň domečku (z menu Budovy)
  float goldInterval = 3.0f;          // domeček vydělá goldPerTick každých goldInterval sekund
  int goldPerTick = 1;
  int baseMaxHp = 5;
  int baseHp = 5;
  float baseHitFlash = 0.0f;
  float smokeTimer = 0.0f;

  int wave = 0;
  float waveStartTime = PREPARATION_TIME;  // kdy začala (nebo začne) aktuální / první vlna
  int waveSpawned = 0;                     // kolik zombíků aktuální vlny už vyšlo
  int nextZombieId = 1;

  int kills = 0;
  int earnedThisRun = 0;
  bool saveRequested = false;

  // Ovládání: vybraný hrdina v liště (-1 = nic, pak se vojáci přetahují myší).
  int selectedHero = -1;
  int selectedBuilding = -1;  // vybraná budova v liště (-1 = nic)
  bool dragging = false;
  Tile dragFrom;

  // Kamera: posun (v políčkách) od středu plochy a přiblížení.
  Vector2 cameraOffset{};
  float zoom = 1.0f;
  bool panning = false;

  std::vector<Soldier> soldiers;
  std::vector<Building> buildings;
  std::vector<Zombie> zombies;
  std::vector<Bullet> bullets;
  std::vector<Particle> particles;
  std::vector<CoinPopup> coinPopups;
};
} // namespace game
