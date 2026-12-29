# Funde der genetischen Suche und der Pakete zu 95 % (13.12.2026)

Part of [codegen.md](../codegen.md).

## Funde der genetischen Suche (13.12.2026)

- Überflüssige Klammern ändern den erzeugten Code, stabil und wiederholbar (belegt an `Vehicle::Tilt`, `0x00424230`, eine Zeile mit Gleitkommarechnung).
- Eine Zwischenvariable, die nur einen Wert weiterreicht, kann den Unterschied zwischen 96 und 100 % ausmachen (`Vehicle::UpdateForces`, `Vehicle::GetCorners`). Die Kurzform fällt zurück.

## Funde aus dem ersten Paket zu 95 % (13.12.2026)

- Schon die Zahl der Deklarationen in einem gemeinsamen Header kann die Operandenreihenfolge in fremden Funktionen kippen (`Track::OnLoading`). Neue Methoden notfalls in eine eigene oder abgeleitete Klasse legen.
- reccmp zeigt Konstanten im Adressbereich der EXE (etwa `0xfcfcfc`) als Symbol, das sind Scheinabweichungen.
- Zuweisung im Konstruktorrumpf statt in der Initialisierungsliste legt den Store hinter den vtable-Store.
- Leere Inline-Rümpfe virtueller Funktionen setzt VC6 bei lokalen Objekten ein, der Aufruf fehlt dann. Stubs außerhalb der Klasse definieren.
- Ein implizit erzeugter Destruktor schreibt keinen vfptr, ein selbst geschriebener leerer schon.
- Ein neues globales Objekt mit Konstruktor braucht `SYNTHETIC`-Zeilen mit den `$E`-Namen, sonst fallen alte Initializer auf 0 %.
- `LOBYTE(x) < 4` ergibt `cmp al`, `(int)(x & 0xff) < 4` ergibt `and`/`cmp`/`jge`. `GetGValue(x)` erzeugt `mov cl,ah`, `x >> 8` nicht.
- `0x4033d0` ist im Original für zwei Funktionen zusammengelegt (`Trace`, `~TBHotspot`), reccmp kennt nur einen Namen: `ReadStream` bleibt deshalb bei 98,59 %.

## Funde aus dem zweiten Paket zu 95 % (13.12.2026)

- `dynamic_cast`: reccmp braucht die Typnamen `??_R0?AV...@@8` in `data/manual.csv`.
- Ein Global, das über mehrere Aufrufe verglichen wird, gehört in eine lokale Variable.
- `x &= ~0x100; break;` ergibt `and esi`, `return x & ~0x100;` dagegen `and ah`.
- Ein geschachteltes `?:` legt den gemeinsamen Null-Zweig ans Ende.
- `?:` als Argument ergibt `setcc`, `if/else` mit zwei Aufrufen die Verzweigung des Originals.
- `max(a, b)` und `a < b ? b : a` erzeugen verschiedene Sprünge (`jg`/`jge`).
- Ein Inline-Zugriff als Objekt eines Aufrufs lädt `this` vor den Argumenten, ein Makro nicht.
- `x + (s ? n - 1 : 0)` verdoppelt die Addition in beide Zweige.
- Vektoren elementweise kopieren: `m_position = p` geht über ein Adressregister (`add ecx, 4`).
- In Schleifen den Zeiger mitlaufen lassen (`i++, sound++`) und ein `int`-Ergebnis erst in eine Variable legen.
- `return false` und danach ein eigenes `if` legt die Ausgänge zusammen.
- Auch die Stelle einer lokalen Deklaration zählt.
- Globales Objekt mit leerem Konstruktor: `$E`-Wrapper plus `ret`-Rumpf, ohne Destruktor `$E2` und `$E1`. Namen liefert `LINK /dump /disasm` auf der `.obj`, beide als `SYNTHETIC` annotieren.
- Neue Deklarationen in einem Header verschieben fremden Code. Abhilfe: Schalter je Übersetzungseinheit, andere Include-Reihenfolge oder eigene Datei.

## Funde aus dem dritten Paket zu 95 % (13.12.2026)

- `return f(x)` bei Rekursion wird zur Schleife, `p = f(x); return p;` behält den Aufruf.
- Die umgedrehte Bedingung (`if (id != X) return 0; return f();`) ergibt eine andere Blockfolge.
- Einen Wert vor dem `if` in eine lokale Variable lesen hält ihn bis zum späteren `switch` im Register.
- Die Operandenfolge (`rect.left + rect.right`) bestimmt die Ladefolge.
- `first = x; last = x;` und `first = last = x;` erzeugen verschiedene Stores.
- Ein Rückgabewert, erst in eine Variable gelegt, ändert die Ladereihenfolge der Argumente.
- Ein `GLOBAL` mitten in einer annotierten Struktur (oder ein zweites auf derselben Adresse) senkt fremde Funktionen: es ist ein Feld.
- `TrackList g_x("...", 1);` findet reccmp erst mit einer Zeile `// g_x` unter `GLOBAL`.
- Globale ohne Initialisierer liegen nach Namens-Hash in `.bss`.
- Leerer atexit-Thunk bei einem statischen Array: ein Wrapper-Struct mit leerem Destruktor.
- Positionen kopieren: feldweise oder über ein eigenes `operator=`, sonst rechnet VC6 erst die Zieladresse aus.

## Funde aus der Probe mit kleinen Funktionen (13.12.2026)

- `int n = count; while (n--)` legt die Zählerkopie per `lea edx,[esi]` an, `do { } while (--n)` zählt im Register des Parameters.
- `if (a) x = f(); else x = g(); nach();` verdoppelt den Aufruf dahinter: erster Zweig `call; ret`, zweiter `jmp`. Mit `return` im ersten Zweig kommt es umgekehrt heraus.
- Endet eine Schleife über ein `static`-Array auf dem falschen Folge-Global: beide Arrays mit `= {0}` definieren, dann gilt die Deklarationsreihenfolge (`wave.cpp`).
## Funde aus der Probe mit mittleren Funktionen (13.12.2026)

- Statische Arrays mit `= {0}` liegen in Deklarationsreihenfolge, der Vergleich auf das Array-Ende nennt dann das richtige Folgesymbol (`FindSound`).
- `TBRect dest; if (!skaliert) dest = rect; else {...}` statt `TBRect dest = rect; if (skaliert) {...}` (`TBWinBuffer::Show` 59 auf 100 %).
- Felder eines `RECT` einzeln in lokale Variablen lesen und `int result = 0;` davor deklarieren (`ClipLineToEdges` 74 auf 97 %).
- `y + 2` erst im Argument statt in der Variable: das letzte Argument wird dann nach der Rechnung geschoben (`DrawGarageTitle`).
