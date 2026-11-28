// Hlavní menu.

(function () {
  const saveInfo = document.getElementById('save-info');
  const exitOverlay = document.getElementById('exit-overlay');

  function formatDate(iso) {
    const d = new Date(iso);
    if (Number.isNaN(d.getTime())) return '';
    return d.toLocaleString('cs-CZ');
  }

  function updateSaveInfo() {
    saveInfo.textContent = Game.lastSavedAt
      ? 'Naposledy uloženo: ' + formatDate(Game.lastSavedAt)
      : 'Zatím žádná uložená hra';
  }

  function exitGame() {
    const ok = Game.save();
    updateSaveInfo();
    document.getElementById('exit-heading').textContent = ok ? 'Hra uložena' : 'Uložení selhalo';
    exitOverlay.querySelector('.dialog-text').textContent = ok
      ? 'Veškerý postup byl uložen. Okno teď můžeš zavřít.'
      : 'Hru se nepodařilo uložit. Prohlížeč možná blokuje ukládání dat.';
    exitOverlay.hidden = false;
    exitOverlay.querySelector('[data-action="back"]').focus();
  }

  // Tlačítka zatím nic nedělají; sem se později doplní jednotlivé obrazovky.
  const actions = {
    start() {},
    upgrades() {},
    buildings() {},
    heroes() {},
    exit: exitGame,
    back() {
      exitOverlay.hidden = true;
    },
  };

  document.addEventListener('click', (event) => {
    const button = event.target.closest('[data-action]');
    if (!button) return;
    const action = actions[button.dataset.action];
    if (action) action();
  });

  Game.load();
  updateSaveInfo();
})();
