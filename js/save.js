// Ukládání a načítání postupu hry.
//
// Celý stav hry je jeden objekt `Game.state`. Cokoli, co do něj přidáš
// (vylepšení, budovy, hrdinové, suroviny...), se při ukládání uloží celé
// a při dalším spuštění se zase načte. Nic dalšího registrovat nemusíš.

(function () {
  const SAVE_KEY = 'hra-staveni-zakladny.save';
  const SAVE_VERSION = 1;

  // Výchozí stav nové hry. Nové části stavu přidávej sem.
  function createDefaultState() {
    return {
      upgrades: {},   // dlouhodobá vylepšení, např. { tezba: 3 }
      buildings: {},  // odemčené / postavené budovy
      heroes: {},     // hrdinové a jejich úrovně
      resources: {},  // suroviny
      stats: {
        gamesStarted: 0,
      },
    };
  }

  // Doplní do načteného stavu klíče, které v uložené hře ještě nebyly
  // (např. když přidáš novou funkci a hráč má starou uloženou hru).
  function mergeDefaults(defaults, loaded) {
    if (typeof loaded !== 'object' || loaded === null || Array.isArray(loaded)) {
      return defaults;
    }
    const result = { ...defaults };
    for (const key of Object.keys(loaded)) {
      const def = defaults[key];
      const val = loaded[key];
      const bothObjects =
        typeof def === 'object' && def !== null && !Array.isArray(def) &&
        typeof val === 'object' && val !== null && !Array.isArray(val);
      result[key] = bothObjects ? mergeDefaults(def, val) : val;
    }
    return result;
  }

  function save() {
    const data = {
      version: SAVE_VERSION,
      savedAt: new Date().toISOString(),
      state: Game.state,
    };
    try {
      localStorage.setItem(SAVE_KEY, JSON.stringify(data));
      Game.lastSavedAt = data.savedAt;
      return true;
    } catch (err) {
      console.error('Hru se nepodařilo uložit:', err);
      return false;
    }
  }

  function load() {
    let raw = null;
    try {
      raw = localStorage.getItem(SAVE_KEY);
    } catch (err) {
      console.error('Uloženou hru se nepodařilo přečíst:', err);
    }

    if (!raw) {
      Game.state = createDefaultState();
      Game.lastSavedAt = null;
      return false;
    }

    try {
      const data = JSON.parse(raw);
      Game.state = mergeDefaults(createDefaultState(), data.state);
      Game.lastSavedAt = data.savedAt || null;
      return true;
    } catch (err) {
      console.error('Uložená hra je poškozená, začínám novou:', err);
      Game.state = createDefaultState();
      Game.lastSavedAt = null;
      return false;
    }
  }

  function reset() {
    try {
      localStorage.removeItem(SAVE_KEY);
    } catch (err) {
      console.error('Uloženou hru se nepodařilo smazat:', err);
    }
    Game.state = createDefaultState();
    Game.lastSavedAt = null;
  }

  window.Game = {
    state: createDefaultState(),
    lastSavedAt: null,
    save,
    load,
    reset,
  };
})();
