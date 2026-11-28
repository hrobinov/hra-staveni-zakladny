# Stavění základny

Hra o stavění základny, která běží v prohlížeči.

## Spuštění

Ve složce projektu spusť jednoduchý server:

```
python -m http.server 8080
```

Pak otevři v prohlížeči <http://localhost:8080>.

## Struktura

- `index.html`: hlavní menu
- `css/style.css`: vzhled
- `js/save.js`: ukládání a načítání postupu (`Game.state`, `Game.save()`, `Game.load()`, `Game.reset()`)
- `js/main.js`: ovládání hlavního menu

## Ukládání

Celý stav hry je v objektu `Game.state` (vylepšení, budovy, hrdinové, suroviny...).
Tlačítko **Konec** ho celý uloží do prohlížeče a při dalším spuštění se automaticky načte.
Nové části stavu stačí přidat do `createDefaultState()` v `js/save.js`.
