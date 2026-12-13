# PLAN: TinyGL a mini-OpenInventor na ToaruOS

> Poznámky a plán, 2026-12-12. Navazuje na port Qt 4.4.3 (`qt4-toaru/`) a na
> zkušenosti s `cmfb` (QWS screen driver nad Yutani).

## TL;DR

- **TinyGL** (fork C-Chads) je čisté C99, ~200 KB zdrojáků, bez závislosti na
  okenním systému. Na ToaruOS jde zkompilovat prakticky bez zásahu.
- Integrace s Yutani: předat buffer okna do `ZB_open()`, kreslit, na konci
  `yutani_flip_region()`. Přesně stejný vzor jako `cmfb-yutani.c`.
- Demo: osvětlená rotující kostka / torus, mřížka a osy, orbit kamera.
  **Bez textur a shaderů** — čistá fixed-function OpenGL 1.1 pipeline.
- **Mini-OpenInventor**: retained-mode scénový graf s `SoType`, fieldy a akcemi.
  Není to port Coin3D; cílem je 15–25 uzlů a typový systém jako první třída.
- Odhad: TinyGL demo řádově dny; mini-Inventor týdny podle rozsahu.

---

## 1. TinyGL

### 1.1 Co to je

- Softwarový rasterizér implementující podmnožinu **OpenGL 1.1**: immediate mode,
  matice, clipping, z-buffer, osvětlení, materiály, textury, blending, display
  listy, vertex arrays.
- Původně Fabrice Bellard; doporučený fork:
  **https://github.com/C-Chads/tinygl** (archivovaný 22. 11. 2023, ale stabilní).
- Licence forku: zlib-like (ověřit `LICENSE`; při použití originálu ověřit jeho
  licenci zvlášť).
- Rozsah: 25 souborů `.c`, ~203 KB; největší `ztriangle.c` (~44 KB).
- Závislosti: C99, `sin`/`cos`, `memcpy`, `assert` (lze stubnout), `malloc`/`free`,
  minimální stdio (`msghandling.c` lze stubnout). SDL potřebují jen dema.
- ToaruOS má vše potřebné: v `libm.a` jsou `sin`, `cos`, `sqrt`, `pow`, `atan2`,
  `floor`, `ceil`, `tan`, `log`, `exp`, `fabs` atd.
- Podporované režimy: 16 a 32 bitů; depth buffer je 16bitový a alokuje si ho knihovna.
- **Externí framebuffer**: `ZB_open(xsize, ysize, mode, frame_buffer)` — klíčové pro
  zero-copy kreslení přímo do okna Yutani.

### 1.2 Omezení, která je dobré znát

- Žádné shadery (fixed-function), žádné GLES.
- Žádné mipmapy, filtrování textur, stencil, antialiasing.
- `glPolygonOffset` je no-op → vyhýbat se koplanárním plochám (z-fighting).
- Blending ignoruje alfu; body se kreslí jako čtverce.
- Maximální velikost textury je compile-time, default 256×256
  (`TGL_FEATURE_TEXTURE_POW2=8`) — pokud by se někdy textury použily.
- `ZB_resize` je v README označený jako netestovaný; bezpečnější je ZBuffer
  zavřít a otevřít znovu.
- OpenMP cesty: fork má defaultně `-fopenmp`; na ToaruOSu libgomp není, kompilovat
  bez něj (pragmy se ignorují).
- TinyGL má globální kontext (`glContext`) → jedno okno / jeden kontext.
  Multi-window by vyžadovalo úpravy.

### 1.3 Integrace s Yutani

Vzor převzatý z `qt4-toaru/cmfb/cmfb-yutani.c`:

```c
/* okno */
server = yutani_init();
window = yutani_window_create(server, width, height + decor_top);
init_decorations();
decor_get_bounds(window, &bounds);
content_top = bounds.top_height;

/* GL do obsahu okna (pod titulní lištou) */
ZBuffer *zb = ZB_open(width, height, ZB_MODE_RGBA,
                      window->buffer + content_top * width);
glInit(zb);

/* každý frame */
glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
... kreslení ...
yutani_flip_region(server, window, 0, content_top, width, height);

/* konec */
glClose();
ZB_close(zb);
```

Detaily:

- **Formát pixelů:** ToaruOS má `0xAARRGGBB` (v paměti BGRA). TinyGL v 32bitovém
  režimu podle maker v `zbuffer.c` počítá s ARGB wordem
  `A<<24 | R<<16 | G<<8 | B`, což je v paměti také BGRA. Mělo by to sedět bez
  swapu — **ověřit jednoduchým gradientem**.
- **Šířka musí být násobek 4.** `ZB_open` dělá `xsize & ~3`, ale `linesize`
  počítá z původní šířky; při nenásobném rozměru se rozjede pitch.
  Volit např. 640, 800, 960.
- **Pitch externího bufferu** musí být přesně `width * 4`; Yutani to splňuje.
- **Alfa:** `TGL_COLOR_MASK = 0x00ffffff`, TinyGL píše jen RGB. Pokud by
  kompozitor alfu respektoval, doplnit `0xFF000000` (patch `RGB_TO_PIXEL` nebo
  post-pass). U obyčejného okna to pravděpodobně není potřeba.
- **Dekorace:** horních `content_top` řádků kreslí `libtoaru_decorations`;
  GL buffer začíná až pod nimi. Stejné jako qview.
- **Flip:** `yutani_flip_region(server, window, x, y + content_top, w, h)`.
- **Double buffering:** buď kreslit přímo do `window->buffer` (jako cmfb), nebo
  renderovat do interního bufferu (`ZB_open(..., NULL)`) a před flipem zkopírovat
  přes `ZB_copyFrameBuffer(zb, window->buffer + content_top * width, width * 4)`.
  Druhá varianta dává celistvější framy.
- **Resize:** pro první verzi okno s `YUTANI_WINDOW_FLAG_DISALLOW_RESIZE`;
  `ZB_resize` netestovaný. Později ZBuffer zavřít/otevřít.
- **Vstup:** `yutani_poll_async()`; klávesy/mouse mapovat stejně jako v `cmfb`.
  Dekorační události řešit první (`decor_handle_event_flags`).
- **Časování:** `clock_gettime(CLOCK_MONOTONIC)` + `usleep` na ~50–60 fps;
  pozor na to, že ToaruOS `times()` vrací mikrosekundy.

### 1.4 Build

TinyGL je C, takže hybridní `toaru-gcc` stačí:

```sh
export TOARU_SYSROOT=/abc/boef/_build/toaru-sysroot
export TOARU_GCC_LOCAL=/abc/tiny/_library/gcc_local

CC=/abc/boef/qt4-toaru/hybrid/toaru-gcc
CFLAGS="-O2 -w -fno-strict-aliasing -DTGL_FEATURE_32_BITS=1 -DTGL_FEATURE_16_BITS=0"
INCS="-I toaru-tinygl/tinygl/include"

$CC $CFLAGS $INCS -c toaru-tinygl/tinygl/src/*.c
ar rcs libTinyGL.a *.o
```

Poznámky:

- `-fno-strict-aliasing` kvůli staršímu C kódu; `-fopenmp` nedávat.
- `TGL_FEATURE_TEXTURE_POW2` lze zvýšit, pokud by někdy byly potřeba větší textury
  (nyní záměrně žádné).
- Statický program: `toaru-gcc` linkuje `libc.a`, `libtoaru-compat.a`, `crt0.o`
  a zarovnává ELF přes `toaru-elfpad.py`.
- Dynamický program s dekoracemi: potřeba `libtoaru_yutani.so` a
  `libtoaru_decorations.so` z `$TOARU_SYSROOT/dyn`.
  - `toaru-gxx-dyn` existuje, ale je C++ (přidává libstdc++).
  - **Chybí `toaru-gcc-dyn`** — vytvořit jako kopii `toaru-gxx-dyn` s `gcc`,
    bez C++ include cest a bez libstdc++; jinak stejné: `-Wl,--dynamic-linker=/lib/ld.so`,
    `-Wl,-Ttext-segment=0x40000000`, `-L$SYSROOT/dyn -lc -lm`, `qsort.o`.
- Pokud by se první verze dělala **staticky**, lze vzít `yutani.c` (a případně
  `list.c`, `hashmap.c`, `pex.c`) z `_build/toaru-src/` a kompilovat je přímo
  do dema. Okno pak nemá titulní lištu, ale pro ověření GL to stačí.

### 1.5 Demo

Pořadí:

1. **Headless důkaz**: zkompilovat TinyGL hostitelským gcc a spustit `Raw_Demos`
   `gears`/`helloworld` do souboru. Ověří formát pixelů a matematiku bez ToaruOSu.
2. **Yutani okno + flip**: první frame na obrazovce.
3. **Kostka**: perspektiva, rotace, z-buffer, osvětlení.
4. **Torus + mřížka + osy**: hezčí scéna; torus generovat procedurálně, normály
   analyticky.
5. **Ovládání**: šipky rotace, `+`/`-` zoom, mezerník pauza, Esc zavřít;
   případně tažení myší (orbit).
6. **Volitelně**: FPS/nápověda přes `draw_string` z `libtoaru_graphics` do stejného
   bufferu (2D overlay, ne textura); screenshot/headless test po vzoru
   `cmfb-mem` + `b64`.

Stav pro GL:

```c
glViewport(0, 0, width, height);
glClearColor(0.08f, 0.09f, 0.12f, 1.0f);
glEnable(GL_DEPTH_TEST);
glEnable(GL_CULL_FACE);
glEnable(GL_LIGHTING);
glEnable(GL_LIGHT0);
glEnable(GL_COLOR_MATERIAL);
glEnable(GL_NORMALIZE);
glShadeModel(GL_SMOOTH);
```

Projekce: `glFrustum` + `glTranslatef` stačí; `gluPerspective` v jádru není
(fork má vlastní matematickou knihovnu, ale není nutná).

### 1.6 Rizika / checklist

- [ ] Ověřit pixel format gradientem (ARGB word vs. Yutani BGRA).
- [ ] Šířka okna násobek 4.
- [ ] Alfa kanál (jen pokud kompozitor respektuje alfu).
- [ ] Bez OpenMP / libgomp.
- [ ] Žádný `ZB_resize` — fixed-size okno.
- [ ] `glPolygonOffset` nepoužívat.
- [ ] Výkon v QEMU: TCG je pomalý; s `-enable-kvm -cpu host` na stejném x86-64
      hostu výrazně lepší.
- [ ] Jeden GL kontext = jedno okno.

---

## 2. Mini-OpenInventor (pracovně „Tiny Inventor“)

### 2.1 Motivace a rozsah

OpenInventor/Coin3D je v jádru **retained-mode scénový graf + typový systém +
field metadata + akce**. TinyGL je jen rasterizér, který na konci dostane
`glBegin/glEnd`. To je správné rozdělení vrstev.

Cíl není portovat Coin3D (velká C++ knihovna se stovkami tříd, enginy, draggery,
VRML97). Cíl je **napodobenina s 15–25 uzly**, na které se dá pohodlně hrát s
typovými informacemi:

- registr typů podle jména, `isOfType`, `createInstance`,
- fieldy s metadaty a generickým get/set,
- dynamické vytváření uzlů, výpis typové hierarchie, klonování,
- později textová serializace (subset `.iv`) a zpětné načtení,
- případně type inspector / dump scény.

Tohle je přirozený testovací terč pro RTTI, reflexi a metadata — ať už v C++,
C nebo v C--/cmm.

### 2.2 Architektura

**Typový systém**

```c
typedef struct SoType {
    const char *name;
    const struct SoType *parent;
    struct SoNode *(*create)(void);
} SoType;

int so_type_is_of(const SoType *t, const SoType *base) {
    for (; t; t = t->parent)
        if (t == base) return 1;
    return 0;
}
```

- Explicitní registrace (`so_init_types()`), nezáviset na pořadí statických
  konstruktorů — důležité zejména u vlastního kompilátoru.
- Volitelně číselné ID pro rychlé porovnání.

**Fieldy**

Dvě možné cesty:

1. **Věrnější Inventoru**: typed field třídy (`SoSFFloat`, `SoSFVec3f`,
   `SoSFRotation`, `SoSFColor`, `SoMFColor`, …) + per-class `SoFieldData`
   (jméno, typ, offset/accessor). Více kódu, ale hezky se demonstruje
   introspekce.
2. **Jednodušší**: každý uzel má seznam `SoField { name, type, Value }`,
   kde `Value` je tagged union/variant. Generický `getField("translation")`,
   snadný dump i serializace.

Pro první verzi doporučuji variantu 2; typové třídy lze zavést později.

**Uzly**

- `SoNode`, `SoGroup`, `SoSeparator`, `SoSwitch`
- `SoTransform`, `SoTranslation`, `SoRotation`, `SoScale`
- `SoMaterial`, `SoBaseColor`, `SoLightModel`
- `SoDirectionalLight`, `SoPointLight`
- `SoPerspectiveCamera`, `SoOrthographicCamera`
- `SoShape` a potomci: `SoCube`, `SoSphere`, `SoCone`, `SoCylinder`,
  `SoIndexedFaceSet`/`SoFaceSet`, `SoLineSet`
- `SoCoordinate3`, `SoNormal`, `SoMaterialBinding`/`SoNormalBinding`
- pomocné: `SoGetBoundingBoxAction`, později `SoRayPickAction`

**Akce a stav**

- `SoAction` + `SoGLRenderAction`; `SoSeparator` push/pop stavu, `SoGroup`
  prochází děti, `SoShape` emituje GL.
- Stavový stack (elements-lite): modelová matice, materiál, světla, kamera,
  viewport, draw style.
- `SoGetBoundingBoxAction` pro rámování kamery a pozdější picking.
- `SoSearchAction` (najdi uzel podle typu/jména) je malá a užitečná.
- `SoWriteAction` / `.iv` parser až ve vyšší fázi.

**Vlastnictví**

- Strom (ne DAG); `SoGroup` vlastní děti.
- Intrusive `ref()`/`unref()` pro sdílené uzly; vyhnout se cyklům.
- `SoSeparator` typicky vlastní celý podstrom.

### 2.3 Milníky

1. **Typový registr + fieldy** — vytvořit uzel podle jména, vypsat hierarchii
   typů a fieldy; jednotkové testy.
2. **Render akce** — `Separator`/`Transform` + kostka + kamera; první obrázek.
3. **Materiály, světla, tvary** — koule/kužel/válec, normály, smooth shading.
4. **Prohlížeč** — Yutani okno, orbit kamera, zoom, světlo, mřížka; demo scéna.
5. **Volitelně** — bounding box akce, `Switch` animace, ray-pick přes AABB,
   textový `.iv` subset (parser + writer), type inspector.

### 2.4 Demo scéna

- **Sluneční soustava**: root `Separator` → světlo + kamera; slunce (koule);
  planeta = `Separator { Rotation; Translation; Sphere }`; měsíc jako dítě.
  Animace mění rotační fieldy. Bez textur, vizuálně vděčné, ukazuje hierarchii.
- Alternativa: **robotická ruka** — základna/válec, klouby/rotace, boxy;
  ještě lépe ukazuje transformační hierarchii.
- Interakce: orbit kamera (tažení myší), zoom, pauza; volitelně výpis scény
  (typ + fieldy) na klávesu.

### 2.5 Co odložit / nedělat

- Port Coin3D jako celku.
- Enginy, field connections, sensory, draggery, VRML97, LOD.
- Textury a shadery (TinyGL je stejně neumí / nechceme).
- `SoQt`/`SoXt`/`SoWin` — hostitelem je Yutani.
- Plnohodnotný `.iv` a přesný picking hned; nejdřív AABB.

### 2.6 Jazyk a nástroje

- **C++** s hybridním `toaru-gxx` (gnu++98) je nejpřirozenější; `SoType` se
  stejně musí napsat ručně, protože C++ RTTI nedá registr podle jména ani
  field metadata.
- **C** s ručními vtable a `SoType` deskriptory je architektonicky ještě blíž
  Inventoru a dobře se testuje.
- **C--/cmm**: vynikající test virtuálních funkcí, statické inicializace,
  metadat a práce s typy. Registraci typů dělat explicitně.

### 2.7 Rizika

- **Scope creep** — OpenInventor je obrovský; držet minimální sadu uzlů.
- **Únik GL stavu** mezi uzly — akce musí po sobě uklidit (matice, materiál,
  enable flagy).
- **16bitový z-buffer** v TinyGL — rozumný near/far (např. 0,1–100), vyhýbat se
  koplanárním plochám.
- **Výkon** — software rasterizér v QEMU; malá tessellace, malé scény.
- **Vlastnictví uzlů** — strom + refcounting; žádné cykly.
- **Statická inicializace** — explicitní `registerTypes()`, ne konstruktory.

---

## 3. Navržené uspořádání v repu

```
toaru-tinygl/
  tinygl/              # upstream C-Chads fork: src/, include/, LICENSE
  host/
    yutani.c/.h        # okno, dekorace, události, flip
  demo/
    cube.c             # první demo
    torus.c            # hezčí scéna
  scripts/
    build.sh
  README.md

toaru-inventor/
  include/             # SoType, SoField, SoNode, SoAction, ...
  src/
  viewer/
    viewer.c           # Yutani + orbit kamera + scéna
  demo/
    solar.c            # sluneční soustava
  scripts/
    build.sh
  README.md

tests/
  run-tinygl.sh        # build + ramdisk/ISO + QEMU pro TinyGL demo
```

- `toaru-inventor` závisí na `toaru-tinygl` (respektive na `libTinyGL.a` a hostu).
- `_build/` je generovaný; skripty mají používat proměnné
  (`TOARU_SYSROOT`, `TOARU_GCC_LOCAL`, `TOARU_SRC`), ne hardcoded cesty.

## 4. Napojení na stávající infrastrukturu

- Sysroot: `/abc/boef/_build/toaru-sysroot` (hlavičky, `libc.a`, `crt*.o`,
  `libtoaru-compat.a`, `qsort.o`, `dyn/` s `libc.so`, `ld.so`, `libtoaru_*.so`).
- Hybridní nástroje: `qt4-toaru/hybrid/toaru-gcc`, `toaru-gxx`, `toaru-gxx-dyn`;
  doplnit `toaru-gcc-dyn`.
- Vzor hostitele: `qt4-toaru/cmfb/cmfb-yutani.c` + `cmfb.h`.
- Yutani klient: `_build/toaru-src/yutani.c` (pro statickou variantu).
- Balení: `tests/run-toaru.sh` umí vzít binárku + session skript do `/extras`
  a postavit ramdisk/ISO; pro TinyGL buď samostatný `tests/run-tinygl.sh`,
  nebo parametr `APP=` ve stávajícím skriptu.
- Testy: headless backend po vzoru `cmfb-mem.c` (skriptované události, snímek
  přes `b64` a `scripts/b64-to-ppm.py`).
- Fonty: v systému jsou DejaVu TTF; pro případný FPS overlay stačí
  `libtoaru_text` / `draw_string`.

## 5. Otevřená rozhodnutí

- [ ] TinyGL demo staticky (bez dekorací) vs. dynamicky (s dekoracemi)?
- [ ] Vytvořit `toaru-gcc-dyn`, nebo linkovat C demo přes `toaru-gxx-dyn`?
- [ ] Mini-Inventor v C++, C, nebo v C--/cmm?
- [ ] Fieldy jako typed třídy, nebo variant/tagged union?
- [ ] Pevná velikost okna vs. resize (a tím i řešení `ZB_resize`)?
- [ ] `.iv` parser hned, nebo až po funkčním vieweru?
- [ ] Picking jen AABB, nebo později trojúhelníkový?
- [ ] Display listy, nebo čistě immediate mode? (Začít immediate.)
- [ ] Jeden kontext/okno (TinyGL globální `glContext`) — potvrdit jako omezení.

## 6. Reference

- C-Chads TinyGL: https://github.com/C-Chads/tinygl
- Coin3D (inspirace, neportovat): https://github.com/coin3d/coin
- Open Inventor API: `SoType`, `SoField`, `SoFieldData`, `SoAction`,
  `SoGLRenderAction`, `SoGetBoundingBoxAction`, `SoRayPickAction`,
  `SoSearchAction`, `SoWriteAction`.
- Lokální vzory:
  - `qt4-toaru/cmfb/cmfb-yutani.c`, `qt4-toaru/cmfb/cmfb.h`
  - `qt4-toaru/hybrid/toaru-gcc`, `qt4-toaru/hybrid/toaru-gxx-dyn`
  - `qt4-toaru/scripts/build-qview.sh`
  - `_build/toaru-src/yutani.c`
  - `_build/toaru-sysroot/dyn/`
  - `tests/run-toaru.sh`
