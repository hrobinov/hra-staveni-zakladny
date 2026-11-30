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
inline constexpr int MAX_LEVEL = 3;
inline constexpr float ZOMBIE_MAX_HP = 5.0f;     // voják 1. úrovně ho dá na 5 ran
inline constexpr int ZOMBIE_DAMAGE = 1;
inline constexpr float ATTACK_INTERVAL = 2.0f;   // jak často zombík bouchá (= jak často střílí voják)
inline constexpr float ZOMBIE_SPEED = 0.6f;      // políček za sekundu
inline constexpr float SPAWN_MARGIN = 9.0f;      // jak daleko za plochou se objevují zombíci (vylézají ze země)
inline constexpr int VIEW_MARGIN = 5;            // kolik políček za nejvzdálenějším políčkem plochy je vždy vidět
inline constexpr float MIN_ZOOM = 0.5f;          // kolečkem myši: nejvíc oddálit
inline constexpr float MAX_ZOOM = 2.0f;          //                nejvíc přiblížit
inline constexpr int TILE_PRICE = 50;            // další políčko na stavění (Dlouhodobá vylepšení, výdělky)

// ---------- Vlny ----------
// Zombíci každé vlny se rozloží rovnoměrně přes celou její délku.
// Vlny jdou hned po sobě; po poslední vlně (a posledním zombíkovi) je vítězství.
inline constexpr float WAVE_BREAK = 10.0f;         // klid před každou vlnou (i před první) na stavění
inline constexpr float WAVE_BANNER_TIME = 2.5f;    // jak dlouho je vidět nápis „N. vlna“

struct WaveInfo
{
  int zombies;        // základní zombíci
  int bigZombies;     // velcí zombíci navíc
  int smallZombies;   // malé svině (černé, rychlé) navíc
  float duration;     // sekund
};

// Od 6. vlny: základních 2×, velkých +20, malých sviní +20 a o 30 s déle než minulá vlna.
inline constexpr WaveInfo WAVES[] = {
  {3, 0, 0, 20.0f},        // 1. vlna: 20 s
  {10, 1, 0, 30.0f},       // 2. vlna: 30 s
  {30, 5, 0, 60.0f},       // 3. vlna: 1 min
  {50, 20, 0, 90.0f},      // 4. vlna: 1,5 min
  {70, 30, 0, 120.0f},     // 5. vlna: 2 min
  {140, 50, 10, 150.0f},   // 6. vlna: 2,5 min, první malé svině
  {280, 70, 30, 180.0f},   // 7. vlna: 3 min
  {560, 90, 50, 210.0f},   // 8. vlna: 3,5 min
  {1120, 110, 70, 240.0f}, // 9. vlna: 4 min
  {2240, 130, 90, 270.0f}, // 10. vlna: 4,5 min
};
inline constexpr int WAVE_COUNT = static_cast<int>(sizeof(WAVES) / sizeof(WAVES[0]));

inline int waveTotal(const WaveInfo& wave)
{
  return wave.zombies + wave.bigZombies + wave.smallZombies;
}

// ---------- Hrdinové (jednotky, které se staví na políčka) ----------
enum class UnitType
{
  Soldier,
  Rocketeer,
  Sniper,
};

struct UnitInfo
{
  const char* name;
  const char* heroKey;          // klíč v GameState::heroes; nullptr = odemčený od začátku
  int shopPrice;                // cena v obchodě Hrdinové (celkové výdělky)
  int cost;                     // cena ve hře (zlaťáky)
  int hp[MAX_LEVEL];            // životy podle úrovně
  int range;                    // dosah: kolik políček do všech stran (i šikmo)
  float attackInterval[MAX_LEVEL];  // sekund mezi výstřely podle úrovně
  int maxLevel;                 // 2 stejné jednotky stejné úrovně = 1 o úroveň výš
  float damage[MAX_LEVEL];      // zranění jedné střely podle úrovně
  float projectileSpeed;        // políček za sekundu
  const char* description;
};

inline constexpr UnitInfo UNIT_INFO[] = {
  {"Voják", nullptr, 0, 3, {3, 5, 8}, 3, {ATTACK_INTERVAL, ATTACK_INTERVAL, ATTACK_INTERVAL}, 3, {1.0f, 1.9f, 2.8f},
   12.0f, "Střílí na nejbližšího zombíka. Dva stejné spojíš do vyšší úrovně."},
  {"Raketometník", "raketometnik", 50, 10, {2, 3, 5}, 2, {4.0f, 3.5f, 3.0f}, 3, {5.0f, 7.0f, 10.0f}, 7.0f,
   "Raketa za 5 zabije zombíka jednou ranou. Dva spojíš: 2. úroveň za 7, 3. úroveň za 10."},
  {"Sniper", "sniper", 50, 7, {2, 2, 2}, 5, {3.0f, 3.0f, 3.0f}, 1, {2.0f, 2.0f, 2.0f}, 22.0f,
   "Střílí daleko (dosah 5) za 2, ale jen jednou za 3 s."},
};
inline constexpr int UNIT_TYPE_COUNT = static_cast<int>(sizeof(UNIT_INFO) / sizeof(UNIT_INFO[0]));

inline const UnitInfo& unitInfo(UnitType type)
{
  return UNIT_INFO[static_cast<int>(type)];
}

inline float unitAttackInterval(UnitType type, int level)
{
  return unitInfo(type).attackInterval[level - 1];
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
  {20, 5.0f, 3},  // 3. úroveň (kamenný): 20 životů, 3 zlaťáky každých 5 s
};
inline constexpr int HOUSE_MAX_LEVEL = static_cast<int>(sizeof(HOUSE_LEVELS) / sizeof(HOUSE_LEVELS[0]));
inline constexpr int HOUSE_UPGRADE_PRICES[] = {30, 500};  // cena vylepšení na 2., 3., … úroveň (výdělky)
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

// Dlouhodobé vylepšení „Startovní zlato“: s kolika zlaťáky začíná hra (úroveň 0 = bez vylepšení).
inline constexpr const char* START_GOLD_UPGRADE_KEY = "start_zlato";
inline constexpr int START_GOLD_LEVELS[] = {3, 5, 10, 15};
inline constexpr int START_GOLD_PRICES[] = {20, 50, 200};  // cena další úrovně (výdělky)
inline constexpr int START_GOLD_MAX_LEVEL = static_cast<int>(sizeof(START_GOLD_PRICES) / sizeof(START_GOLD_PRICES[0]));

// Dlouhodobé vylepšení „2× rychleji“: ve hře pak jde tlačítkem 2× zrychlit všechno.
inline constexpr const char* SPEED_UPGRADE_KEY = "rychlost";
inline constexpr int SPEED_UPGRADE_PRICE = 400;

inline bool isSpeedUnlocked(const GameState& state)
{
  auto it = state.upgrades.find(SPEED_UPGRADE_KEY);
  return it != state.upgrades.end() && it->second > 0;
}

inline int startGoldLevel(const GameState& state)
{
  auto it = state.upgrades.find(START_GOLD_UPGRADE_KEY);
  const int level = it == state.upgrades.end() ? 0 : static_cast<int>(it->second);
  return level < 0 ? 0 : (level > START_GOLD_MAX_LEVEL ? START_GOLD_MAX_LEVEL : level);
}

inline int startGold(const GameState& state)
{
  return START_GOLD_LEVELS[startGoldLevel(state)];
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

// „1 výdělek“, „2 výdělky“, „5 výdělků“ (dlouhodobé peníze na vylepšení v menu).
inline const char* earningsWord(int count)
{
  if (count == 1)
    return "výdělek";
  if (count >= 2 && count <= 4)
    return "výdělky";
  return "výdělků";
}

// „každé 3 s“, „každých 5 s“.
inline const char* everyWord(float seconds)
{
  return seconds >= 2.0f && seconds <= 4.0f ? "každé" : "každých";
}

// ---------- Druhy zombíků (ukazují se v menu Typy zombíků, jakmile je hráč uvidí) ----------
enum ZombieType
{
  ZOMBIE_BASIC = 0,
  ZOMBIE_BIG = 1,
  ZOMBIE_SMALL = 2,  // Malá svině
};

struct ZombieInfo
{
  const char* key;        // klíč v GameState::zombiesSeen
  const char* name;
  float size;             // jak je velký (1 = základní)
  float hp;               // životy
  int damage;             // kolik ubere jednou ranou
  float attackInterval;   // jak často bouchá (s)
  float speed;            // políček za sekundu
  int earnings;           // kolik výdělků je za zabití
  const char* description;
};

inline constexpr ZombieInfo ZOMBIE_TYPES[] = {
  {"zakladni", "Základní zombík", 1.0f, ZOMBIE_MAX_HP, ZOMBIE_DAMAGE, ATTACK_INTERVAL, ZOMBIE_SPEED, 1,
   "Jde k nejbližšímu hrdinovi, budově nebo domečku a bouchá do něj."},
  {"velky", "Velký zombík", 1.6f, 20.0f, 10, 2.0f, 0.3f, 10,
   "Pomalý, ale hodně odolný. Bouchá za 10, takže jednou ranou rozbije skoro cokoli."},
  {"mala_svine", "Malá svině", 0.8f, 3.0f, 2, 0.5f, 2.0f, 3,
   "Černá s kápí a strašně rychlá. Bouchá každou půl sekundu za 2."},
};
inline constexpr int ZOMBIE_TYPE_COUNT = static_cast<int>(sizeof(ZOMBIE_TYPES) / sizeof(ZOMBIE_TYPES[0]));

inline bool isZombieSeen(const GameState& state, int type)
{
  auto it = state.zombiesSeen.find(ZOMBIE_TYPES[type].key);
  return it != state.zombiesSeen.end() && it->second > 0;
}

// Kolik zombíků vlna má, např. „140 zombíků + 50 velkých + 10 malých sviní“.
void describeWave(const WaveInfo& wave, char* out, size_t size);

// „1 zombík“, „2 zombíci“, „5 zombíků“.
inline const char* zombiesWord(int count)
{
  if (count == 1)
    return "zombík";
  if (count >= 2 && count <= 4)
    return "zombíci";
  return "zombíků";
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
// Vylepšení v obchodě Hrdinové: stavět rovnou 2. úroveň (jen hrdinové, co se dají spojovat).
inline constexpr int HERO_BUILD_L2_PRICE = 1000;

inline const char* heroBuildL2Key(UnitType type)
{
  constexpr const char* KEYS[] = {"stavba2_vojak", "stavba2_raketometnik", "stavba2_sniper"};
  return KEYS[static_cast<int>(type)];
}

// Nejvyšší úroveň, kterou jde hrdinu rovnou stavět (1, s vylepšením 2).
inline int heroMaxBuildLevel(const GameState& state, UnitType type)
{
  if (unitInfo(type).maxLevel < 2)
    return 1;
  auto it = state.upgrades.find(heroBuildL2Key(type));
  return it != state.upgrades.end() && it->second > 0 ? 2 : 1;
}

// Cena ve hře za hrdinu dané úrovně: jako dohromady ti, ze kterých by se spojil (2. úroveň = 2×).
inline int unitBuildCost(UnitType type, int level)
{
  return unitInfo(type).cost * (1 << (level - 1));
}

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

// Za kolik se hrdina prodá: polovina toho, co stál (2. úroveň = 2 kusy, 3. úroveň = 4 kusy),
// zaokrouhleno dolů.
inline int unitSellPrice(UnitType type, int level)
{
  return unitInfo(type).cost * (1 << (level - 1)) / 2;
}

// Na koho hrdina střílí (jen zombíci v jeho dosahu).
enum class TargetMode
{
  Nearest,    // na nejbližšího (výchozí)
  Dangerous,  // na nejnebezpečnějšího (kdo nejvíc zraňuje za sekundu), při shodě na nejbližšího
};

// Jednotka na políčku (voják, raketometník…).
struct Soldier
{
  UnitType type = UnitType::Soldier;
  TargetMode target = TargetMode::Nearest;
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
  int type = ZOMBIE_BASIC;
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
  bool sniper = false;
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
  bool earnings = false;  // fialový výdělek (dlouhodobý) místo zlaťáku
  float age = 0.0f;
};

// ---------- Budovy (stojí na políčkách jako hrdinové, ale nestřílí a nejdou přesouvat) ----------
enum class BuildingType
{
  Earner,
  LongEarner,
};

inline constexpr int MAX_BUILDING_LEVEL = 2;

// Jedna úroveň budovy (každá se v menu Budovy odemyká zvlášť, ve hře si vybereš, kterou stavět).
struct BuildingLevel
{
  int shopPrice;    // cena odemčení v menu Budovy (celkové výdělky)
  int cost;         // cena ve hře (zlaťáky)
  int hp;           // životy
  float interval;   // jak často vydělá (s)
  int goldPerTick;  // kolik vydělá
};

struct BuildingInfo
{
  const char* name;
  const char* shortName;  // do lišty
  const char* unlockKey;  // klíč v GameState::buildings (hodnota = kolik úrovní je odemčeno)
  int levelCount;
  BuildingLevel levels[MAX_BUILDING_LEVEL];
  bool longTerm;          // true = vydělává dlouhodobé výdělky (na vylepšení v menu), ne zlato
  const char* description;
};

inline constexpr BuildingInfo BUILDING_INFO[] = {
  {"Základní vydělávárna", "Vydělávárna", "vydelavarna", 2, {{100, 15, 3, 5.0f, 1}, {600, 70, 5, 5.0f, 2}}, false,
   "Postav ji ve hře na políčko a vydělává ti zlaťáky. Nejde přesouvat."},
  {"Dlouhodobá vydělávárna", "Dlouhodobá", "dlouha_vydelavarna", 1, {{200, 30, 3, 3.0f, 1}, {0, 0, 0, 0.0f, 0}}, true,
   "Každé 3 s vydělá 1 výdělek na vylepšení v menu. Ve hře zlato nedává."},
};
inline constexpr int BUILDING_TYPE_COUNT = static_cast<int>(sizeof(BUILDING_INFO) / sizeof(BUILDING_INFO[0]));
inline constexpr int BUILDING_SLOT_COUNT = 5;  // lišta budov: zbytek jsou místa pro budoucí budovy
inline constexpr float BUILDING_REACH = 0.7f;  // kam zombík dojde, než začne bouchat do budovy

inline const BuildingInfo& buildingInfo(BuildingType type)
{
  return BUILDING_INFO[static_cast<int>(type)];
}

// „1 zlaťák“ / „1 výdělek“ podle toho, co budova vydělává.
inline const char* incomeWord(const BuildingInfo& info, int count)
{
  return info.longTerm ? earningsWord(count) : goldWord(count);
}

// Klávesy budov v liště: Q, E…
inline constexpr int BUILDING_KEYS[] = {KEY_Q, KEY_E, KEY_R, KEY_T, KEY_Y};
inline constexpr const char* BUILDING_KEY_NAMES[] = {"Q", "E", "R", "T", "Y"};

inline const BuildingLevel& buildingLevel(BuildingType type, int level)
{
  return buildingInfo(type).levels[level - 1];
}

// Kolik úrovní budovy je odemčeno v menu Budovy (0 = zamčená).
inline int buildingUnlockedLevel(const GameState& state, BuildingType type)
{
  const BuildingInfo& info = buildingInfo(type);
  auto it = state.buildings.find(info.unlockKey);
  const int level = it == state.buildings.end() ? 0 : static_cast<int>(it->second);
  return level < 0 ? 0 : (level > info.levelCount ? info.levelCount : level);
}

// Je budova odemčená (koupená v menu Budovy)?
inline bool isBuildingUnlocked(const GameState& state, BuildingType type)
{
  return buildingUnlockedLevel(state, type) >= 1;
}

struct Building
{
  BuildingType type = BuildingType::Earner;
  int level = 1;
  Tile tile;
  int hp = 3;
  float timer = 0.0f;  // čas do dalšího výdělku
  float hitFlash = 0.0f;
  float popIn = 0.0f;
};

// Kreslení budovy (i v liště). `progress` 0–1 = jak blízko je další výdělek.
void drawBuildingIcon(Vector2 screen, float tileSize, BuildingType type, float progress, float alpha, int level = 1);

// Domeček podle úrovně: 1 = týpí, 2 = srub, 3 = kamenný dům. `hitFlash` 0–1 = zčervenání po zásahu.
void drawHouseShape(Vector2 center, float tileSize, int level, float hitFlash = 0.0f);

// Lišta hrdinů dole: políčko i = hrdina UnitType(i), zbytek jsou místa pro budoucí hrdiny.
inline constexpr int HERO_SLOT_COUNT = 5;

enum class Screen
{
  Playing,
  Paused,
  ConfirmSell,  // otevřené „Chceš to opravdu prodat?“ (hra stojí)
  SlotMenu,     // pravé tlačítko na liště: výběr cíle hrdiny / úrovně budovy (hra stojí)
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
  Merge,   // na jednotku stejného druhu a stejné úrovně, jakou stavíš: rovnou vznikne o úroveň vyšší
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

  // Cílení: každý hrdina zvlášť; nově postavení dostanou to, co je nastavené v liště.
  void setSoldierTarget(Tile tile, TargetMode mode);
  void setHeroTarget(UnitType type, TargetMode mode) { this->heroTarget[static_cast<int>(type)] = mode; }
  TargetMode getHeroTarget(UnitType type) const { return this->heroTarget[static_cast<int>(type)]; }

  // Úroveň, ve které se hrdina staví z lišty (2. jen s vylepšením v obchodě Hrdinové).
  void setHeroBuildLevel(UnitType type, int level);
  int getHeroBuildLevel(UnitType type) const { return this->heroBuildLevel[static_cast<int>(type)]; }

  // Úroveň budovy, která se staví z lišty (vybírá se pravým tlačítkem na liště).
  void setBuildLevel(BuildingType type, int level);
  int getBuildLevel(BuildingType type) const { return this->buildLevel[static_cast<int>(type)]; }

  // Rychlost 2× (jen s dlouhodobým vylepšením).
  bool isSpeedUnlocked() const { return game::isSpeedUnlocked(this->persistent); }
  bool isFast() const { return this->fast; }
  void toggleFast() { this->fast = this->isSpeedUnlocked() && !this->fast; }

  // Otevře nabídku z pravého tlačítka na liště (hrdina nebo budova; -1 = nic).
  void openSlotMenu(int hero, int building)
  {
    this->slotMenuHero = hero;
    this->slotMenuBuilding = building;
    this->screen = Screen::SlotMenu;
  }

  // Jen pro vývojářský test cílení.
  int spawnZombieForTest(int type, Vector2 position);
  float zombieHpForTest(int id) const;

  // Prodej (pravé tlačítko): hrdina nebo budova se prodá za polovinu ceny. Domeček prodat nejde.
  int sellPriceAt(Tile tile) const;  // -1 = není co prodat
  bool openSellDialog(Tile tile);    // otevře potvrzení, když je na políčku co prodat
  bool sellAt(Tile tile);

  // Když je otevřené psaní (F3), hra nereaguje na klávesy.
  void setKeyboardBlocked(bool blocked) { this->keyboardBlocked = blocked; }
  // Jen pro vývojářské zkoušky rychlosti (--god): zombíci domeček nezraní.
  void setInvincibleForTest(bool invincible) { this->invincibleForTest = invincible; }
  void addGold(int amount) { this->gold += amount; }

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
  void step(float dt);  // jeden krok simulace (update jich při rychlosti 2× udělá dva)
  void updateBuildings(float dt);
  void spawnZombie(int type);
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
  void drawHpLabel(Vector2 worldCenter, float hp, float maxHp, bool enemy = false) const;
  void drawTooltip() const;
  Result drawPauseDialog();
  void drawSellDialog();
  void drawSlotMenu();
  Rectangle speedButtonRect() const;
  Result drawGameOverDialog();

  GameState& persistent;
  std::mt19937 random;
  std::vector<Tile> buildTiles;
  AreaBounds bounds;

  Screen screen = Screen::Playing;
  float time = 0.0f;
  int gold = 0;  // nastaví se v konstruktoru podle vylepšení Startovní zlato
  float goldTimer = 0.0f;
  int houseLevel = 1;                 // úroveň domečku (z menu Budovy)
  float goldInterval = 3.0f;          // domeček vydělá goldPerTick každých goldInterval sekund
  int goldPerTick = 1;
  int baseMaxHp = 5;
  int baseHp = 5;
  float baseHitFlash = 0.0f;
  float smokeTimer = 0.0f;

  int wave = 0;
  float waveStartTime = 0.0f;              // kdy začala aktuální vlna
  int waveSpawned = 0;                     // kolik zombíků aktuální vlny už vyšlo
  bool betweenWaves = true;                // právě je klid před další vlnou
  float nextWaveTime = WAVE_BREAK;         // kdy začne další vlna
  float waveBanner = 0.0f;                 // nápis „N. vlna“ uprostřed (zbývající čas)
  int nextZombieId = 1;

  int kills = 0;
  int earnedThisRun = 0;
  bool saveRequested = false;

  // Ovládání: vybraný hrdina v liště (-1 = nic, pak se vojáci přetahují myší).
  int selectedHero = -1;
  int selectedBuilding = -1;  // vybraná budova v liště (-1 = nic)
  bool dragging = false;
  Tile dragFrom;
  Tile sellTile;  // co se prodává v otevřeném potvrzení
  int slotMenuHero = -1;      // pravé tlačítko na hrdinovi v liště
  int slotMenuBuilding = -1;  // pravé tlačítko na budově v liště
  TargetMode heroTarget[UNIT_TYPE_COUNT] = {};
  int heroBuildLevel[UNIT_TYPE_COUNT] = {};
  int buildLevel[BUILDING_TYPE_COUNT] = {};
  bool fast = false;

  // Kamera: posun (v políčkách) od středu plochy a přiblížení.
  Vector2 cameraOffset{};
  float zoom = 1.0f;
  bool panning = false;
  bool keyboardBlocked = false;
  bool invincibleForTest = false;

  std::vector<Soldier> soldiers;
  std::vector<Building> buildings;
  std::vector<Zombie> zombies;
  std::vector<Bullet> bullets;
  std::vector<Particle> particles;
  std::vector<CoinPopup> coinPopups;
};
} // namespace game
