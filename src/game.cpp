#include "game.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace game
{
namespace
{
Vector2 tileCenter(Tile tile)
{
  return {static_cast<float>(tile.x), static_cast<float>(tile.y)};
}

float distance(Vector2 a, Vector2 b)
{
  return std::hypot(a.x - b.x, a.y - b.y);
}

// Spojení dvou jednotek o úroveň výš: zprůměruje se, jak moc jsou zdravé (poměr
// životů k maximu), a to se přepočítá na maximum nové úrovně. Nic se neléčí.
int mergedHp(int hpA, int hpB, int oldMax, int newMax)
{
  const float health = (static_cast<float>(hpA) + static_cast<float>(hpB)) / (2.0f * oldMax);
  return std::clamp(static_cast<int>(std::lround(health * newMax)), 1, newMax);
}

// Posune `from` směrem k `to` nejvýš o `step`. Vrací true, když dorazil.
bool moveTowards(Vector2& from, Vector2 to, float step)
{
  const float dx = to.x - from.x;
  const float dy = to.y - from.y;
  const float length = std::hypot(dx, dy);
  if (length <= step || length == 0.0f)
  {
    from = to;
    return true;
  }
  from.x += dx / length * step;
  from.y += dy / length * step;
  return false;
}
} // namespace

Game::Game(GameState& persistent)
  : persistent(persistent)
  , random(std::random_device{}())
  , buildTiles(getBuildTiles(persistent))
  , bounds(getAreaBounds(persistent))
{
  ++this->persistent.gamesStarted;
  this->gold = startGold(persistent);
  for (int i = 0; i < UNIT_TYPE_COUNT; ++i)
    this->heroBuildLevel[i] = heroMaxBuildLevel(persistent, static_cast<UnitType>(i));
  for (int i = 0; i < BUILDING_TYPE_COUNT; ++i)
    this->buildLevel[i] = std::max(1, buildingUnlockedLevel(persistent, static_cast<BuildingType>(i)));
  this->houseLevel = game::houseLevel(persistent);
  const HouseLevel& house = houseStats(this->houseLevel);
  this->goldInterval = house.interval;
  this->goldPerTick = house.gold;
  this->baseMaxHp = house.hp;
  this->baseHp = house.hp;
}

void describeWave(const WaveInfo& wave, char* out, size_t size)
{
  int length = std::snprintf(out, size, "%d %s", wave.zombies, zombiesWord(wave.zombies));
  if (wave.bigZombies > 0 && length >= 0 && static_cast<size_t>(length) < size)
  {
    const int n = wave.bigZombies;
    length += std::snprintf(out + length, size - length, " + %d %s", n,
                            n == 1 ? "velký" : (n <= 4 ? "velcí" : "velkých"));
  }
  if (wave.smallZombies > 0 && length >= 0 && static_cast<size_t>(length) < size)
  {
    const int n = wave.smallZombies;
    std::snprintf(out + length, size - length, " + %d %s", n,
                  n == 1 ? "malá svině" : (n <= 4 ? "malé svině" : "malých sviní"));
  }
}

// ---------- Stavění, přesouvání, spojování ----------

bool Game::isBuildTile(Tile tile) const
{
  return std::find(this->buildTiles.begin(), this->buildTiles.end(), tile) != this->buildTiles.end();
}

const Soldier* Game::soldierAt(Tile tile) const
{
  for (const Soldier& soldier : this->soldiers)
    if (soldier.tile == tile && soldier.hp > 0)
      return &soldier;
  return nullptr;
}

Soldier* Game::findSoldier(Tile tile)
{
  return const_cast<Soldier*>(static_cast<const Game*>(this)->soldierAt(tile));
}

bool Game::isTileFree(Tile tile) const
{
  return this->soldierAt(tile) == nullptr && this->buildingAt(tile) == nullptr;
}

const Building* Game::buildingAt(Tile tile) const
{
  for (const Building& building : this->buildings)
    if (building.tile == tile && building.hp > 0)
      return &building;
  return nullptr;
}

Building* Game::findBuilding(Tile tile)
{
  return const_cast<Building*>(static_cast<const Game*>(this)->buildingAt(tile));
}

bool Game::canBuyBuilding(BuildingType type, Tile tile) const
{
  return this->isBuildingUnlocked(type) && this->isBuildTile(tile) && this->isTileFree(tile);
}

bool Game::tryBuyBuilding(BuildingType type, Tile tile)
{
  const int level = this->buildLevel[static_cast<int>(type)];
  const BuildingLevel& info = buildingLevel(type, level);
  if (!this->canBuyBuilding(type, tile) || level > buildingUnlockedLevel(this->persistent, type) ||
      this->gold < info.cost)
    return false;
  this->gold -= info.cost;
  Building building;
  building.type = type;
  building.level = level;
  building.tile = tile;
  building.hp = info.hp;
  building.timer = info.interval;
  building.popIn = 1.0f;
  this->buildings.push_back(building);
  this->burst(tileCenter(tile), 12, Color{150, 120, 80, 255}, 1.6f, 0.06f, 0.45f);
  return true;
}

void Game::updateBuildings(float dt)
{
  for (Building& building : this->buildings)
  {
    building.hitFlash = std::max(0.0f, building.hitFlash - dt);
    building.popIn = std::max(0.0f, building.popIn - dt * 3.0f);
    const BuildingLevel& info = buildingLevel(building.type, building.level);
    const bool longTerm = buildingInfo(building.type).longTerm;
    building.timer -= dt;
    while (building.timer <= 0.0f)
    {
      building.timer += info.interval;
      if (longTerm)
      {
        // Dlouhodobé výdělky: rovnou do celkových (na vylepšení v menu), ve hře nepomůžou.
        this->earnedThisRun += info.goldPerTick;
        this->persistent.totalEarnings += info.goldPerTick;
      }
      else
        this->gold += info.goldPerTick;
      CoinPopup popup;
      popup.position = {building.tile.x - 0.15f, building.tile.y - 0.55f};
      popup.amount = info.goldPerTick;
      popup.earnings = longTerm;
      this->coinPopups.push_back(popup);
    }
  }
}

int Game::sellPriceAt(Tile tile) const
{
  if (const Soldier* soldier = this->soldierAt(tile))
    return unitSellPrice(soldier->type, soldier->level);
  if (const Building* building = this->buildingAt(tile))
    return buildingLevel(building->type, building->level).cost / 2;
  return -1;
}

void Game::setSoldierTarget(Tile tile, TargetMode mode)
{
  if (Soldier* soldier = this->findSoldier(tile))
    soldier->target = mode;
}

void Game::setHeroBuildLevel(UnitType type, int level)
{
  if (level >= 1 && level <= heroMaxBuildLevel(this->persistent, type))
    this->heroBuildLevel[static_cast<int>(type)] = level;
}

void Game::setBuildLevel(BuildingType type, int level)
{
  if (level >= 1 && level <= buildingUnlockedLevel(this->persistent, type))
    this->buildLevel[static_cast<int>(type)] = level;
}

int Game::spawnZombieForTest(int type, Vector2 position)
{
  this->spawnZombie(type);
  Zombie& zombie = this->zombies.back();
  zombie.position = position;
  zombie.riseAnim = 0.0f;
  return zombie.id;
}

float Game::zombieHpForTest(int id) const
{
  for (const Zombie& zombie : this->zombies)
    if (zombie.id == id)
      return zombie.hp;
  return 0.0f;
}

bool Game::openSellDialog(Tile tile)
{
  if (this->screen != Screen::Playing || this->sellPriceAt(tile) < 0)
    return false;
  this->sellTile = tile;
  this->screen = Screen::ConfirmSell;
  return true;
}

bool Game::sellAt(Tile tile)
{
  const int price = this->sellPriceAt(tile);
  if (price < 0)
    return false;
  std::erase_if(this->soldiers, [&](const Soldier& soldier) { return soldier.tile == tile; });
  std::erase_if(this->buildings, [&](const Building& building) { return building.tile == tile; });
  if (this->dragging && this->dragFrom == tile)
    this->dragging = false;
  this->gold += price;
  if (price > 0)
  {
    CoinPopup popup;
    popup.position = {tile.x - 0.15f, tile.y - 0.55f};
    popup.amount = price;
    this->coinPopups.push_back(popup);
  }
  this->burst(tileCenter(tile), 14, Color{255, 220, 110, 255}, 1.8f, 0.06f, 0.5f);
  return true;
}

BuyResult Game::canBuy(UnitType type, Tile tile) const
{
  if (!isBuildTile(tile) || !this->isUnlocked(type))
    return BuyResult::None;
  if (this->buildingAt(tile))
    return BuyResult::None;
  const Soldier* existing = this->soldierAt(tile);
  if (!existing)
    return BuyResult::Place;
  const int level = this->heroBuildLevel[static_cast<int>(type)];
  if (existing->type == type && existing->level == level && level < unitInfo(type).maxLevel)
    return BuyResult::Merge;
  return BuyResult::None;
}

bool Game::tryBuyUnit(UnitType type, Tile tile)
{
  const BuyResult result = this->canBuy(type, tile);
  const int level = this->heroBuildLevel[static_cast<int>(type)];
  const int cost = unitBuildCost(type, level);
  if (result == BuyResult::None || this->gold < cost)
    return false;
  this->gold -= cost;

  if (result == BuyResult::Merge)
  {
    Soldier* existing = this->findSoldier(tile);
    existing->hp = mergedHp(existing->hp, unitMaxHp(type, level), unitMaxHp(type, level),
                            unitMaxHp(type, level + 1));  // nový je zdravý
    existing->level = level + 1;
    existing->popIn = 1.0f;
    this->burst(tileCenter(tile), 18, Color{255, 220, 110, 255}, 2.5f, 0.06f, 0.6f);
    return true;
  }

  Soldier soldier;
  soldier.type = type;
  soldier.target = this->heroTarget[static_cast<int>(type)];
  soldier.level = level;
  soldier.hp = unitMaxHp(type, level);
  soldier.tile = tile;
  soldier.popIn = 1.0f;
  // Na začátku míří od domečku ven.
  soldier.aimAngle = std::atan2(static_cast<float>(tile.y), static_cast<float>(tile.x));
  this->soldiers.push_back(soldier);
  this->burst(tileCenter(tile), 10, Color{150, 120, 80, 255}, 1.5f, 0.06f, 0.4f);
  return true;
}

bool Game::canMerge(Tile from, Tile to) const
{
  const Soldier* a = this->soldierAt(from);
  const Soldier* b = this->soldierAt(to);
  return a && b && a != b && a->type == b->type && a->level == b->level && a->level < unitInfo(a->type).maxLevel;
}

MoveResult Game::moveSoldier(Tile from, Tile to)
{
  if (from == to || !isBuildTile(to))
    return MoveResult::None;
  Soldier* moving = this->findSoldier(from);
  if (!moving)
    return MoveResult::None;

  if (this->isTileFree(to))
  {
    moving->tile = to;
    moving->popIn = 0.5f;
    return MoveResult::Moved;
  }

  if (!this->canMerge(from, to))
    return MoveResult::None;

  Soldier* target = this->findSoldier(to);
  target->hp = mergedHp(target->hp, moving->hp, unitMaxHp(target->type, target->level),
                        unitMaxHp(target->type, target->level + 1));
  ++target->level;
  target->popIn = 1.0f;
  moving->hp = 0; // zmizí při dalším úklidu
  std::erase_if(this->soldiers, [](const Soldier& soldier) { return soldier.hp <= 0; });
  this->burst(tileCenter(to), 18, Color{255, 220, 110, 255}, 2.5f, 0.06f, 0.6f);
  return MoveResult::Merged;
}

bool Game::consumeSaveRequest()
{
  const bool requested = this->saveRequested;
  this->saveRequested = false;
  return requested;
}

// ---------- Simulace ----------

void Game::update(float dt)
{
  if (this->screen != Screen::Playing)
    return;
  this->step(dt);
  if (this->fast && this->screen == Screen::Playing)
    this->step(dt);  // 2× rychleji: všechno (i zombíci) udělá dva kroky
}

void Game::step(float dt)
{
  this->time += dt;
  this->baseHitFlash = std::max(0.0f, this->baseHitFlash - dt);

  // Zlato.
  this->goldTimer += dt;
  while (this->goldTimer >= this->goldInterval)
  {
    this->goldTimer -= this->goldInterval;
    this->gold += this->goldPerTick;
    CoinPopup popup;
    popup.amount = this->goldPerTick;
    this->coinPopups.push_back(popup);
  }
  for (CoinPopup& popup : this->coinPopups)
    popup.age += dt;
  std::erase_if(this->coinPopups, [](const CoinPopup& popup) { return popup.age > 1.0f; });

  // Kouř z komína.
  this->smokeTimer -= dt;
  if (this->smokeTimer <= 0.0f)
  {
    this->smokeTimer = 0.35f;
    std::uniform_real_distribution<float> jitter(-0.05f, 0.05f);
    Particle smoke;
    smoke.position = {0.24f + jitter(this->random), -0.62f};
    smoke.velocity = {0.12f + jitter(this->random), -0.35f};
    smoke.life = 2.2f;
    smoke.size = 0.07f;
    smoke.grow = 2.5f;
    smoke.color = Color{200, 200, 200, 150};
    this->particles.push_back(smoke);
  }

  // Vlny: před každou je WAVE_BREAK sekund klidu; zombíci vlny pak vycházejí rovnoměrně
  // přes celou její délku, první hned na začátku.
  this->waveBanner = std::max(0.0f, this->waveBanner - dt);
  if (this->betweenWaves && this->wave < WAVE_COUNT && this->time >= this->nextWaveTime)
  {
    ++this->wave;
    this->waveStartTime = this->nextWaveTime;
    this->waveSpawned = 0;
    this->betweenWaves = false;
    this->waveBanner = WAVE_BANNER_TIME;
  }
  if (this->wave >= 1 && !this->betweenWaves)
  {
    const WaveInfo& info = WAVES[this->wave - 1];
    const int total = waveTotal(info);
    const float elapsed = this->time - this->waveStartTime;
    const float spacing = info.duration / static_cast<float>(total);
    const int due = std::min(total, 1 + static_cast<int>(elapsed / spacing));
    while (this->waveSpawned < due)
    {
      // Velcí rovnoměrně rozložení mezi všemi, malé svině rovnoměrně mezi zbylými.
      const int i = this->waveSpawned;
      const int bigSoFar = (i + 1) * info.bigZombies / total;  // kolik velkých je mezi 0..i
      const bool big = bigSoFar > i * info.bigZombies / total;
      int type = big ? ZOMBIE_BIG : ZOMBIE_BASIC;
      if (!big && info.smallZombies > 0)
      {
        const int rank = i - bigSoFar;  // pořadí mezi nevelkými
        const int others = total - info.bigZombies;
        if ((rank + 1) * info.smallZombies / others > rank * info.smallZombies / others)
          type = ZOMBIE_SMALL;
      }
      this->spawnZombie(type);
      ++this->waveSpawned;
    }
    if (elapsed >= info.duration && this->wave < WAVE_COUNT)
    {
      // Vlna přežitá až do konce = dohraná; pak klid před další.
      this->persistent.wavesCompleted = std::max<int64_t>(this->persistent.wavesCompleted, this->wave);
      this->betweenWaves = true;
      this->nextWaveTime = this->waveStartTime + info.duration + WAVE_BREAK;
    }
  }

  this->updateSoldiers(dt);
  this->updateBuildings(dt);
  this->updateBullets(dt);
  this->updateZombies(dt);
  this->updateParticles(dt);

  std::erase_if(this->zombies, [](const Zombie& zombie) { return zombie.hp <= 0; });
  std::erase_if(this->soldiers, [](const Soldier& soldier) { return soldier.hp <= 0; });
  std::erase_if(this->buildings, [](const Building& building) { return building.hp <= 0; });

  if (this->baseHp <= 0)
  {
    this->baseHp = 0;
    this->screen = Screen::GameOver;
    this->saveRequested = true;
    this->dragging = false;
    this->burst({0, 0}, 40, Color{120, 80, 40, 255}, 3.0f, 0.09f, 1.0f);
  }
  else if (this->wave == WAVE_COUNT && this->waveSpawned == waveTotal(WAVES[WAVE_COUNT - 1]) && this->zombies.empty())
  {
    // Poslední vlna celá vyšla a všichni zombíci jsou mrtví.
    this->screen = Screen::Victory;
    this->persistent.wavesCompleted = WAVE_COUNT;
    this->saveRequested = true;
    this->dragging = false;
    this->burst({0, -0.5f}, 50, Color{255, 220, 110, 255}, 4.0f, 0.08f, 1.5f);
  }
}

void Game::burst(Vector2 position, int count, Color color, float speed, float size, float life)
{
  std::uniform_real_distribution<float> angle(0.0f, 2.0f * PI);
  std::uniform_real_distribution<float> factor(0.3f, 1.0f);
  for (int i = 0; i < count; ++i)
  {
    const float a = angle(this->random);
    const float s = speed * factor(this->random);
    Particle particle;
    particle.position = position;
    particle.velocity = {std::cos(a) * s, std::sin(a) * s};
    particle.life = life * factor(this->random);
    particle.size = size * factor(this->random);
    particle.color = color;
    this->particles.push_back(particle);
  }
}

void Game::updateParticles(float dt)
{
  for (Particle& particle : this->particles)
  {
    particle.age += dt;
    particle.position.x += particle.velocity.x * dt;
    particle.position.y += particle.velocity.y * dt;
    particle.velocity.x *= 1.0f - std::min(1.0f, 3.0f * dt);
    particle.velocity.y *= 1.0f - std::min(1.0f, 3.0f * dt);
  }
  std::erase_if(this->particles, [](const Particle& particle) { return particle.age >= particle.life; });
}

void Game::spawnZombie(int type)
{
  std::uniform_real_distribution<float> angleDistribution(0.0f, 2.0f * PI);
  const float angle = angleDistribution(this->random);
  Zombie zombie;
  zombie.id = this->nextZombieId++;
  zombie.type = type;
  zombie.hp = ZOMBIE_TYPES[type].hp;
  zombie.attackCooldown = ZOMBIE_TYPES[type].attackInterval * 0.5f;
  // Kolem celé plochy na stavění, kousek za okrajem obrazovky.
  const Vector2 center = this->bounds.center();
  const float radius =
    std::hypot(this->bounds.width() * 0.5f, this->bounds.height() * 0.5f) + SPAWN_MARGIN;
  zombie.position = {center.x + std::cos(angle) * radius, center.y + std::sin(angle) * radius};
  this->burst(zombie.position, 10, Color{96, 74, 48, 255}, 1.4f, 0.06f, 0.6f);  // hlína, jak vylézá
  zombie.walkPhase = angle * 3.0f;
  this->zombies.push_back(zombie);
  this->persistent.zombiesSeen[ZOMBIE_TYPES[type].key] = 1;  // hráč ho viděl bojovat
}

void Game::updateSoldiers(float dt)
{
  for (Soldier& soldier : this->soldiers)
  {
    soldier.hitFlash = std::max(0.0f, soldier.hitFlash - dt);
    soldier.muzzleFlash = std::max(0.0f, soldier.muzzleFlash - dt);
    soldier.popIn = std::max(0.0f, soldier.popIn - dt * 3.0f);
    soldier.cooldown = std::max(0.0f, soldier.cooldown - dt);

    const Vector2 position = tileCenter(soldier.tile);
    Zombie* target = nullptr;
    float best = 1e9f;
    float bestDanger = -1.0f;
    for (Zombie& zombie : this->zombies)
    {
      if (zombie.hp <= 0 || !isInRange(soldier.tile, unitInfo(soldier.type).range, zombie.position))
        continue;
      const float d = distance(position, zombie.position);
      if (soldier.target == TargetMode::Dangerous)
      {
        // Nejnebezpečnější = kdo nejvíc zraňuje za sekundu; při shodě ten bližší.
        const ZombieInfo& kind = ZOMBIE_TYPES[zombie.type];
        const float danger = kind.damage / kind.attackInterval;
        if (danger < bestDanger || (danger == bestDanger && d > best))
          continue;
        bestDanger = danger;
        best = d;
        target = &zombie;
      }
      else if (d <= best)
      {
        best = d;
        target = &zombie;
      }
    }
    if (!target)
      continue;

    soldier.aimAngle = std::atan2(target->position.y - position.y, target->position.x - position.x);
    if (soldier.cooldown <= 0.0f)
    {
      const UnitInfo& info = unitInfo(soldier.type);
      soldier.cooldown = info.attackInterval[soldier.level - 1];
      soldier.muzzleFlash = 0.08f;
      const Vector2 muzzle = {position.x + std::cos(soldier.aimAngle) * 0.38f,
                              position.y + std::sin(soldier.aimAngle) * 0.38f};
      Bullet bullet;
      bullet.position = muzzle;
      bullet.previous = muzzle;
      bullet.targetId = target->id;
      bullet.damage = unitDamage(soldier.type, soldier.level);
      bullet.speed = info.projectileSpeed;
      bullet.rocket = soldier.type == UnitType::Rocketeer;
      bullet.sniper = soldier.type == UnitType::Sniper;
      this->bullets.push_back(bullet);
    }
  }
}

Zombie* Game::findZombie(int id)
{
  for (Zombie& zombie : this->zombies)
    if (zombie.id == id && zombie.hp > 0)
      return &zombie;
  return nullptr;
}

void Game::killZombie(Zombie& zombie)
{
  zombie.hp = 0;
  ++this->kills;
  const int earnings = ZOMBIE_TYPES[zombie.type].earnings;
  this->earnedThisRun += earnings;
  this->persistent.totalEarnings += earnings;
  this->burst(zombie.position, 16, Color{110, 150, 80, 255}, 2.2f, 0.07f, 0.7f);
  this->burst(zombie.position, 8, Color{120, 20, 20, 255}, 1.6f, 0.05f, 0.6f);
}

void Game::updateBullets(float dt)
{
  std::erase_if(this->bullets, [&](Bullet& bullet) {
    Zombie* target = this->findZombie(bullet.targetId);
    if (!target)
      return true; // cíl už je mrtvý
    bullet.previous = bullet.position;
    if (bullet.rocket)
    {
      // Kouřová stopa za raketou.
      Particle smoke;
      smoke.position = bullet.position;
      smoke.life = 0.5f;
      smoke.size = 0.04f;
      smoke.grow = 2.0f;
      smoke.color = Color{180, 180, 180, 160};
      this->particles.push_back(smoke);
    }
    if (!moveTowards(bullet.position, target->position, bullet.speed * dt))
      return false;
    target->hp -= bullet.damage;
    target->hitFlash = 0.12f;
    this->burst(target->position, 4, Color{130, 25, 25, 255}, 1.2f, 0.04f, 0.3f);
    if (bullet.rocket)
    {
      this->burst(target->position, 18, Color{255, 170, 40, 255}, 2.8f, 0.08f, 0.45f);
      this->burst(target->position, 8, Color{90, 85, 80, 200}, 1.5f, 0.1f, 0.8f);
    }
    if (target->hp <= 0)
      this->killZombie(*target);
    return true;
  });
}

void Game::updateZombies(float dt)
{
  for (Zombie& zombie : this->zombies)
  {
    if (zombie.hp <= 0)
      continue;
    zombie.hitFlash = std::max(0.0f, zombie.hitFlash - dt);
    zombie.attackAnim = std::max(0.0f, zombie.attackAnim - dt);
    zombie.riseAnim = std::max(0.0f, zombie.riseAnim - dt * 1.5f);

    // Cíl: nejbližší hrdina, budova, nebo domeček.
    Soldier* targetSoldier = nullptr;
    Building* targetBuilding = nullptr;
    Vector2 targetPosition = {0, 0};
    float targetDistance = distance(zombie.position, targetPosition);
    float reach = BASE_REACH;
    for (Soldier& soldier : this->soldiers)
    {
      if (soldier.hp <= 0)
        continue;
      const Vector2 position = tileCenter(soldier.tile);
      const float d = distance(zombie.position, position);
      if (d < targetDistance)
      {
        targetDistance = d;
        targetPosition = position;
        targetSoldier = &soldier;
        reach = SOLDIER_REACH;
      }
    }
    for (Building& building : this->buildings)
    {
      if (building.hp <= 0)
        continue;
      const Vector2 position = tileCenter(building.tile);
      const float d = distance(zombie.position, position);
      if (d < targetDistance)
      {
        targetDistance = d;
        targetPosition = position;
        targetSoldier = nullptr;
        targetBuilding = &building;
        reach = BUILDING_REACH;
      }
    }

    reach += (ZOMBIE_TYPES[zombie.type].size - 1.0f) * 0.15f;
    if (targetDistance > 0.0f)
      zombie.facing = {(targetPosition.x - zombie.position.x) / targetDistance,
                       (targetPosition.y - zombie.position.y) / targetDistance};

    if (targetDistance > reach)
    {
      const float step = std::min(ZOMBIE_TYPES[zombie.type].speed * dt, targetDistance - reach);
      zombie.position.x += zombie.facing.x * step;
      zombie.position.y += zombie.facing.y * step;
      zombie.walkPhase += dt * 7.0f;
      zombie.attackCooldown = ZOMBIE_TYPES[zombie.type].attackInterval * 0.5f;
      continue;
    }

    zombie.attackCooldown -= dt;
    if (zombie.attackCooldown > 0.0f)
      continue;
    zombie.attackCooldown = ZOMBIE_TYPES[zombie.type].attackInterval;
    zombie.attackAnim = 0.2f;
    const Vector2 impact = {zombie.position.x + zombie.facing.x * 0.4f, zombie.position.y + zombie.facing.y * 0.4f};
    if (targetSoldier)
    {
      targetSoldier->hp -= ZOMBIE_TYPES[zombie.type].damage;
      targetSoldier->hitFlash = 0.15f;
      this->burst(impact, 6, Color{150, 20, 20, 255}, 1.4f, 0.045f, 0.35f);
      if (targetSoldier->hp <= 0)
        this->burst(tileCenter(targetSoldier->tile), 14, Color{80, 100, 50, 255}, 2.0f, 0.06f, 0.6f);
    }
    else if (targetBuilding)
    {
      targetBuilding->hp -= ZOMBIE_TYPES[zombie.type].damage;
      targetBuilding->hitFlash = 0.2f;
      this->burst(impact, 8, Color{140, 95, 50, 255}, 1.6f, 0.05f, 0.45f);
      if (targetBuilding->hp <= 0)
        this->burst(tileCenter(targetBuilding->tile), 24, Color{120, 80, 40, 255}, 2.4f, 0.08f, 0.8f);
    }
    else
    {
      if (!this->invincibleForTest)
        this->baseHp -= ZOMBIE_TYPES[zombie.type].damage;
      this->baseHitFlash = 0.2f;
      this->burst(impact, 8, Color{140, 95, 50, 255}, 1.6f, 0.05f, 0.45f);
    }
  }

  // Zombíci se navzájem odstrkují, aby nestáli v sobě (velcí potřebují víc místa).
  // Seřazení podle x: stačí porovnávat sousedy, kteří jsou blíž než největší mezera
  // (jinak by to s tisíci zombíků bylo moc pomalé).
  float maxSize = 0.0f;
  for (const ZombieInfo& type : ZOMBIE_TYPES)
    maxSize = std::max(maxSize, type.size);
  const float maxGap = 0.225f * 2.0f * maxSize;
  std::vector<int> order(this->zombies.size());
  for (size_t i = 0; i < order.size(); ++i)
    order[i] = static_cast<int>(i);
  std::sort(order.begin(), order.end(), [&](int a, int b) {
    return this->zombies[a].position.x < this->zombies[b].position.x;
  });
  for (size_t oi = 0; oi < order.size(); ++oi)
    for (size_t oj = oi + 1; oj < order.size(); ++oj)
    {
      Zombie& a = this->zombies[order[oi]];
      Zombie& b = this->zombies[order[oj]];
      if (b.position.x - a.position.x >= maxGap)
        break;
      const float minGap = 0.225f * (ZOMBIE_TYPES[a.type].size + ZOMBIE_TYPES[b.type].size);
      const float dx = b.position.x - a.position.x;
      const float dy = b.position.y - a.position.y;
      const float d = std::hypot(dx, dy);
      if (d >= minGap || d == 0.0f)
        continue;
      const float push = (minGap - d) * 0.5f;
      a.position.x -= dx / d * push;
      a.position.y -= dy / d * push;
      b.position.x += dx / d * push;
      b.position.y += dy / d * push;
    }
}
} // namespace game
