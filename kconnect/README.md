# kconnect

Propojení Qt Designeru **Go to slot** s KDevelopem přes session D-Bus.

- `connect.cc` – plugin KDevelopu pro KF6/Qt6; panel **KConnect** obsahuje D-Bus receiver.
- `slotnavigation.cc` – vyhledání slotu přes DUChain, otevření jeho definice, případně vytvoření deklarace a implementace.
- `designer/` – plugin `designer-qt6`; podle oficiálního příkladu Qt 6 **Custom Widget Plugin (Analog Clock)** používá `Q_OBJECT`, `Q_PLUGIN_METADATA`, `Q_INTERFACES` a instalaci do adresáře `plugins/designer`.
- Designer po aktivaci **Go to slot** volá `org.example.receiver`, objekt `/org/example/ReceiverObject`, metodu `navigateToSlot`.

## Sestavení

```sh
make -C kconnect -j4 install
```

Nainstaluje oba pluginy do `kconnect/_library/lib64/qt6/plugins/`.

## Spuštění

V jednom terminálu spusť KDevelop s testovacím formulářem:

```sh
kconnect/start /abc/gibbon/view/examples/example.ui --new-session kconnect-test
```

V druhém terminálu spusť Designer se stejným formulářem:

```sh
kconnect/designer/start /abc/gibbon/view/examples/example.ui
```

Tlačítko **Qt Designer** v panelu KConnect spouští `designer-qt6`, případně `designer6` na distribucích s tímto názvem. Díky sdílenému `QT_PLUGIN_PATH` z `kconnect/start` se doplněk načte automaticky.

## Ověření D-Bus

```sh
qdbus org.example.receiver /org/example/ReceiverObject \
  org.example.ReceiverInterface.navigateToSlot \
  leftButton 'clicked()' ''
```

V informační části panelu KConnect se objeví objekt, signatura signálu a názvy parametrů.

## Navigace a vytváření slotů

Pro událost `upButton / clicked()` KConnect vyhledá metodu `on_upButton_clicked` ve třídě uvedené v posledním aktivním `.ui` souboru. KDevelop musí mít naparsovanou hlavičku a implementaci této třídy; při samostatném otevírání souborů bez projektu je proto otevřete společně s `.ui`.

- Existující definice se otevře a kurzor se přesune na její název.
- Pokud metoda neexistuje, KConnect do hlavičky vloží deklaraci v sekci `private slots:` a do implementace prázdnou definici. Dokumenty uloží a otevře novou definici.
- Názvy a typy parametrů se převezmou ze signatury signálu a hodnot `parameterNames`, například `toggled(bool)` a `checked` vytvoří `on_upButton_toggled(bool checked)`.
- Opakovaná událost nevytvoří duplicitní metodu; vedle DUChain se kontroluje také aktuální text implementace.
- Implementační soubor se určí z existujících definic třídy, případně ze stejného základu názvu jako hlavička (`.cpp`, `.cc`, `.cxx`, `.c++`).

### Testovací fixture

Celý integrační test spustíte příkazem:

```sh
tests/run-kconnect.sh
```

Skript sestaví pluginy, otevře samostatnou KDevelop session, ověří navigaci, vytvoření metody, duplicitní událost i přenos parametru a potom vše uklidí. Před spuštěním ukončete ostatní instance KDevelopu. Pro zachování logu použijte `KEEP_KCONNECT_LOG=1`.

Adresář `kconnect/tests/` obsahuje `example.ui`, `dialog.h` a `dialog.cpp`. Testy se provádějí na dočasné kopii, aby se fixture neměnila:

```sh
tmp=$(mktemp -d /tmp/kconnect-slot-test.XXXXXX)
cp kconnect/tests/dialog.h kconnect/tests/dialog.cpp kconnect/tests/example.ui "$tmp/"
kconnect/start "$tmp/dialog.cpp" "$tmp/dialog.h" "$tmp/example.ui" \
  --new-session kconnect-slots-test
```

Po naparsování zdrojů lze otestovat:

```sh
# Navigace na existující metodu
qdbus org.example.receiver /org/example/ReceiverObject \
  org.example.ReceiverInterface.navigateToSlot firstButton 'clicked()' ''

# Vytvoření nové metody
qdbus org.example.receiver /org/example/ReceiverObject \
  org.example.ReceiverInterface.navigateToSlot upButton 'clicked()' ''

# Parametr a ochrana proti duplicitnímu vytvoření
qdbus org.example.receiver /org/example/ReceiverObject \
  org.example.ReceiverInterface.navigateToSlot upButton 'toggled(bool)' checked
```

## Reference

- [Qt 6: Custom Widget Plugin Example (Analog Clock)](https://doc.qt.io/qt-6/qtdesigner-customwidgetplugin-example.html)
