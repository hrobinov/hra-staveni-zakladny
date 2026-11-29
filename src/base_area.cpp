// Plocha na stavění: 8 políček kolem domečku + políčka koupená v Dlouhodobých vylepšeních.

#include <algorithm>
#include <cstdlib>
#include <string>

#include "game.h"

namespace game
{
namespace
{
std::string tileKey(Tile tile)
{
  return std::to_string(tile.x) + "," + std::to_string(tile.y);
}

bool parseTileKey(const std::string& key, Tile& tile)
{
  const char* text = key.c_str();
  char* end = nullptr;
  tile.x = static_cast<int>(std::strtol(text, &end, 10));
  if (end == text || *end != ',')
    return false;
  const char* second = end + 1;
  tile.y = static_cast<int>(std::strtol(second, &end, 10));
  return end != second && *end == '\0';
}
} // namespace

std::vector<Tile> getBuildTiles(const GameState& state)
{
  std::vector<Tile> tiles;
  for (int y = -1; y <= 1; ++y)
    for (int x = -1; x <= 1; ++x)
      if (x != 0 || y != 0)
        tiles.push_back({x, y});
  for (const auto& [key, owned] : state.extraTiles)
  {
    Tile tile;
    if (owned > 0 && parseTileKey(key, tile) && !(tile.x == 0 && tile.y == 0) &&
        std::find(tiles.begin(), tiles.end(), tile) == tiles.end())
      tiles.push_back(tile);
  }
  return tiles;
}

bool isOwnedTile(const GameState& state, Tile tile)
{
  if (tile.x == 0 && tile.y == 0)
    return true;
  const std::vector<Tile> tiles = getBuildTiles(state);
  return std::find(tiles.begin(), tiles.end(), tile) != tiles.end();
}

std::vector<Tile> getExpansionCandidates(const GameState& state)
{
  std::vector<Tile> owned = getBuildTiles(state);
  owned.push_back({0, 0});
  std::vector<Tile> candidates;
  for (const Tile& tile : owned)
    for (int dy = -1; dy <= 1; ++dy)
      for (int dx = -1; dx <= 1; ++dx)
      {
        const Tile next = {tile.x + dx, tile.y + dy};
        if (std::find(owned.begin(), owned.end(), next) == owned.end() &&
            std::find(candidates.begin(), candidates.end(), next) == candidates.end())
          candidates.push_back(next);
      }
  return candidates;
}

bool buyExtraTile(GameState& state, Tile tile)
{
  const std::vector<Tile> candidates = getExpansionCandidates(state);
  if (std::find(candidates.begin(), candidates.end(), tile) == candidates.end() || state.totalEarnings < TILE_PRICE)
    return false;
  state.totalEarnings -= TILE_PRICE;
  state.extraTiles[tileKey(tile)] = 1;
  return true;
}

AreaBounds getAreaBounds(const GameState& state)
{
  AreaBounds bounds;
  for (const Tile& tile : getBuildTiles(state))
  {
    bounds.minX = std::min(bounds.minX, tile.x);
    bounds.minY = std::min(bounds.minY, tile.y);
    bounds.maxX = std::max(bounds.maxX, tile.x);
    bounds.maxY = std::max(bounds.maxY, tile.y);
  }
  return bounds;
}
} // namespace game
