#pragma once

#include "game_state.h"

// Obchod „Hrdinové“ v hlavním menu: za celkové výdělky se tu odemykají
// noví hrdinové, kteří se pak objeví v liště dole ve hře.

enum class HeroShopResult
{
  None,
  Back,
  Purchased,  // něco se koupilo (je potřeba uložit)
};

HeroShopResult drawHeroShop(GameState& state);
