# VC6: welche Schreibweise welchen Code ergibt

Gesammelt beim Matching. Neue Funde hier ergänzen.

- Freie Funktionen sind `__fastcall` (`/Gr`), Varargs `__cdecl`, Methoden `__thiscall`.
- `inline`-Funktionen für Min/Max verteilen Register anders als die Makros aus `windows.h`.
- Bitfeld `unsigned int x : 1` mit `== 1` ergibt `mov edx; and edx,1; cmp dl,1`.
- Die Stelle von `return 0` (am Ende statt früh) bestimmt, wo `xor eax,eax` steht.
- Ein lokales `result = 0` vor einem Aufruf erscheint als `xor edi,edi` und `mov eax,edi` (`ResBlock::Find`).
- `while (!data && i < count)` und `for` mit `break` erzeugen verschiedenen Code (`Resources::Find`).
- Gibt eine Funktion den neuen Wert zurück (`eax`), ändert das die Registerwahl (`Random::Step`).
- `delete p` ruft `??3@YAXPAX@Z` (0x455097), `new` ruft `??2@YAPAXI@Z` (0x4551a6).
- Konstruktor oder Destruktor mit `push -1; push handler`: Klasse mit Elementen, die selbst einen Destruktor haben.
- Leerer String `""` braucht den Eintrag in `data/manual.csv`, sonst meldet reccmp eine Abweichung.
- Funktionen einer Quelldatei stehen in aufsteigender Adressreihenfolge.
- Byte-Füllschleife `for (x = l; x <= r; x++) *p++ = c;` wird zum Inline-`memset` mit vorgeschaltetem `l <= r`-Test, ein direkter `memset`-Aufruf trifft das nicht.
- `memset` und Füllwert: ein `int`-Parameter wird je Zeile als Byte neu geladen, `unsigned char` wird vor die Schleife gezogen und erweitert.
- `int h = ...; while (h-- > 0)` ergibt `mov ecx,eax; dec eax; test ecx,ecx; jle; inc eax`.
- Feldweise Kopien über Inline-Methoden (`SetOrigin`, `SetEnd`, `CopyFrom`) verhindern, dass VC6 gespeicherte Werte weiterreicht oder Ladebefehle vorzieht.
- Ein lokales Rect, dessen Adresse vorher an eine Funktion ging, gilt als alias-bar: `rect.x` wird in Schreibschleifen neu geladen, ein By-Value-Parameter einer Inline-Funktion ändert die Induktionsvariablen.
- Impliziter Copy-Konstruktor mit Basisklasse: die Basis per Aufruf (`Point::Point`), die eigenen Felder inline.
- `if (c == ' ') return w;` als eigene Anweisung: spätere `return w;` springen in diesen Block zurück.
- Kurze Zuweisung im Ausdruck: `a && (v = f(), v < 0.0f)` lädt anders als `(v = f()) < 0.0f` (`fcom` statt `fld st(0); fcomp`).
- `fld dword [konst]; fcompp` nach `fabs`: Vergleich mit einer `extern const float`-Variable, ein Literal ergibt `fcomp mem`.
- Globale Objekte erzeugen `$E1` (Konstruktor), `$E3` (`atexit`), `$E2` (Destruktor): als `// SYNTHETIC:` mit Namenszeile `// $E1` annotieren. reccmp ordnet gleiche Namen nach Linkreihenfolge zu, deshalb linkt `build.py` nach Originaladresse.
- `check.py <adresse>` bricht bei 100 % auf cp1252-Konsolen ab: `PYTHONIOENCODING=utf-8` davorsetzen.
- Ein `bool`-Array liefert `return m_keys[k]` direkt als `mov al`, ein `unsigned char`-Array erzeugt `setne`.
- `if (an) F(x); else F(0.0f);` ergibt `push reg; jmp; push 0`, ein Ternär als `float`-Argument legt eine temporäre Variable an.
- Freie `__fastcall`-Funktionen bekommen `float` auf dem Stack (`ret 4`).
- Zeiger auf eine Basisklasse mit Offset ungleich 0 ergibt `neg; sbb; and` (Nulltest beim Cast).
- Store-Reihenfolge im Konstruktor: über einen lokalen Zeiger geschrieben (`int* mouse = m_mouse`) bleiben die Stores vor dem Laden für das folgende `memset`.
- Zwei lokale `float` aus `int` ergeben `fild; fild; fdivp`, ein `int`-Teiler direkt im Ausdruck ergibt `fidiv`.
- Welchen toten Parameter-Slot ein lokales Byte bekommt, hängt am Parametertyp: `unsigned int p_device` statt `unsigned char` legt den Zähler in den Slot des zweiten Parameters.
- `call 0x44e3b0` ist `__ftol`: das Original hat ein eigenes mit reinem `fistp`, der Name steht in `data/manual.csv`.
- reccmp: `// GLOBAL:` auf einem `char`-Array mit String-Literal wird als String gelesen, dann besser das Literal direkt benutzen.
- Das Original ist mit `/GR` gebaut (RTTI-Zeiger vor der vtable), `build.py` setzt das noch nicht.
- Offen: bei Zeigertabellen mit String-Initialisierern legt unser `.obj` `.data` vor die Strings, im Original liegen die Strings davor (`Binding::Parse`).
- Das Original ist mit `/GR` (RTTI) gebaut, `build.py` nutzt es.
