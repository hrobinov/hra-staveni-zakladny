#pragma once

#include <cstdint>
#include <map>
#include <string>

// Celý stav hry, který se ukládá.
//
// Když přidáš novou věc (nové vylepšení, budovu, surovinu...), stačí ji
// zapsat do jedné z map. Když přidáš úplně nové pole, přidej ho i do
// serialize() a bude se samo ukládat i načítat.
struct GameState
{
  std::string name;          // jméno hry (zadané při Vytvořit hru)
  int64_t lastPlayed = 0;    // kdy se naposledy hrálo (sekundy od roku 1970), řadí seznam v Načíst hru
  std::map<std::string, int64_t> upgrades;  // dlouhodobá vylepšení, např. upgrades["tezba"] = 3
  std::map<std::string, int64_t> buildings;  // odemčené / postavené budovy
  std::map<std::string, int64_t> heroes;     // hrdinové a jejich úrovně
  std::map<std::string, int64_t> resources;  // suroviny
  std::map<std::string, int64_t> extraTiles; // koupená políčka na stavění navíc, klíč "x,y"
  std::map<std::string, int64_t> zombiesSeen; // druhy zombíků, které hráč viděl bojovat
  int64_t gamesStarted = 0;
  int64_t totalEarnings = 0;  // celkové výdělky: penízek za každého zabitého zombíka
  int64_t wavesCompleted = 0; // nejvyšší dohraná vlna (ukazuje se v menu Vlny)

  template <class Archive>
  void serialize(Archive& archive)
  {
    archive.field("name", this->name);
    archive.field("lastPlayed", this->lastPlayed);
    archive.field("totalEarnings", this->totalEarnings);
    archive.field("wavesCompleted", this->wavesCompleted);
    archive.field("upgrades", this->upgrades);
    archive.field("buildings", this->buildings);
    archive.field("heroes", this->heroes);
    archive.field("resources", this->resources);
    archive.field("extraTiles", this->extraTiles);
    archive.field("zombiesSeen", this->zombiesSeen);
    archive.field("gamesStarted", this->gamesStarted);
  }
};
