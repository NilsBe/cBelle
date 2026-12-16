# cBelle

**Ein C-Compiler in einer Datei, der sich selbst übersetzt: für Windows, Linux, macOS und Mikrocontroller-Boards, ohne
Assembler und ohne Linker.**

cBelle übersetzt eine Teilmenge von C direkt in ein fertiges Programm: eine EXE für Windows, eine ELF-Datei für Linux,
eine Mach-O-Datei für macOS, ein WebAssembly-Modul oder ein RAM-Abbild für ein Mikrocontroller-Board. Der Compiler
besteht aus einer einzigen C-Datei mit rund 17.300 Zeilen, geschrieben in genau der Teilmenge, die er selbst übersetzt.
Er dient als C-Compiler für [Asmonite](https://github.com/NilsBe/asmonite) und lässt sich auch eigenständig nutzen.

**[Im Browser ausprobieren](https://nilsbe.github.io/cBelle/)**: cBelle als WebAssembly übersetzt C in der Seite und
führt es dort aus oder gibt das Programm für jedes andere Ziel zum Herunterladen; nichts geht an einen Server.

[English](README.md) · Die Seiten in `docs/` sind auf Englisch verfasst.

## Siebzehn Ziele

|  | x86 | x64 | ARM (32 Bit) | ARM64 |
|---|---|---|---|---|
| **Windows** (PE) | `windows-x86` | `windows-x64` | `windows-arm` | `windows-arm64` |
| **Linux** (ELF, mit libc) | `linux-x86` | `linux-x64` | `linux-arm` | `linux-arm64` |
| **macOS** (Mach-O, mit libSystem) |  | `macos-x64` (Intel) |  | `macos-arm64` (Apple Silicon) |

| Boards | Architektur | Ziele |
|---|---|---|
| ESP32, ESP32-S3 | Xtensa | `esp32`, `esp32s3` |
| ESP32-C3, ESP32-S31 | RISC-V (RV32IM) | `esp32c3`, `esp32s31` |
| Raspberry Pi Pico, Pico 2 | Arm Cortex-M (Thumb-1) | `pico`, `pico2` |

WebAssembly: `wasm32-wasi`, ein `.wasm`-Modul für WASI (Node, wasmtime, der Browser).

Programme für Boards laufen auf der Asmonite-Konsole, die auf dem jeweiligen Board läuft. Mehr dazu steht unter
[boards](docs/boards.md), und Aufrufkonventionen sowie Speicheraufteilung aller Ziele beschreibt
[targets](docs/targets.md). Ein Programm für Apple Silicon startet macOS nur signiert: `codesign -s - hanoi`
gibt ihm die nötige Ad-hoc-Signatur.

## Schnellstart

```sh
bin\cbelle.exe examples/common/hanoi.c hanoi.exe -I lib/windows -I lib                        # Windows
bin/cbelle-linux-x64 examples/common/hanoi.c hanoi --target linux-x64 -I lib/linux -I lib     # Linux
bin/cbelle-macos-x64 examples/common/hanoi.c hanoi --target macos-x64 -I lib/macos -I lib     # macOS auf Intel
bin/cbelle-macos-arm64 examples/common/hanoi.c hanoi --target macos-arm64 -I lib/macos -I lib # Apple Silicon
bin/cbelle-linux-x64 examples/common/hanoi.c hanoi --target pico -I lib/pico -I lib           # ein Board
```

Jedes davon übersetzt für alle Ziele: Ein Programm für ein Board, für Windows oder für macOS entsteht auch unter Linux.

`cbelle --help` zeigt die Optionen an, `cbelle --version` die Version. Mit `--map` erzeugt cBelle zusätzlich eine Map
für den Debugger mit Zeilen, Funktionen und Variablen.

## Klonen oder herunterladen

Ein Klon des Repositorys enthält cBelle fertig zum Starten in `bin/`; jedes Release auf GitHub hat dieselben Programme
als einzelne Dateien mit ihren SHA-256-Summen, zum Gebrauch ohne git:

| Datei | System |
|---|---|
| `bin/cbelle.exe` | Windows x86 (läuft auch auf Windows x64 und Windows on ARM) |
| `bin/cbelle-linux-x64` | Linux x64 |
| `bin/cbelle-macos-x64` | macOS auf Intel, und auf Apple Silicon unter Rosetta 2 |
| `bin/cbelle-macos-arm64` | macOS auf Apple Silicon |
| `bin/cbelle.wasm` | WebAssembly (WASI), etwa in Node: `node tests/wasm_run.mjs bin/cbelle.wasm cbelle.c c.exe`; der Compiler der Seite in `web/` |

Auf Apple Silicon das Programm nach dem Klonen einmal signieren: `codesign -s - bin/cbelle-macos-arm64`. Die Dateien in
`bin/` bleiben unsigniert, weil die Prüfungen sie Byte für Byte mit dem vergleichen, was aus `cbelle.c` entsteht; die im
Release ist schon signiert. Eine mit dem Browser geladene Datei stellt macOS unter Quarantäne:
`xattr -d com.apple.quarantine <Datei>`. Ohne git (eine ZIP des Repositorys) verlieren die Dateien das Recht zum
Ausführen: `chmod +x bin/cbelle-*`.

### In VS Code

Das Repository in VS Code klonen (oder den Ordner eines Klons öffnen) und dem Ordner vertrauen. Dann:

- **Strg+Umschalt+B** (Cmd+Shift+B auf dem Mac) übersetzt die offene C-Datei für dieses System nach `out/` und startet
  sie dort im Terminal der Aufgabe. Ein Fehler von cbelle erscheint unter „Probleme“, ein Klick führt zu seiner Zeile.
- **Terminal > Aufgabe ausführen... > cBelle: run an example** bietet die Beispiele aus `examples/common` zur
  Auswahl an.
- Im Terminal von VS Code ist `cbelle` der Compiler aus `bin/` (`.vscode/settings.json` setzt `bin/` vor den PATH,
  nur für diesen Ordner; installiert wird nichts). Unter Linux und macOS ist `bin/cbelle` ein kleines Skript, das die
  Datei für das System startet und auf Apple Silicon beim ersten Mal eine Kopie davon signiert.

Die Aufgaben stehen in `.vscode/tasks.json`; sie rufen `.vscode/run.cmd` (Windows) oder `.vscode/run.sh` (Linux,
macOS) auf, die auch ohne VS Code gehen: `sh .vscode/run.sh examples/common/hanoi.c`. Die Aufgaben starten ein
Programm ohne Debugger; das Debuggen in VS Code (Breakpoints und Schritte im C-Quelltext) übernimmt die Erweiterung
cBelle (`NilsBelde.cbelle` im Visual Studio Marketplace und in Open VSX), die die Map von `--map` liest.

## Auf dem Board: cbrun

`cbrun` (in [`cbrun/`](cbrun)) bringt ein Programm über den USB-Anschluss des Boards auf das Board und startet es,
unter Windows, Linux und macOS. Es ist im C von cBelle geschrieben und wird von cbelle übersetzt; weitere Werkzeuge
sind nicht nötig.

```sh
bin/cbelle-linux-x64 cbrun/cbrun.c cbrun/cbrun --target linux-x64 -I lib/linux -I lib     # cbrun selbst, einmal
cbrun/cbrun prepare /dev/ttyUSB0 esp32                                                      # einmal je Board
bin/cbelle-linux-x64 examples/common/blink.c blink --map blink.map --target esp32 -I lib/esp32 -I lib
cbrun/cbrun /dev/ttyUSB0 blink           # ins RAM und gestartet; die Ausgabe des Boards folgt
cbrun/cbrun /dev/ttyUSB0 blink --boot    # in den Flash: das Programm startet nach jedem Reset
```

`cbrun prepare` schreibt die Konsole von Asmonite auf das Board (`esp32`, `esp32s3`, `esp32c3`, `esp32s31`, `pico`,
`pico2`): bei den ESP-Boards über ihr Boot-ROM, bei den Picos als UF2-Datei auf das Laufwerk ihres USB-Boots. Die
Konsole stellt `print`, `millis`, die Pins, Dateien und WiFi bereit. Ein Board mit der aktuellen Konsole behält sie
und seine Dateien. Ein Pico ohne die Konsole wird mit gedrückter Taste BOOTSEL eingesteckt.

Unter Windows heißt der Port etwa `COM14`, und cbrun entsteht mit `bin\cbelle.exe cbrun/cbrun.c cbrun/cbrun.exe
-I lib/windows -I lib`. Unter macOS entsteht cbrun mit `--target macos-x64` oder `macos-arm64` und `-I lib/macos`
und wird auf Apple Silicon mit `codesign -s - cbrun/cbrun` signiert; das Programm, das es startet (Terminal, VS Code),
braucht für die Picos den Zugriff auf Wechselmedien, nach dem macOS einmal fragt.

## Eine lesbare Datei

`cbelle.c` gliedert sich in vier Gruppen. Jeder Abschnitt darin beginnt mit einer Überschrift, die seinen Inhalt nennt:

| Gruppe | Aufgabe |
|---|---|
| **Front End** | Lexer mit `#include`, `#define`, `#ifdef`, `#if` und `#pragma`; erster Durchlauf sammelt Deklarationen |
| **Codeerzeugung** | ein Back-End je Architektur: Thumb, Xtensa, RISC-V, WebAssembly, A64, x64; x86 steckt in den Parser-Operationen |
| **Parser** | zweiter Durchlauf: liest jede Funktion und erzeugt sofort Maschinencode, ohne Syntaxbaum |
| **Ausgabe** | schreibt PE (auch DLLs), ELF, Mach-O, Board-Abbilder und WebAssembly-Module sowie die Map für den Debugger |

Einen Optimierer und Zwischencode gibt es nicht. Ein Ausdruck legt sein Ergebnis in einem Register ab, und wartende
Operanden wandern auf den Stack. Weitere Details stehen in [internals](docs/internals.md).

## Selbstübersetzung

`cbelle.c` übersetzt sich auf jedem Ziel in identische Bytes. Im Ordner `bin/` liegen fertige Ausgangsdateien im
Repository, für Windows, Linux x64 und macOS (siehe oben). Jeder C-Compiler kann cBelle stattdessen aus dem
Quelltext bauen und muss dabei exakt dieselben Dateien erzeugen:

```sh
sh bootstrap/bootstrap.sh gcc      # oder clang, tcc, g++ ... (Windows: bootstrap\bootstrap gcc)
```

Tests mit gcc, clang, tcc und g++ (als C++) liefern jeweils dieselben Bytes. Wie der Ablauf funktioniert und was ein
C-Compiler mitbringen muss, beschreibt [bootstrap](docs/bootstrap.md).

## Geschwindigkeit

Linux x64, bester von fünf Läufen, gemessen am 2026-12-05, kleinere Werte sind schneller:

|  | cBelle | gcc -O0 | gcc -O2 | clang -O0 | clang -O2 | tcc |
|---|---|---|---|---|---|---|
| fib(35), Laufzeit | 59 ms | 64 ms | 21 ms | 55 ms | 31 ms | 77 ms |
| Quicksort von 1.000.000 Zahlen | 143 ms | 141 ms | 74 ms | 133 ms | 76 ms | 144 ms |
| SHA-256 von 8 MB | 192 ms | 108 ms | 44 ms | 124 ms | 50 ms | 151 ms |

Der erzeugte Code läuft etwa so schnell wie der von gcc und clang ohne Optimierung und wie der von tcc.

Der Compiler selbst, wenn das `cbelle.c` jenes Tages (7.943 Zeilen) übersetzt wird:

|  | cBelle | gcc -O0 | gcc -O2 | clang -O0 | clang -O2 | tcc |
|---|---|---|---|---|---|---|
| Übersetzungszeit | 102 ms | 590 ms | 3838 ms | 372 ms | 4112 ms | 30 ms |
| Größe des erzeugten Programms | 161 KB | 176 KB | 213 KB | 176 KB | 296 KB | 177 KB |
| Größe des Compilers, mit Assembler und Linker | 161 KB | 34,0 MB | 34,0 MB | 189,5 MB | 189,5 MB | 282 KB |

Gemessen wurde mit gcc 13.3, clang 18.1 und tcc 0.9.27. Alle sieben Programme und die Messanleitung finden sich unter
[performance](docs/performance.md).

## Sprache

Unterstützt wird eine Teilmenge von C99 mit 32-Bit-`int` und -Zeigern: `int`, `unsigned`, `char`, `signed char`,
`short`, Zeiger (auch `void *`), `struct` und `union` (mit Werten in `{ }`, als Wert, verschachtelt, mit Bitfeldern),
`typedef`, `enum`, Arrays mit einer und mehr Dimensionen, Funktionszeiger und auf x86, x64, ARM64 und WebAssembly
`long long`, `float` und `double` (in SSE2 bzw. den FP-Registern; `long double` ist ein `double`, wie bei Microsoft C).
Der Präprozessor kennt `#include`, `#define` mit und ohne Parameter, `#undef`, `#if`, `#ifdef` und `#error`; Anweisungen
und Operatoren sind die von C, samt `goto` und `setjmp`/`longjmp`. Funktionen mit `...` lesen ihre Argumente über
`<stdarg.h>`. Die Header in [`lib/include`](lib/include) (`stdio.h` mit `FILE`, `stdlib.h`, `string.h`, `ctype.h`,
`stdint.h`, `errno.h`, `unistd.h`, `time.h`, `setjmp.h`, `math.h`, `signal.h`, `windows.h` und weitere) haben ihre
Funktionen in cBelle geschrieben und auf jedem Ziel gleich (`printf` mit `%f` und `%g` wie glibc, `strtod`) oder nehmen
sie aus der C-Bibliothek des Systems (`math.h`, `signal.h`). Jedes cBelle-Programm entspricht in seiner Bedeutung
Standard-C mit `char` ohne Vorzeichen (wie `-funsigned-char`). Zahlen mischen sich wie in C, mit einer Warnung, wo das
Ergebnis überraschen kann: `int` mit `unsigned` bei `<`, `/`, `%`, ein `long long` oder ein `double` in einem `int`.
Manche Regeln sind strenger als in C, etwa dass Zeigerrechnung `p + n` heißt, nicht `n + p`. Auf ARM32 und den Boards
fehlen `long long` und Gleitkomma noch. cBelle übersetzt den Quelltext des C-Compilers tcc 0.9.24 (mit
zwei kleinen Änderungen), und dieser tcc arbeitet wie einer, den gcc gebaut hat ([performance](docs/performance.md)).
Die vollständige Beschreibung steht unter [language](docs/language.md).

## Beispiele

[`examples/`](examples) enthält die Türme von Hanoi, Quicksort, n Damen, Game of Life, Mandelbrot in Festkomma, 100! mit
allen Stellen, Listen, Bäume, eine Hashtabelle, Base64, einen UPN-Rechner, einen Brainfuck-Interpreter und einen
Sudoku-Löser, dazu Programme für Linux und Windows und eine DLL für alle vier Windows-Ziele (`#pragma dll`,
`#pragma export`), die cBelle und Delphi 7 aufrufen ([`examples/dll`](examples/dll)). `tests/examples_check.py` führt
jedes Beispiel auf allen Back-Ends aus, für ARM64 und die Boards in Emulatoren, und vergleicht die Ausgabe mit gcc.

## Prüfungen

`tests/check.sh` unter Linux, `tests/check.cmd` unter Windows und `tests/check_macos.sh` auf einem Mac bauen
cBelle und prüfen, ob die Selbstübersetzung exakt die ausgelieferten Dateien ergibt. Sie starten die Testprogramme
(die meisten mit der Ausgabe von gcc verglichen) sowie 366 Fehlerfälle mit jeweils erwarteter Fehlermeldung
(`check.cmd`) und bauen cBelle mit installierten C-Compilern neu. Dieselben
Prüfungen laufen bei jeder Änderung in GitHub Actions.

## Lizenz

MIT, siehe [LICENSE](LICENSE). Die Konsolen in `cbrun/consoles` stehen ebenfalls unter der MIT-Lizenz
([cbrun/consoles/LICENSE](cbrun/consoles/LICENSE)); die Dateien des WiFi-Chips des Pico W in
`cbrun/consoles/infineon` unter der Infineon Permissive Binary License.
