#include "game.h"

#include <algorithm>
#include <cmath>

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
  this->houseLevel = game::houseLevel(persistent);
  const HouseLevel& house = houseStats(this->houseLevel);
  this->goldInterval = house.interval;
  this->goldPerTick = house.gold;
  this->baseMaxHp = house.hp;
  this->baseHp = house.hp;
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
  const BuildingInfo& info = buildingInfo(type);
  if (!this->canBuyBuilding(type, tile) || this->gold < info.cost)
    return false;
  this->gold -= info.cost;
  Building building;
  building.type = type;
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
    const BuildingInfo& info = buildingInfo(building.type);
    building.timer -= dt;
    while (building.timer <= 0.0f)
    {
      building.timer += info.interval;
      this->gold += info.goldPerTick;
      CoinPopup popup;
      popup.position = {building.tile.x - 0.15f, building.tile.y - 0.55f};
      popup.amount = info.goldPerTick;
      this->coinPopups.push_back(popup);
    }
  }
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
  if (existing->type == type && existing->level == 1 && unitInfo(type).maxLevel >= 2)
    return BuyResult::Merge;
  return BuyResult::None;
}

bool Game::tryBuyUnit(UnitType type, Tile tile)
{
  const BuyResult result = this->canBuy(type, tile);
  const int cost = unitInfo(type).cost;
  if (result == BuyResult::None || this->gold < cost)
    return false;
  this->gold -= cost;

  if (result == BuyResult::Merge)
  {
    Soldier* existing = this->findSoldier(tile);
    existing->hp = mergedHp(existing->hp, unitMaxHp(type, 1), unitMaxHp(type, 1), unitMaxHp(type, 2));  // nový je zdravý
    existing->level = 2;
    existing->popIn = 1.0f;
    this->burst(tileCenter(tile), 18, Color{255, 220, 110, 255}, 2.5f, 0.06f, 0.6f);
    return true;
  }

  Soldier soldier;
  soldier.type = type;
  soldier.hp = unitMaxHp(type, 1);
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

  // Vlny: zombíci vlny vycházejí rovnoměrně přes celou její délku, první hned na začátku.
  if (this->wave == 0 && this->time >= PREPARATION_TIME)
  {
    this->wave = 1;
    this->waveStartTime = PREPARATION_TIME;
    this->waveSpawned = 0;
  }
  if (this->wave >= 1)
  {
    const WaveInfo& info = WAVES[this->wave - 1];
    const float elapsed = this->time - this->waveStartTime;
    const float spacing = info.duration / static_cast<float>(info.zombies);
    const int due = std::min(info.zombies, 1 + static_cast<int>(elapsed / spacing));
    while (this->waveSpawned < due)
    {
      this->spawnZombie();
      ++this->waveSpawned;
    }
    if (elapsed >= info.duration && this->wave < WAVE_COUNT)
    {
      ++this->wave;
      this->waveStartTime += info.duration;
      this->waveSpawned = 0;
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
  else if (this->wave == WAVE_COUNT && this->waveSpawned == WAVES[WAVE_COUNT - 1].zombies && this->zombies.empty())
  {
    // Poslední vlna celá vyšla a všichni zombíci jsou mrtví.
    this->screen = Screen::Victory;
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

void Game::spawnZombie()
{
  std::uniform_real_distribution<float> angleDistribution(0.0f, 2.0f * PI);
  const float angle = angleDistribution(this->random);
  Zombie zombie;
  zombie.id = this->nextZombieId++;
  // Kolem celé plochy na stavění, kousek za okrajem obrazovky.
  const Vector2 center = this->bounds.center();
  const float radius =
    std::hypot(this->bounds.width() * 0.5f, this->bounds.height() * 0.5f) + SPAWN_MARGIN;
  zombie.position = {center.x + std::cos(angle) * radius, center.y + std::sin(angle) * radius};
  this->burst(zombie.position, 10, Color{96, 74, 48, 255}, 1.4f, 0.06f, 0.6f);  // hlína, jak vylézá
  zombie.walkPhase = angle * 3.0f;
  this->zombies.push_back(zombie);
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
    for (Zombie& zombie : this->zombies)
    {
      if (zombie.hp <= 0 || !isInRange(soldier.tile, unitInfo(soldier.type).range, zombie.position))
        continue;
      const float d = distance(position, zombie.position);
      if (d <= best)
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
      soldier.cooldown = info.attackInterval;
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
  this->earnedThisRun += EARNINGS_PER_KILL;
  this->persistent.totalEarnings += EARNINGS_PER_KILL;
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

    if (targetDistance > 0.0f)
      zombie.facing = {(targetPosition.x - zombie.position.x) / targetDistance,
                       (targetPosition.y - zombie.position.y) / targetDistance};

    if (targetDistance > reach)
    {
      const float step = std::min(ZOMBIE_SPEED * dt, targetDistance - reach);
      zombie.position.x += zombie.facing.x * step;
      zombie.position.y += zombie.facing.y * step;
      zombie.walkPhase += dt * 7.0f;
      zombie.attackCooldown = ATTACK_INTERVAL * 0.5f;
      continue;
    }

    zombie.attackCooldown -= dt;
    if (zombie.attackCooldown > 0.0f)
      continue;
    zombie.attackCooldown = ATTACK_INTERVAL;
    zombie.attackAnim = 0.2f;
    const Vector2 impact = {zombie.position.x + zombie.facing.x * 0.4f, zombie.position.y + zombie.facing.y * 0.4f};
    if (targetSoldier)
    {
      targetSoldier->hp -= ZOMBIE_DAMAGE;
      targetSoldier->hitFlash = 0.15f;
      this->burst(impact, 6, Color{150, 20, 20, 255}, 1.4f, 0.045f, 0.35f);
      if (targetSoldier->hp <= 0)
        this->burst(tileCenter(targetSoldier->tile), 14, Color{80, 100, 50, 255}, 2.0f, 0.06f, 0.6f);
    }
    else if (targetBuilding)
    {
      targetBuilding->hp -= ZOMBIE_DAMAGE;
      targetBuilding->hitFlash = 0.2f;
      this->burst(impact, 8, Color{140, 95, 50, 255}, 1.6f, 0.05f, 0.45f);
      if (targetBuilding->hp <= 0)
        this->burst(tileCenter(targetBuilding->tile), 24, Color{120, 80, 40, 255}, 2.4f, 0.08f, 0.8f);
    }
    else
    {
      this->baseHp -= ZOMBIE_DAMAGE;
      this->baseHitFlash = 0.2f;
      this->burst(impact, 8, Color{140, 95, 50, 255}, 1.6f, 0.05f, 0.45f);
    }
  }

  // Zombíci se navzájem odstrkují, aby nestáli v sobě.
  const float minGap = 0.45f;
  for (size_t i = 0; i < this->zombies.size(); ++i)
    for (size_t j = i + 1; j < this->zombies.size(); ++j)
    {
      Zombie& a = this->zombies[i];
      Zombie& b = this->zombies[j];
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
