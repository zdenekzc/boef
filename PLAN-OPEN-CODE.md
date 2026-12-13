# PLAN: OpenCode-like agent na ToaruOS (mbedTLS)

> Poznámky a plán, 2026-12-12. Navazuje na `PLAN-TINY-INV.md` a na zkušenosti
> s portem Qt 4.4.3 (`qt4-toaru/`).
>
> **Rozhodnuto:** TLS přes **mbedTLS**. Dropbear se pro HTTPS nepoužívá — je to
> SSH server/klient, ne TLS knihovna.

## TL;DR

- Cílem je malý terminálový AI agent ve stylu OpenCode: načítá a edituje soubory,
  spouští a ladí programy, volá LLM API přes HTTPS.
- TLS: **mbedTLS 3.6 LTS** (Apache-2.0, TLS 1.2/1.3, x509, SNI) + vlastní
  minimální HTTP/1.1 klient. Žádný OpenSSL, žádný libcurl pro první verzi.
- JSON: `libtoaru_json`; UI: `libtoaru_rline`; procesy: `fork`/`execve`/`pipe2`;
  ladění: `ptrace` (ToaruOS ho má).
- ToaruOS už má vše klíčové: sockety, `getaddrinfo`, DHCP, `/dev/urandom`,
  `time`/`gmtime`, `fork`/`exec`, `ptrace`, JSON a readline.
- Co chybí: CA certifikáty, TLS knihovna, HTTP klient. CA bundle je potřeba
  přidat do ramdisku.
- Doporučený postup: nejdřív agentní smyčka a nástroje s **HTTP mockem na hostu**
  (bez TLS), pak mbedTLS a reálné API, pak streaming a ptrace debugger.

---

## 1. Cíl a rozsah

### MVP

- Terminálový agent (REPL) v ToaruOSu.
- Několik nástrojů:
  - `read_file`, `write_file`, `list_dir`, `search` (grep),
  - `run` — spustit program, zachytit stdout/stderr, exit code, timeout,
  - `compile` — zavolat boef/cmm,
  - `debug` — nejdřív run + signál/exit code, později ptrace breakpointy.
- LLM API přes HTTPS (Anthropic Messages API nebo OpenAI-compatible).
- Tool-use smyčka: model vrátí tool call, agent ho provede a pošle výsledek zpět.
- Konfigurace endpointu, modelu a API klíče mimo obraz.

### Non-goals pro první verzi

- Plnohodnotný klon OpenCode (TUI, pluginy, LSP, MCP, více poskytovatelů).
- Grafické UI v Yutani (agent je CLI; případně později).
- Vlastní model, trénink, embeddings, RAG.
- Plnohodnotný gdb; pouze minimální ptrace nástroje.
- Port Dropbearu jako „libssl“ — viz níže.

---

## 2. Architektura

```
+-----------------------------+
|  terminál / rline (UI)      |
+--------------+--------------+
               |
+--------------v--------------+
|  agentní smyčka             |
|  - messages, tool schema    |
|  - volba nástroje, retry    |
+--------------+--------------+
               |
     +---------+---------+
     |                   |
+----v------+     +------v----------------+
| LLM klient|     | nástroje              |
| HTTP/TLS  |     | files, run, compile,  |
| mbedTLS   |     | debug (ptrace)        |
+----+------+     +------+----------------+
     |                   |
     v                   v
  síť (TCP)          ToaruOS libc / FS / procesy
```

- **UI** je hloupé: čte řádky, tiskne streamovaný text, zobrazuje potvrzení.
- **Agentní smyčka** drží konverzaci, skládá requesty, parsuje tool calls,
  spouští nástroje a přidává výsledky.
- **LLM klient** je jediná část, která zná TLS a HTTP. Podporuje dva tvary API
  (Anthropic a OpenAI-compatible) za společným rozhraním.
- **Nástroje** jsou oddělené od LLM; každý má jméno, JSON schema a implementaci.
- **Debug** je volitelný modul; v MVP jen spouštění a sběr výstupu.

---

## 3. Co ToaruOS nabízí a co chybí

### Ověřeno v sysrootu / ramdisku

- **Sítě:** `socket`, `connect`, `send`, `recv`, `sendto`, `recvfrom`, `poll`,
  `getaddrinfo`, `gethostbyname`; `fork`, `execve`, `pipe2`, `waitpid`.
- **DHCP:** `/etc/startup.d/40_dhcp.sh` spouští `/bin/dhclient`; ten zapisuje
  `/var/resolv.conf` (řetězce `nameserver`, `/etc/resolv.conf`).
- **QEMU:** `tests/run-toaru.sh` používá
  `-netdev user,id=n0 -device e1000,netdev=n0`; host je na `10.0.2.2`,
  DNS na `10.0.2.3`.
- **Entropie:** kernel vytváří `/dev/random` a `/dev/urandom`
  (řetězce v `kernel.orig`, `random_initialize`).
- **Čas:** `time`, `localtime`, `gmtime`, `gmtime_r`, `localtime_r`.
- **Soubory:** `open`/`read`/`write`, `rename`, `realpath`, `mkstemp`, `getline`,
  `getcwd`, `mkdir`, `unlink`.
- **Ladění:** `ptrace` (syscall 33), `sys/ptrace.h` s `PTRACE_TRACEME`,
  `ATTACH`, `CONT`, `DETACH`, `GETREGS`, `SETREGS`, `PEEKDATA`, `POKEDATA`,
  `SINGLESTEP`.
- **JSON:** `libtoaru_json` (`json_parse`, `json_serialize`, `json_object_set`,
  …); k dispozici jako `$SYSROOT/dyn/libtoaru_json.so`.
- **Readline:** `libtoaru_rline` (`$SYSROOT/dyn/libtoaru_rline.so`).
- **Kuroko:** moduly `socket.so`, `json.krk`, `random.so`, `os.so`, `poll.so`;
  **žádný TLS modul**.
- **Co v obraze není:** CA certifikáty, curl/wget, ssh/dropbear, libssl.

### Omezení, která je potřeba respektovat

- `fcntl(F_SETFL, O_NONBLOCK)` v ToaruOSu nic nedělá → používat blokující
  sockety a časové limity řešit přes `poll`/`select`; mbedTLS net nemá
  spoléhat na neblokující režim.
- Souborové `mmap` není (compat ho dělá jako `malloc` + `pread`); mbedTLS ani
  čtení CA souboru mmap nepotřebuje.
- `sscanf` umí jen `%d`/`%u` → v HTTP/JSON parsech ho nepoužívat.
- `qsort` v libc je rozbitý → do dynamického odkazu přidat opravený `qsort.o`
  (dělá `toaru-gxx-dyn`).
- Pthread condition variables nejsou → agent držet jednovláknový; mbedTLS
  nepotřebuje threading.
- `times()` vrací mikrosekundy (viz Qt compat); pro časování používat
  `clock_gettime`/`gettimeofday`.
- Stock ramdisk nemá CA bundle → dodat vlastní.

## 4. TLS: mbedTLS

### Volba

- **mbedTLS 3.6 LTS** — Apache-2.0, C99, TLS 1.2/1.3, x509, PEM, SNI,
  ECDHE, RSA/ECDSA, AES-GCM, ChaCha20-Poly1305.
- Stačí klientská část; server a nepotřebné moduly vypnout vlastním
  `MBEDTLS_CONFIG_FILE`.
- Minimální sada: `MBEDTLS_SSL_CLI_C`, `MBEDTLS_SSL_TLS_C`,
  `MBEDTLS_SSL_PROTO_TLS1_2`, `MBEDTLS_SSL_PROTO_TLS1_3`,
  `MBEDTLS_SSL_SERVER_NAME_INDICATION`, `MBEDTLS_X509_CRT_PARSE_C`,
  `MBEDTLS_PEM_PARSE_C`, `MBEDTLS_ENTROPY_C`, `MBEDTLS_CTR_DRBG_C`,
  `MBEDTLS_NET_C`, `MBEDTLS_HAVE_TIME`, `MBEDTLS_HAVE_TIME_DATE`.
- Kryptografie: AES-GCM, ChaCha20-Poly1305, SHA-256, RSA, ECDSA, ECDHE.
- Pro první build lze použít výchozí config a zúžit až později.

### Port kroky

1. Stáhnout a pinout release tarball (verze + hash) do `third_party/mbedtls/`.
2. Sestavit `libmbedtls.a` hybridním `toaru-gcc` (mbedTLS má jednoduchý
   Makefile; `make lib CC=... AR=...`, případně ruční seznam `library/*.c`).
3. Přizpůsobit platformu:
   - **entropie:** `/dev/urandom` (default Unix entropy poll); fallback vlastní
     `mbedtls_entropy_add_source` (RDRAND, časový jitter, PID, adresy).
   - **čas:** `time()`/`gmtime()`; certifikáty potřebují správný čas.
   - **síť:** `mbedtls_net_connect` + `getaddrinfo`; blokující sockety.
   - **soubory:** `mbedtls_x509_crt_parse_file` pro CA bundle.
4. Ověřit handshake proti `https://example.com/` nebo hostitelskému
   self-signed serveru (CA do trust store).
5. Teprve pak připojit reálné LLM API.

### CA a validace

- Do ramdisku přidat `/etc/ssl/certs/ca.pem` (Mozilla bundle, nebo jen konkrétní
  root pro API; bundle je robustnější).
- `mbedtls_ssl_conf_authmode(..., MBEDTLS_SSL_VERIFY_REQUIRED)` a
  `mbedtls_ssl_set_hostname()` — nikdy ne `VERIFY_NONE` v produkci.
- Pozor na rotaci CA; pinnutý root je menší, ale křehčí.
- Ověřit čas v guestu (`date`); při špatném RTC validace selže.

### Transport a sockety

- Použít blokující sockety a `poll` pro timeouty; `fcntl(O_NONBLOCK)` je v Toaru
  no-op.
- `mbedtls_net_set_nonblock` nepoužívat; `mbedtls_net_recv_timeout` ověřit.
- Při `EINTR`/`EAGAIN` ošetřit retry.

### Alternativy

- **BearSSL** — menší, bez mallocu, MIT, ale jen TLS 1.2 a ručnější API.
- **wolfSSL** — malý, TLS 1.3, ale GPLv2/commercial.
- **OpenSSL / GnuTLS** — příliš velké a závislostní; nedoporučuji.
- **Dropbear** — SSH, ne TLS; pro HTTPS nevhodné. Lze ho použít jen jako
  SSH server nebo `dbclient -L` tunel k hostitelskému proxy.

---

## 5. HTTP klient

Pro pár REST volání je vlastní HTTP/1.1 klient jednodušší než port libcurl.

### Request

```
POST /v1/messages HTTP/1.1
Host: api.anthropic.com
x-api-key: <klíč>
anthropic-version: 2023-06-01
content-type: application/json
content-length: <N>
connection: close

{ ... JSON ... }
```

- Pro OpenAI-compatible: `Authorization: Bearer <klíč>` a `/v1/chat/completions`.
- Vždy posílat `Host`, `Content-Type`, `Content-Length`, `Connection: close`.
- Tělo sestavit v paměti; `libtoaru_json` umí serializovat do `FILE*`,
  případně použít malý vlastní writer (pozor na čísla jako `double`).

### Response

- Parsovat status line, hlavičky, tělo.
- Podporovat `Content-Length` i `Transfer-Encoding: chunked`.
- Pro streaming SSE číst po řádcích a zpracovávat `data: {...}`; ukončit na
  `data: [DONE]` nebo podle providera.
- Ošetřit `4xx`/`5xx`, `Retry-After`, timeouty a přerušené spojení.

### JSON

- `libtoaru_json`: `json_parse`, `JSON_KEY`, `JSON_IND`, `json_serialize`.
- Pro request je někdy jednodušší malý vlastní serializer (escapování stringů,
  čísla, pole, objekty) než bojovat s `FILE*`.
- Pro response použít `json_parse` a tolerantně kontrolovat typy.

### Poskytovatelé

- **Anthropic Messages API:** `system`, `messages`, `tools`, `tool_use` bloky.
- **OpenAI-compatible:** `messages`, `tools`, `tool_calls`; funguje i pro
  lokální llama.cpp/Ollama.
- Společné rozhraní: `chat(request) -> response` s normalizovanými tool calls;
  provider-specifické je jen skládání requestu a parsování odpovědi.

---

## 6. Agentní smyčka

### Loop

1. Načíst konfiguraci (endpoint, model, max tokens, API klíč).
2. Sestavit systémový prompt + definice nástrojů + historii.
3. Zavolat LLM.
4. Pokud odpověď obsahuje text, vypsat ho.
5. Pokud obsahuje tool calls:
   - ověřit jméno a vstup proti schématu,
   - případně vyžádat potvrzení (write/run),
   - provést nástroj,
   - přidat `tool_result` do historie,
   - pokračovat krokem 3.
6. Pokud odpověď nemá tool calls, vrátit se k uživateli.

### Konfigurace

- `OPENCODE_ENDPOINT`, `OPENCODE_MODEL`, `OPENCODE_MAX_TOKENS`.
- API klíč z `OPENCODE_API_KEY` nebo ze souboru s právy 0600; nikdy do ISO.
- Přepínače `--workspace`, `--yes`, `--no-network`, `--max-steps`.
- Logovat jen metadata; nikdy klíč ani celý obsah souborů bez potvrzení.

### Streaming

- Pro první verzi blokující request bez streamingu.
- SSE přidat později: text se zobrazuje průběžně, tool calls přicházejí
  v deltách a skládají se do jednoho JSONu.
- Pozor na chunked encoding a na řádky rozdělené mezi `read()` voláními.

### Chyby a retry

- Síťové chyby: omezený retry s backoffem (max 2–3 pokusy).
- `429`/`5xx`: respektovat `Retry-After`, jinak backoff.
- Nevalidní JSON nebo tool call: vrátit modelu chybu jako tool result, ne padat.
- Limit kroků (`--max-steps`) a celkový timeout proti zacyklení.

### Kontext

- Historie roste; držet limit (např. 32–64 KB) a starší zprávy zkracovat.
- Velké výstupy nástrojů truncovat (např. 32 KB) s hlavičkou „… zkráceno“.
- Soubory posílat po částech nebo s `offset`/`limit`, ne celé.

---

## 7. Nástroje

### Sada pro MVP

- `read_file(path, offset?, limit?)` — vrátí obsah, případně jen část.
- `write_file(path, content, create?)` — atomicky: tmp + `rename`.
- `list_dir(path)` — jména, typ, velikost.
- `search(pattern, path?, glob?)` — jednoduchý grep nad soubory.
- `run(argv[], timeout?, cwd?, env?)` — `fork`/`execve`, pipes, `poll`,
  timeout, návrat `{stdout, stderr, exit_code, signal}`.
- `compile(path nebo argv[])` — wrapper nad boef/cmm.
- `debug(...)` — viz sekce 8.

### Schéma

```json
{
  "name": "read_file",
  "description": "Read a text file from the workspace.",
  "input_schema": {
    "type": "object",
    "properties": {
      "path": {"type": "string"},
      "offset": {"type": "integer"},
      "limit": {"type": "integer"}
    },
    "required": ["path"]
  }
}
```

### Bezpečnost nástrojů

- **Workspace:** `--workspace DIR`; každou cestu převést přes `realpath` a
  ověřit prefix. `..` a absolutní cesty mimo workspace odmítnout.
- **Potvrzení:** `write_file`, `run`, `compile` a `debug` se ptají, pokud není
  `--yes`.
- **Žádný shell:** `execve` s polem argumentů; `system()` nepoužívat.
  Pokud je shell potřeba, samostatný nástroj s výslovným potvrzením.
- **Timeout a limity:** každý `run` má timeout (např. 30 s) a limit výstupu
  (např. 64 KB); při překročení proces ukončit.
- **Zálohy:** před přepsáním souboru volitelně `.bak` nebo jednoduchý journal;
  užitečné, protože agent může editovat zdrojáky.
- **Prompt injection:** výstupy nástrojů (obsah souborů, stdout programů) jsou
  nedůvěryhodná data; systémový prompt to musí říkat a destruktivní akce
  potvrzovat.

---

## 8. Ladění (ptrace)

### v1 — spuštění a sběr

- `fork` + `execve`, stdout/stderr do pipes, `poll`, timeout, `waitpid`.
- Výsledek: výstup, exit code, terminating signal.
- Pro kompilační chyby: parsovat výstup boef/cmm a předat modelu.
- Tohle pokrývá většinu „debug“ potřeb agenta a je to jednoduché.

### v2 — minimální ptrace debugger

ToaruOS má `ptrace` a tyto requesty:
`PTRACE_TRACEME`, `PTRACE_ATTACH`, `PTRACE_CONT`, `PTRACE_DETACH`,
`PTRACE_GETREGS`, `PTRACE_SETREGS`, `PTRACE_PEEKDATA`, `PTRACE_POKEDATA`,
`PTRACE_SINGLESTEP`.

Postup pro breakpoint:

1. Dítě: `ptrace(PTRACE_TRACEME, 0, 0, 0)` před `execve`.
2. Rodič: `waitpid` na první SIGTRAP.
3. Uložit původní byte na adrese, `PTRACE_PEEKDATA`.
4. Zapsat `0xCC` přes `PTRACE_POKEDATA`.
5. `PTRACE_CONT`; při SIGTRAP obnovit byte, upravit RIP (INT3 posun),
   přečíst registry, případně `PTRACE_SINGLESTEP`.
6. `PTRACE_DETACH` nebo pokračovat.

Co bude potřeba dořešit:

- formát registrů pro `PTRACE_GETREGS`/`SETREGS` (ověřit v kernel hlavičkách),
- mapování adres/symbolů: malý ELF parser nebo map file z boef,
- seznam breakpointů a jejich obnova,
- watchdog/timeout, aby se debugger nezasekl.

### Omezení

- Není `PTRACE_SETOPTIONS` ani syscall tracing; na breakpointy a krokování to
  ale stačí.
- Plnohodnotný gdb neportovat; stačí úzký nástroj pro agenta.

---

## 9. Build a balení

### mbedTLS

- `third_party/mbedtls/` — pinutá verze + `LICENSE`.
- `libmbedtls.a` přes `toaru-gcc`; bez OpenMP, bez threading.
- Vlastní `MBEDTLS_CONFIG_FILE` s klientskou sadou; začít s defaultem.
- Ověřovací program: `tls_smoke.c` (GET `https://example.com/`) nebo
  `programs/ssl/ssl_client2` z mbedTLS.

### Agent

- Doporučeně **dynamický** ToaruOS program: `libc.so`, `libtoaru_json.so`,
  `libtoaru_rline.so`, mbedTLS staticky.
- Chybí `toaru-gcc-dyn` — vytvořit jako kopii `toaru-gxx-dyn` s `gcc`, bez
  C++ include cest a bez libstdc++; zachovat `-Wl,--dynamic-linker=/lib/ld.so`,
  `-Wl,-Ttext-segment=0x40000000`, `-L$SYSROOT/dyn -lc -lm`, `qsort.o`.
- Nebo C++ agent přes `toaru-gxx-dyn` (přidá libstdc++, ale funguje).
- Statická varianta by vyžadovala zdroje `libtoaru_json`/`rline` nebo vlastní
  JSON/readline; pro MVP zbytečné.

### Ramdisk / ISO

- Přidat do obrazu:
  - `/bin/opencode` (nebo `/extras/opencode`),
  - `/etc/ssl/certs/ca.pem`,
  - `/etc/opencode.conf` (endpoint, model; bez klíče).
- Klíč dodávat při běhu: `export OPENCODE_API_KEY=...` v terminálu, nebo
  soubor s 0600. Nikdy ho nedávat do ISO.
- `tests/run-opencode.sh`: reuse sysroot a QEMU parametry z `run-toaru.sh`;
  start v terminálu (`/bin/terminal` / `terminal-vga`) a spustit `opencode`.
- QEMU user net je už nastavený; host `10.0.2.2`, DNS `10.0.2.3`.

---

## 10. Bezpečnost

- TLS validace povinná; žádný `VERIFY_NONE`.
- API klíč jen v env/souboru, nikdy v logu, transkriptu ani ISO.
- Workspace sandbox; `realpath` + prefix check.
- Potvrzovat `write_file`, `run`, `compile`, `debug`.
- Omezit výstup a čas; chránit proti nekonečným smyčkám.
- Nevykonávat text z modelu jako shell; jen `execve` s argumenty.
- Předpokládat prompt injection z obsahu souborů a výstupů programů.
- Volitelně: hostitelské proxy drží klíč a TLS; guest posílá jen HTTP na
  `10.0.2.2`. Pro prototyp ideální, pro produkci méně.

---

## 11. Fáze a milníky

1. **M0 — agent bez TLS.** Hostitelský HTTP mock (Python) na `10.0.2.2`;
   agentní smyčka, `read_file`/`write_file`/`run`, rline; běží v ToaruOSu.
2. **M1 — mbedTLS.** Build knihovny, CA bundle, TLS smoke test proti
   `example.com` a proti hostitelskému self-signed serveru.
3. **M2 — reálné API.** Anthropic nebo OpenAI-compatible, tool calls,
   non-streaming; první skutečná úprava souboru agentem.
4. **M3 — streaming.** SSE, průběžný text, skládání tool call delt.
5. **M4 — debug a bezpečnost.** ptrace breakpointy, potvrzení, sandbox,
   zálohy, limity.
6. **M5 — balení a testy.** `run-opencode.sh`, CA/config v ramdisku,
   dokumentace, mock servery.

---

## 12. Testovací plán

- **Síť:** `ifconfig`, `ping 10.0.2.2`, `getaddrinfo("example.com")`,
  kontrola `/var/resolv.conf`.
- **TLS:** `tls_smoke` proti `https://example.com/`; self-signed host server
  s certem v CA bundle; negativní test s neplatným certem (musí selhat).
- **HTTP:** mock server s `Content-Length`, chunked i SSE; malformed JSON;
  `429`/`500`; timeout.
- **JSON:** round-trip requestu; čísla, escapování, Unicode.
- **Nástroje:** čtení/zápis, cesty mimo workspace, velké výstupy, timeout,
  exit codes, signály.
- **Agent:** mock provider vrací canned tool calls; limit kroků; nevalidní
  tool call; přerušení uživatelem.
- **Debug:** jednoduchý C program, breakpoint, single-step, čtení registrů;
  timeout a detach.
- **Bezpečnost:** path traversal, shell injection, klíč v logu, obrovský
  výstup, nekonečná smyčka.

---

## 13. Otevřená rozhodnutí

- [ ] Primární provider: Anthropic, OpenAI-compatible, nebo lokální model?
- [ ] Streaming hned, nebo až po funkčním non-streaming MVP?
- [ ] Agent v C, C++ (hybrid g++), nebo Kuroko s `tls.so`?
- [ ] Dynamický build (json/rline .so), nebo statický s vlastním JSON?
- [ ] API klíč v env, v souboru 0600, nebo jen na hostitelském proxy?
- [ ] Debug jen run+output, nebo hned ptrace breakpointy?
- [ ] TUI: prostý REPL s rline, nebo plnoobrazovková obrazovka?
- [ ] Které nástroje v MVP: stačí read/write/list/run/compile?
- [ ] mbedTLS 3.6 LTS, nebo konzervativnější 2.28 (TLS 1.2)?
- [ ] CA: celý Mozilla bundle, nebo pinnutý root providera?
- [ ] Potvrzování: každý zápis/spuštění, nebo jen destruktivní operace?

---

## 14. Reference a lokální cesty

- mbedTLS: https://github.com/Mbed-TLS/mbedtls
- BearSSL: https://bearssl.org/
- OpenCode (inspirace): https://opencode.ai/ , https://github.com/sst/opencode
- Anthropic tool use: https://docs.anthropic.com/en/docs/build-with-claude/tool-use
- OpenAI tools: https://platform.openai.com/docs/api-reference/chat
- ToaruOS: https://github.com/klange/toaruos

Lokální vzory a cesty:

- `qt4-toaru/hybrid/toaru-gcc`, `toaru-gxx-dyn` (a chybějící `toaru-gcc-dyn`)
- `qt4-toaru/scripts/build-qview.sh`
- `_build/toaru-sysroot/dyn/` — `libc.so`, `ld.so`, `libtoaru_json.so`,
  `libtoaru_rline.so`, `libtoaru_yutani.so`
- `_build/toaru-sysroot/include/toaru/json.h`
- `_build/toaru-sysroot/include/toaru/rline.h`
- `_build/toaru-sysroot/include/sys/ptrace.h`
- `_build/toaru-src/yutani.c` (pro případné GUI rozšíření)
- `tests/run-toaru.sh` — QEMU user net, ramdisk/ISO, serial log
- `_build/qt-ramdisk/root/etc/startup.d/40_dhcp.sh`,
  `_build/qt-ramdisk/root/bin/dhclient`









