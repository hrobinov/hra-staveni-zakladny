# Stavění základny

Desktopová hra o stavění základny v C++ s knihovnou [raylib](https://www.raylib.com/).

## Spuštění

**VS Code:** otevři složku projektu a zmáčkni **F5**. Hra se sestaví a spustí s debuggerem.
Potřeba je Visual Studio s C++ (MSVC + CMake) a ve VS Code rozšíření *C/C++* (`ms-vscode.cpptools`).

**Ručně:**

```
.\scripts\build.ps1                  # Debug  -> build\Debug\hra-staveni-zakladny.exe
.\scripts\build.ps1 -Config Release  # Release (bez konzole) -> build\Release\hra-staveni-zakladny.exe
```

Při prvním sestavení CMake stáhne raylib 5.5 (ověřuje se kontrolním součtem).

**Visual Studio:** *File → Open → Folder…* a vybrat složku projektu (CMake projekt).

## Struktura

- `src/main.cpp`: hlavní smyčka a hlavní menu
- `src/gui.h`, `src/gui.cpp`: vzhled (panely, tlačítka, fonty)
- `src/game_state.h`: celý stav hry, který se ukládá
- `src/save.h`, `src/save.cpp`: ukládání a načítání

## Ukládání

Tlačítko **Konec** uloží celý stav hry (vylepšení, budovy, hrdinové, suroviny...)
do `%APPDATA%\HraStaveniZakladny\save.txt` a hru zavře. Uloží se i při zavření okna křížkem.
Při dalším spuštění se stav automaticky načte.

Nové věci k ukládání se přidávají do `GameState` v `src/game_state.h`:
do jedné z map (např. `upgrades["tezba"] = 3`), nebo jako nové pole, které se zapíše do `serialize()`.

## Vývojářské pomůcky

`hra-staveni-zakladny.exe --screenshot menu.png` vykreslí jeden snímek do obrázku a skončí.
