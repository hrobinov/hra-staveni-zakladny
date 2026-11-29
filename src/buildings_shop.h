#pragma once

#include "game_state.h"

// Obchod „Budovy“ v hlavním menu: za celkové výdělky se tu vylepšuje domeček
// a odemykají budovy, které se pak dají stavět ve hře.

enum class BuildingsShopResult
{
  None,
  Back,
  Purchased,  // něco se koupilo (je potřeba uložit)
};

BuildingsShopResult drawBuildingsShop(GameState& state);
