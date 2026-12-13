# Titulek terminalu s adresarem projektu

Pro projekt **boef** pouzivame jako titulek okna terminalu **`/abc/boef`**.

MATE Terminal muze dynamicke titulky ignorovat (`title-mode='ignore'`). Proto
nemenime globalni nastaveni terminalu, ale nastavime vlastnost `_NET_WM_NAME`
primo na aktivnim X okne pomoci `xdotool`.

## Nastaveni pro tento projekt

Prikaz spustte v terminalu, jehoz titulek chcete zmenit:

```sh
xdotool set_window --name '/abc/boef' "$(xdotool getactivewindow)"
```

Overeni:

```sh
xdotool getactivewindow getwindowname
```

Vystup ma byt:

```text
/abc/boef
```

## Automaticky podle korene Git projektu

Stejny postup lze pouzit i v jinem projektu:

```sh
PROJECT_DIR=$(git rev-parse --show-toplevel)
xdotool set_window --name "$PROJECT_DIR" "$(xdotool getactivewindow)"
```

Prikaz je potreba spoustet v adresari uvnitr prislusneho Git repozitare.

## Primocary Python skript pro Claude Code

Nasledujici skript lze spustit primo nastrojem Bash v Claude Code. Najde koren
aktualniho Git projektu a nastavi jej jako titulek prave aktivniho X okna:

```sh
python3 -I - <<'PY'
import subprocess

root = subprocess.check_output(
    ["git", "rev-parse", "--show-toplevel"], text=True
).strip()
window = subprocess.check_output(
    ["xdotool", "getactivewindow"], text=True
).strip()
subprocess.run(
    ["xdotool", "set_window", "--name", root, window], check=True
)
PY
```

Pred spustenim musi byt aktivni okno terminalu s touto konverzaci. Skript
nastavi titulek prave aktivniho okna, takze pri prepnuti do jine aplikace by
zmenil titulek te druhe aplikace.

## Poznamky

- Vyzaduje se program `xdotool` (na Fedore jej poskytuje balicek `xdotool`).
- Zmena plati jen pro aktualni X okno; v novem terminalu se prikaz spusti znovu.
- Neni potreba menit profil MATE Terminalu ani pouzivat terminalove OSC
  ridici sekvence, ktere mohou byt nastavenim `title-mode='ignore'` potlaceny.
