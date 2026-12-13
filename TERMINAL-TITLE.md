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

## Overeni spravneho okna, kdyz terminal neni aktivni

Pri nastavovani titulku pro `/abc/tiny` (2026-12-13) nebylo aktivni okno
terminalu, ale prohlizec obrazku. Samotne `xdotool getactivewindow` by tedy
prejmenovalo spatne okno. Postup, kterym se da okno nasi konverzace najit:

1. Zjistime tty nasi session: retezec `claude` -> rodicovsky `bash` ->
   `mate-terminal`; `readlink /proc/<claude-pid>/fd/0` da napr. `/dev/pts/1`.
2. Velikost pty: `stty -F /dev/pts/1 size` -> `31 105` (radky sloupce).
3. Vsechna okna MATE Terminalu maji stejny `WM_CLASS` i PID serveru a
   titulek casto jen "MATE Terminal". Okno odpovidajici pty pozname podle
   sirky: `W ~= sloupce * 11 + 23 px` (Monospace 14). 105 sloupcu ->
   1178 px, 123 sloupcu -> 1378 px.
4. Pro kontrolu porovname cwd ostatnich `claude` session: jina session
   (`/abc/boef`, pts/5, 27x123) patri oknu 1378x743; nase (`/abc/tiny`,
   pts/1, 31x105) oknu 1178x851 s titulkem `/abc/boef`.

Konkretne pro `/abc/tiny`:

```sh
xdotool set_window --name '/abc/tiny' 37749949
xdotool getwindowname 37749949     # /abc/tiny
xprop -id 37749949 _NET_WM_NAME    # _NET_WM_NAME(STRING) = "/abc/tiny"
```

Pozor: konkretni ID oken se meni pri kazdem spusteni; spolehliva je
korelace tty/pts -> sirka okna, ne ulozene ID.

Poznamka k OSC: profil ma potvrzeny `title-mode='ignore'`
(`dconf dump /org/mate/terminal/`), takze ani OSC sekvence
`\033]0;...\007` zapsana do pty titulek nezmeni. Proto xdotool.
