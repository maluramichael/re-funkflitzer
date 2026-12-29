# VC6: welche Schreibweise welchen Code ergibt

Gesammelt beim Matching. Neue Funde hier ergänzen.

Automatic search for spellings: [permuter.md](permuter.md).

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
- Globale Objekte erzeugen `$E1` (Konstruktor), `$E3` (`atexit`), `$E2` (Destruktor): als `// SYNTHETIC:` mit Namenszeile `// $E1` annotieren. reccmp ordnet gleiche Namen nach Linkreihenfolge zu, deshalb linkt `build_match.py` nach Originaladresse.
- `matching.py <adresse>` bricht bei 100 % auf cp1252-Konsolen ab: `PYTHONIOENCODING=utf-8` davorsetzen.
- Ein `bool`-Array liefert `return m_keys[k]` direkt als `mov al`, ein `unsigned char`-Array erzeugt `setne`.
- `if (an) F(x); else F(0.0f);` ergibt `push reg; jmp; push 0`, ein Ternär als `float`-Argument legt eine temporäre Variable an.
- Freie `__fastcall`-Funktionen bekommen `float` auf dem Stack (`ret 4`).
- Zeiger auf eine Basisklasse mit Offset ungleich 0 ergibt `neg; sbb; and` (Nulltest beim Cast).
- Store-Reihenfolge im Konstruktor: über einen lokalen Zeiger geschrieben (`int* mouse = m_mouse`) bleiben die Stores vor dem Laden für das folgende `memset`.
- Zwei lokale `float` aus `int` ergeben `fild; fild; fdivp`, ein `int`-Teiler direkt im Ausdruck ergibt `fidiv`.
- Welchen toten Parameter-Slot ein lokales Byte bekommt, hängt am Parametertyp: `unsigned int p_device` statt `unsigned char` legt den Zähler in den Slot des zweiten Parameters.
- `call 0x44e3b0` ist `__ftol`: das Original hat ein eigenes mit reinem `fistp`, der Name steht in `data/manual.csv`.
- reccmp: `// GLOBAL:` auf einem `char`-Array mit String-Literal wird als String gelesen, dann besser das Literal direkt benutzen.
- Das Original ist mit `/GR` gebaut (RTTI-Zeiger vor der vtable), `build_match.py` setzt das noch nicht.
- Offen: bei Zeigertabellen mit String-Initialisierern legt unser `.obj` `.data` vor die Strings, im Original liegen die Strings davor (`Binding::Parse`).
- Das Original ist mit `/GR` (RTTI) gebaut, `build_match.py` nutzt es.
- Ein `bool`-artiger Parameter, den das Original mit `mov al, byte ptr` prüft, ist kein `int`: `Assert` nimmt `p_fatal` als `unsigned char`.
- `bool failed = 1; ... return !failed;` ergibt `mov bl,1` und `test bl,bl; sete al`, VC6 nutzt `bl` auch als Konstante 1 (`test bl,dl` für `p_mode & 1`).
- `unsigned char pressed = flags & 1;` ergibt `mov al,bl; and al,1`, `!pressed` dann `sete cl`.
- Methodenaufruf auf einem globalen Objekt wird direkt aufgerufen, auch wenn die Methode virtuell ist (`g_inputListeners.OnMessage`).
- Fehlerflag im `if` setzen und danach testen (`bool failed = 0; if (...) { failed = r == -1; } CountError(failed);`) ergibt `sete cl; test cl,cl`, der direkte Test `cmp; jne`.
- Inline `CountError(bool)` mit `!ok | (len != n)` ergibt `sete; setne; or dl,cl`, dafür `bool failed = !ReadFile(...)` statt `BOOL ok` und später `!ok`.
- `GetFreeSpace` ist ein Makro aus windows.h und darf kein eigener Funktionsname sein.
- Kettenzuweisung `m[1] = m[4] = 0.0f;` speichert von rechts nach links.
- `unsigned short` als `int`-Argument ergibt `and edx,0xffff`.
- Feldweise Kopie (`from.x = p.x; ...`) statt Struct-Zuweisung traf `DrawLine` auf 100 %.
- `while (length-- >= 0)` ergibt `mov eax,edi; dec edi; test eax,eax; jl` und Zähler `length + 2`.
- `if (minX > x)` und `if (x < minX)` tauschen die Operanden im `cmp`.
- `memset` mit `char`-Füllwert erweitert per `movsx`, mit `unsigned char` per `and eax,0xff`, mit `int` lädt es nur das Byte.
- `while (1) { lesen; if (count) { ...; continue; } break; }` wird nicht rotiert, `for (;;) { ...; if (!count) break; ... }` schon.
- Überspring-Schleife als ein `do { if (count) {...} else if (!--skip) break; } while (1);` bleibt unrotiert.
- Große Blitter: `height += y; for (int line = y; line < height; line++)` und Byte-Variablen am Funktionsanfang heben die Übereinstimmung stark (30 auf 78 %), die Registerzuteilung bleibt der Rest.
- Rect-Aufbau in `Bitmap::Draw`: `rect.right = x + w; rect.SetEnd(rect.right, y + h);` mit `width`/`height` in Variablen traf am besten (75 auf 94 %).
- Ab etwa 500 Byte lohnt eine automatische Suche über Schreibvarianten (parallele CL-Läufe, etwa 30 Varianten je Sekunde) mehr als Handversuche.
- Statische Variable in einer Funktion: VC6 schreibt dafür kein Symbol ins PDB, reccmp kann sie nicht zuordnen. In eine `inline`-Funktion gelegt wird sie öffentlich, dann Wächter (`??_B...`), Variable (`...@4U2@A`) und `atexit`-Thunk (`...@$AU1@A`) mit Symbolnamen in `data/manual.csv` eintragen (`ControlMap::NextMessage`).
- Tabellenschleife mit Zähler und eigenem Zeiger (`info++`) behält `cmp zähler, n`; mit `g_table[i]` ersetzt VC6 den Zähler durch den Zeigervergleich.
- `new T(x)` mit eigenem `operator new` prüft auf Null, auch beim impliziten Copy-Konstruktor. Ohne Test im Original: Knoten über eine Hilfsfunktion holen und zuweisen (`*node = x`).
- Freiliste entnehmen: erst `T** next = &s_free->m_next;`, dann `result = s_free; s_free = *next;` ergibt das `lea` auf den Next-Zeiger.
- `if (liste) { ans Ende hängen } else { kopf = knoten }` legt den else-Block hinter die Schleife, die umgekehrte Bedingung nicht.
- Objekte mit byteweiser Kopie: Felder einzeln im Konstruktor zuweisen, die implizite Kopie lädt ganze Dwords.
- Zwei benachbarte Byte-Schalter in `&&`/`||` liest VC6 mit einem Wort-Load (`test ah, ah`), auch bei `bool`, Inline-Zugriff oder `#pragma pack(1)`. Als Mini-Klasse mit Konstruktor und `operator unsigned char` (`Flag`) bleiben es einzelne Byte-Loads wie im Original.
- Differenzvektoren über eine Inline-Funktion mit Ausgabeparameter (`Subtract(u, b, a)`) trafen `IsClockwise` auf 100 %, lokale `int`-Differenzen nur 34 %.
- Schreiben beide Zweige eines `if` dasselbe Feld und hat das Original nur einen Store dahinter: lokale Variable setzen und danach einmal zuweisen (`NextEdge`).
- `int` als `bool` zurückgeben (`return m_frames % 60;`) ergibt `neg; sbb; neg`.
- Zwei Null-Initialisierungen: die Deklarationsreihenfolge bestimmt die `xor`-Reihenfolge, der Schleifenzähler dafür vor die Schleife (`SimGroup::Remove`).
- `for (i = 0; p[i]; i++)` wird zur Zeigerschleife, die den Test über `mov eax, esi` neu aufbaut, `for (; *p; p++)` nicht.
- Fehlt an einer Klasse `// VTABLE:`, bleibt ihr Konstruktor unter 100 %.
- Vergleicht das Original 16 Bit (`cmp ax, word ptr [...]`), speichert den Wert aber als 32 Bit: `unsigned int value = (unsigned short) (z >> 16);` statt `unsigned short value` (`DrawTexturedPolygon`).
- Skalierende Blitter: eigener Zeiger `unsigned char* pixel = row;` mit `pixel++` statt `row[x - p_x]`. VC6 zieht dann `row - p_x` vor die Schleife, mit Index-Schreibweise bleibt die Übereinstimmung weit unter 100 % (`DrawTinted` 32 auf 100 %).
- Stack-Slots lokaler Variablen folgen teils der Deklaration: `int right; int y; int length;` am Funktionsanfang traf `DrawRunsPart`, Deklaration bei der ersten Zuweisung nicht.
- Byte-Füllschleife mit `unsigned char`-Zähler (`for (; count > 0; count--) *out++ = color;`) wird zu `rep stosd`/`rep stosb`, `memset` legt hier eine Variable anders.
- Zeiger-Parameter, die getauscht werden, sind im Original Zeiger, keine Referenzen mit Zeigerkopien: `ClipLine(Point* p_from, Point* p_to)` traf, `Point&` blieb bei 82 %.
- Binärsuche: `while (result == -1) { if (low > high) break; ... }`.
- `void* result = 0;` vor dem Aufruf und `return result;` ergibt `mov eax,ebp` als Rückgabe (`ReadWholeFile`).
- `GetFileSize` in eine lokale Variable vor `CreateFileMappingA`, sonst wandert das `push 0` davor.
- reccmp zeigt die Adresse hinter einem Array-Ende als Rohwert, gleicher Code zählt dann nicht als 100 % (`DiOpen`).
- Fließkomma-Negation `-atan2(y, x) * k + c` wird zu `fsubr`; erst `double angle = -atan2(y, x);` ergibt `fchs; fmul; fadd`.
- Clamp als Inline-Funktion, die den Parameter selbst ändert (`if (v < 0) v = 0; else if (v > max) v = max; return v;`): das Ergebnis bleibt in `eax`, mehrere `return` darin landen direkt im Zielregister (`DiSetVectorEffect`).
- `x - x / 36000u * 36000` behält die Multiplikation mit dem Kehrwert, `x %= 36000u` wird zu `div`.
- `if (fehler) { release; zeiger = 0; } else if (zeiger) {...} return zeiger;` behält den eigenen Block `mov eax, ecx`, ein `return 0;` faltet VC6 zusammen.
- Zeiger als Ausgabeparameter vorher auf 0 setzen und den zweiten erst im `if` anlegen ergibt die zwei Stores des Originals (`DiCreateDevice`).
- Daten aus `dinput.lib` (`c_dfDIJoystick`) liegen mitten in `.text`, `build_match.py` linkt `dinput.lib` und `dxguid.lib`.
- Ein zusätzliches Datenfeld in einer Klasse kann die Registerwahl in fremden Funktionen ändern, die nur den Header einbinden. Nach Header-Änderungen auch die Prozentwerte der offenen Funktionen vergleichen.
- Eine lokale Variable für eine mehrfach benutzte Summe (`int bottom = height + extra;`) kann die Registerwahl verschieben: dieselbe Summe über eine `inline`-Funktion brachte `TextLayout::Arrange` von 69 auf 84 %.
- Original ohne Unwind-Tabelle trotz lokalem Objekt mit Destruktor: Zeile `// NO-EH` in die Datei, `build_match.py` lässt dann `/GX` weg.
- Lese-Zwischenwerte in eigenen Blöcken (`{ unsigned int value; Read(&value, 2); ... }`) lassen VC6 Stack-Slots wiederverwenden (`TBBitmapTable::Load`).
- Eigener Lesepuffer statt eines wiederverwendeten Parameters, dessen Adresse genommen wird, hält den Parameter im Register; gleiche Aufrufe in `if`/`else` legt VC6 am Ende zusammen (`LoadFrame`).
- `int rest = p_capacity;` je Durchlauf und danach `p_capacity = rest - length;` ergibt die LZ-Schleife des Originals (`Decompress`).
- Frühes `return` nach einem fehlgeschlagenen Aufruf: VC6 schiebt `push esi/edi` hinter den Test, obwohl das Original alles am Eingang sichert (`Load`, `LoadNames`, noch offen).
- Ein Teil einer Struktur, der als Ganzes kopiert wird (`rect.max = p_rect->max;`), liegt im Stack, der Rest der Struktur bekommt Platz ohne Stores. `rect = *p_rect;` speichert alle vier Werte (`RestoreDirtyRect`).
- Globale Objekte mit Konstruktor erzeugen `$E`-Initialisierer und verschieben die Zuordnung der `// SYNTHETIC` in später gelinkten Dateien: nur `extern` deklarieren und in `stubs.cpp` definieren, oder die eigenen Initialisierer mit annotieren.
- Implizite Konstruktoren mit leeren Member-Konstruktoren bettet VC6 unter `/GX` nicht ein, mit `// NO-EH` springen `$E1`/`$E2` direkt zum Basiskonstruktor.
- `DIEFFECT effect = {sizeof(effect)};` ergibt `mov 0x34` und `rep stosd`; die Reihenfolge der Deklarationen und Zuweisungen bestimmt die Stores, `climb.py` mit Anweisungs-Permutation trifft sie.
- `m_laps = a == 1 ? f() : g;` und `if`/`else` mit zwei Zuweisungen planen die folgende Rechnung anders: nur `if`/`else` lässt das Laden von `ecx` für den nächsten Aufruf hinter dem Store (`Race::Start`).
- Stimmt fast alles außer `sub esp` und den Offsets, ist eine lokale Struktur im Original größer: ungenutzte Felder anhängen oder entfernen (`PartTransform`, `VModel::Draw` 56 auf 100 %).
- Größere Hilfsfunktionen bettet VC6 trotz `inline` nicht ein, `__forceinline` erzwingt es (Rotationsmatrix in `VModel::Draw`).
- `m[1] = sin(a); m[0] = cos(a); m[2] = -m[1];` hält den Sinus auf der FPU wie das Original, Zwischenvariablen `s`/`c` speichern ihn in den Stack.
- Ghidra schneidet Funktionen an der Sprungtabelle eines `switch` ab (`funktionen.csv` nennt 154 statt 1754 Byte): in der `climb.py`-Spec `SIZE` setzen, bei überladenen Namen `SYMBOL`.
- `Point cell; cell.x = ...; cell.y = ...;` rechnet x vor y, zwei freie `int`-Variablen nicht (`Grid::GetIndex` 62 auf 100 %).
- Summe dreier Ausdehnungen als Member einer lokalen Struktur mit inline `Length()` speichert den dritten Wert in den Stack (`VModel::Load`).
- Suchschleife mit Elementzeiger: `VModel* model = m_models; for (...; i++, model++)` initialisiert den Zeiger vor `xor eax, eax` (`VModelList::Add`).
- `mov dl, 1; jmp` ist ein Wrapper um eine Funktion mit ungenutztem zweiten Parameter (`UpdateDirtyRect`).
- Zusammengelegte leere Funktionen (ICF) haben nur einen Namen: nicht überladen, Aufruf ohne Argument über einen Funktionszeiger-Cast (`DoNothing`).
- Eine eigene `// GLOBAL:`-Annotation mitten in einem großen Objekt verhindert den Treffer `g_track+N`: als Member deklarieren.
- `DrawText` ist ein Makro aus `windows.h` (wie `GetFreeSpace`), eigene Methoden anders nennen.
- Tauschen zweier Array-Elemente über `inline void Swap(Sprite*& a, Sprite*& b)` trifft den Combsort, ausgeschrieben nicht (81 auf 100 %). Dazu `if (gap) {...} else gap = 1;` in dieser Reihenfolge.
- Wird bei einer Vektorkopie nur x direkt auf die FPU geladen und y, z als Ganzzahlen auf den Stack kopiert, steht im Quelltext eine komponentenweise Zuweisung (`v.x = a.x; v.y = a.y; v.z = a.z;`), keine Strukturzuweisung (`DrawPart` 46 auf 73 %, `IsInside`).
- `switch` mit `int result = 0;`, `break` und `return result;` erzeugt anderen Code als `return` in jedem Fall (`Sprite::GetValue`, `TrackPart::GetValue`).
- `shr eax,4; test al,1` statt `test byte ptr,0x10`: `(unsigned char) (x >> 4) & 1`.
- `static`-Objekt mit leerem Destruktor in einer `inline`-Funktion erzeugt Wächter-Variable und `atexit`-Thunk; alle drei Namen kommen nach `data/manual.csv` (`ModelData::GetCenter`).
- reccmp zeigt `_stricmp` des Originals als `__strcmpi`: der Name in `manual.csv` muss `__strcmpi` sein, sonst fallen bisherige Treffer.
- Vektorkopie in ein Member ohne `lea` und ohne vorgezogene Ladebefehle: über eine Referenz `Vector3& position = m_position;` schreiben (`TrackPart::SetFrame`, `Particle::Update`).
- `if (g_table[i]) return ptr + g_table[i];` hält das Byte in `al`, eine lokale `unsigned char`-Variable landet im Stack (`TrackPartList::Get`).
- Schleife, die nur Felder eines Elements nullt: `View* view = &m_views[i];` trifft die Store-Reihenfolge, `m_views[i].x` oder eine Referenz nicht.
- Hat ein Objekt Konstruktor, Destruktor und die Datei `static`-Variablen in Inline-Funktionen, heißen die Initialisierer `$E2`, `$E4`, `$E3` statt `$E1`, `$E3`, `$E2`: Namen aus dem `.obj` lesen.
- Drei Skalierungen mit demselben Faktor: `fmul dword [z]` als letzte (Faktor danach tot) kam erst mit `double f = p_factor; z *= f;` (`Particle::Draw`).
- `new T[n]` mit leerem Destruktor: das Original pusht die per ICF zusammengelegte leere Funktion, unser Symbol heißt `??1T`, reccmp bleibt unter 100 % (`Particles::Create`, `Release`).
- Die `$E`-Nummern der Initialisierer und Wrapper hängen an allen Objekten: fehlt in einem früher gelinkten `.obj` die `// SYNTHETIC:`-Annotation, greift reccmp dessen gleichnamigen Wrapper und bisherige Treffer fallen (`particles.cpp`).
- Destruktor-Thunk eines globalen Objekts trifft nur, wenn der Destruktor nicht inline ist (`Script::~Script`).
- Eine eigene Funktion darf nicht `FreeResource` heißen, sobald `windows.h` in derselben Übersetzung liegt.
- `and ecx,0xfffffff0` statt `and ecx,0xfff0`: im Quelltext steht `code & ~0xf`, nicht `code & 0xfff0` (`Script::Call`).
- `unsigned short`-Parameter, dessen Kopie in `eax` die Vergleiche trägt: `int code = p_opcode & 0xffff; switch (code)` (`Script::Call`).
- Wird in einem `switch`-Fall erst `p_args[0]` und dann `p_args[1]` geladen: Objekt zuerst als Referenz binden (`TrackPart& object = ...; object.GetValue(p_args[1]);`).
- Liest das Original `[esi+8]` vor `add esi,8`: `p_stack += 2;` und danach `*p_stack`, nicht `p_stack[2]` vor dem Erhöhen. Davon hängt auch ab, ob `this` oder der Zeiger in `esi` landet (`Script::Operate`).
- Die Reihenfolge der `case`-Blöcke im Quelltext ist die im Binary, auch `default` kann in der Mitte stehen. Gleiche Enden (`next = p_end; break;`) legt der Compiler zusammen (`Script::Execute`).
- Eine Methode, die nur eine andere ruft (`void Load() { Sort(); }`), ist im Original ein `jmp` von 5 Byte mit eigener Adresse.
- Derselbe Inline-Aufruf einmal ganz, einmal teilweise expandiert und dann nur noch gerufen: VC6-Inline-Budget, die Inline-Funktion muss die Rümpfe selbst enthalten (`props.cpp`).
- Ein COMDAT einer Inline-Funktion, das ungenutzt außerhalb steht, wird mit `// SYNTHETIC:` und einer Namenszeile annotiert.
- Stores aufsteigend x, y, z bei drei Nullen: `z = y = x = 0.0f`.
- Init-Reihenfolge eines Rechtecks trifft erst mit einem Konstruktor im Struct statt Zuweisungen am Aufrufort (`Bounds`, `PropList::MarkDirty`).
- Parameter `unsigned short` beim Gerufenen: der Aufrufer schiebt `eax` nach `mov ax` ohne `and eax,0xffff` (`Script::Operate`).
- Vektorrechnung, die `this` nicht in ein callee-saved Register zieht: Struct mit eigenem elementweisem `operator=`, `*=` und `+=` (`Coord` in `weapons.h`).
- `not cl` statt `not ecx`: `return (unsigned char) ~(flags >> 1) & 1;` (`View::IsHuman`).
- `fld a; fmul st(1) ... fstp st(0)` für einen konstanten Faktor: den Wert aus einer Inline-Funktion holen (`Gravity()` in `weapons.cpp`).
- Alte Werte per `mov` mitten zwischen `fld` und `fadd` gesichert: Kopie über eine Inline-Funktion, die ein `Vector2` zurückgibt (`Weapon::UpdateDrop`).
- Zweiter Zeiger, der vor dem Indexzähler im Register liegt und vor der Schleifenprüfung initialisiert wird: eigene Zeigervariablen mit `i++, other++, vehicle++` (`Explode`).
- `fstp st(3)` nach `fsqrt`: die Inline-Funktion legt das Ergebnis erst in eine benannte lokale Variable (`Distance3d`).
- `lea ebx,[model+0x28]` für einen Winkel: Referenz `float& rotation` binden (`Weapon::UpdateRocket`).
- `variants.py` und `climb.py` rechnen ein anderes Verhältnis als reccmp: den besten Stand immer mit `matching.py` gegenprüfen.
- `m_model->m_poseFrame` direkt wiederholen statt lokalem `VModel* model` kann erst die Registerwahl treffen (`Weapon::UpdateOil`).
- `test al, al` auf einem `int`-Rückgabewert: `if ((unsigned char) f())` (`Weapon::StartOil`).
- `__fastcall`-Parameter `unsigned char` lädt `mov dl, imm; xor cl, cl`, `int` lädt `mov edx, imm; xor ecx, ecx` (`GetTrackColor`).
- Ruf-Ergebnis als Argument vor einer float-Konstante: erst in eine lokale Variable, dann wird die Konstante nach dem `call` geschoben (`Billboard::Set`-Aufrufer).
- Schleife über zwei parallele Arrays: eigene Zeiger mit `i++, view++, vehicle++` treffen die Reihenfolge der `push` im Prolog (`Weapon::DrawOil`, `WeaponList::Draw`).
- `mov eax,100; mov [mem],eax; ret` in eigenem Block: Begrenzung als Inline mit `if (v >= 100) return 100; return v > 0 ? v : 0;` (`TrackSound::SetVolume`).
- `lea ecx` an der richtigen Stelle vor einem Ruf mit Vektorkopie: Kopie als elementweise Inline-Funktion (`TrackSound::Update`).
- Nur bei x `fld [this]; fadd [other]`: elementweise Inline-Funktion `Add(a, b)` statt `Coord::operator+=` (`Weapon::StartOil`).
- `sqrt(y*y + x*x)` mit beiden Differenzen auf dem FPU-Stack: das erste Quadrat in eine lokale Variable (`float squared = x * x;`), sonst kippt die Reihenfolge (`Weapon::DrawOctopus`).
- Zeiger in `edi`, der neben dem Zähler um 12 wächst: eigene Variable `LinePoint* point` im `for`-Kopf; Linienzug mit `lea esi,[points+0xc]`: `from`-Zeiger und Index ab 1 (`Weapon::DrawOctopus`).
- Schleife über `m_tasks[1..count]` mit `mov ebx,1` und getrenntem Zeiger: `Task* task = &m_tasks[1];` und `for (...; i++, task++)` (`TaskList::RunAll` 23 auf 100 %).
- `imul eax, [mem]; mov ecx, eax` vor der Division: `int volume = f(); volume *= x; y = volume / 100;`, ein einzelner Ausdruck ergibt `mov ecx, eax; imul ecx, [mem]` (`ScaleVolume`).
- Hat ein Global mitten in einem angenommenen Objekt einen eigenen `$E`-Initialisierer, ist das Objekt kleiner als angenommen: die Felder dahinter sind eigene Globals. Sonst zeigt reccmp bei bisherigen Treffern `<OFFSET>` statt `g_x+N` (`Track` endet bei 0x558).
- Mehrere Globals mit Konstruktor in einer Datei: je Objekt Wrapper, Konstruktor, `atexit`, Destruktor-Thunk (`$E4 $E1 $E3 $E2`, dann `$E9 $E6 $E8 $E7`); alle annotieren, Namen mit `DUMPBIN -disasm` aus dem `.obj` lesen.
- Je Global ohne Destruktor belegt VC6 die Nummern trotzdem: Wrapper `$E2`, Rumpf `$E1`, beim zweiten Objekt der Datei `$E5` und `$E4`; nach einem Objekt mit Destruktor (`$E4 $E1 $E3 $E2`) folgen `$E7` und `$E6`.
- Kette aus zwei Inline-Funktionen (`Zoom(a, b, t)` ruft `Mix(a, b, t, 1.0f - t)`) lädt anders als dieselbe Rechnung in einer Funktion oder direkt im Aufrufer (`Track::OnLoading` 95 auf 100 %).
- Kommutative Operanden zweier Globals (`g_scrollX + g_screen.m_first.m_width`) kann allein eine weitere Inline-Funktion in der Datei vertauschen, Umstellen im Ausdruck hilft dann nicht.
- `bool pressed; if (a || b || c) pressed = 1; else pressed = 0;` legt `pressed` in den Speicher und `this` nach `ebx` (`Track::OnLoading`).
- Meldung als `const char*&`-Parameter einer Inline-Funktion hält die Variable am Leben; `if (a && !b) X else if (!a) Y else Z` setzt den Fehlerblock hinter X (`Track::OpenTrackCopy`).
- `const char* message = 0;` am Anfang und `if (!message) { ...; return 1; }` am Ende schiebt die `MessageBoxA` ans Funktionsende (`Track::CopyTrackChunk`).
- Globals hinter einem Array (`g_route` nach `g_carTypes`, beide mit `= {0}`) bestimmen den Vergleich auf das Array-Ende (`Track::Reload`).
- Getter erst in eine lokale Variable, dann als Argument: trifft die Reihenfolge der Argumente (`Track::DrawRaceTitle`).
- Vektor elementweise mit Ganzzahl-`mov` kopieren und danach in der FPU abziehen: zwei Inline-Funktionen `Copy(a, b)` und `Subtract(a, b)`, Strukturzuweisung und `Set(v, x, y, z)` ergeben anderen Code (`CarType::Init`).
- Liegt ein `int`-Farbwert statt `unsigned char` auf dem Stack, ist der Parameter von `DrawLine` `int`.
- `??_H` (Vektor-Konstruktor-Iterator) steht in `manual.csv`; der Zeiger auf den leeren Konstruktor trifft nicht, der Original-Linker hat leere Funktionen zusammengelegt (`Vehicle::Vehicle`).
- `inline`-Skalierung mit `double`-Faktor ergibt `fld mem; fmul st(1)`, mit `float`-Faktor `fld st(0); fmul mem` (`Vehicle::UpdateEffects`).
- `goto` auf einen gemeinsamen Store hält eine Variable im Register, wo jeder andere Aufbau sie zurückschreibt (`Vehicle::CountLap`).
- `m[5] = sx;` hinter `m[3]` in der Rotationsmatrix: bei nicht konstantem Winkel bleibt der Sinus bis dahin auf der FPU (`Matrix3::SetRotation`).
- `Swap(float&, float&)` statt ausgeschriebener Zwischenvariable ändert, welche verschachtelten Inline-Aufrufe ins Inline-Budget passen (`Vehicle::OnDraw`).
- Inline-Budget: eine zusätzliche lokale Variable in einer Hilfsfunktion (`Square` gegen `Sq`) kann das Ergebnis einer großen Funktion um 16 Prozentpunkte ändern (`Vehicle::Think`).
- Regression durch neue Header: die Reihenfolge der `#include` in der betroffenen Datei tauschen, bis die kommutativen Operanden wieder stimmen (`track.cpp`).
- `float y = ...; float x = ...; sqrt(y * y + x * x)` mit beiden Werten als lokale Variablen holt `fld st(0); fmulp` näher ans Original als `v.y * v.y` aus dem Speicher (`Vehicle::UpdateSway`).
- Methode mit `return *this` endet auf `mov eax,ecx` (`Matrix3::Rotate`).
- Inline-Schleife auf einem Teilobjekt (`((Levels*) p)->Fill(v)`, `((Forces*) p)->Clear()`) ergibt `lea reg,[this+off]` plus Stores (`Vehicles::Init`, `Vehicles::Load`).
- `.bss` ist nach dem Hash des Namens sortiert, im selben Bucket nach Deklarationsreihenfolge: ein zusätzliches `extern` im Header kann ein Schleifenende wie `&g_controls[4]` umbenennen.
- Liegt ein statisches Local mitten in einem angenommenen Struct, ist das Struct kleiner; reccmp benennt sonst die folgenden Member falsch (`g_vehicles`).
- Ein neues Array mit ungerader Länge verschiebt die `.data`-Ausrichtung der folgenden Tabellen: ans Dateiende setzen (`g_lostSounds`, `g_startNames`).
- Welche Werte ein Register bekommen, hängt an der Reihenfolge der lokalen Variablen: erst Bildschirmwerte, dann `Point scroll` (`Vehicles::DrawOverlay`).
- `&m_vehicles[i]` im Schleifenrumpf ergibt `xor; test; jbe; lea` (Zeiger erst nach dem Test), ein eigener Zeiger vor der Schleife nicht (`Vehicles::DrawOverlay`).
- Punkt über eine Inline-Funktion `SetPoint(point, x, y)` setzen: die Argumente werden rechts nach links ausgewertet, y zuerst (`Vehicles::DrawMap`).
- `const int edge = g_fixedColorIndex[0];` vor Schreibzugriffen über `unsigned char*` lädt das Global nur einmal (`Vehicles::DrawMap`).
- `p_time / 60`, daraus `/ 60` und `% 60` als eigene Schritte ergibt andere Divisionen als `p_time / 3600` (`FormatTime`).
- Verschachtelte Inline-Helfer verbrauchen das Inline-Budget: spätere Aufrufe (`SetColumn`, `SetIdentity`) bleiben dann wie im Original echte `call`s. Ein `GetColumn` mit if-Kette wie `SetColumn` zählt dabei mit.
- Quadratsumme über `double`-Locals ergibt `fld st(0); fmul st(1)`; die Deklarationsreihenfolge von y und z bestimmt, welcher Wert auf der FPU bleibt.
- Konstanten wie `PI * 0.02f` sind nicht dasselbe `qword` wie `PI / 50.0`.
- `Matrix3 matrix = m_matrix;` vor `SetRotation` deklariert zieht das `rep movsd` vor den `switch`.
- Schwerkraft mit `if (v.z > 0.0f) v.z += g * 0.69f; else v.z += g;` hält `g` auf der FPU, `if (...) g *= 0.69f;` schreibt es auf den Stack.
- Ein `int`-Local kann dem Nullregister (`xor edi,edi`) das Register wegnehmen: ohne das Local (Ausdruck dreimal) stimmen die `mov [x], edi`.
- `limit = g; limit *= a; limit *= b;` und `g * a * b` in einem Ausdruck laden die Faktoren in verschiedener Reihenfolge, bei Abweichung beide Formen probieren.
- Zwei Vergleiche, die in dasselbe `sub` münden, brauchen den Gleichheitsfall zuerst in der Verschachtelung.
- Bubblesort `for (j = 1; j <= i; j++)` über `[j - 1]` und `[j]` trifft die Induktionsvariable.
- `LapTime` mit `const float&`-Parametern: By-Value-`float` einer Inline-Funktion wird in eine Kopie geladen und vergrößert den Rahmen.
- `1.0f / 1500.0f` ergibt eine andere Konstante als `0.000666667f`.
- `cup < 9` und `cup <= 8` erzeugen verschiedene `cmp`; eine Schleife über ein Array kann auf der Adresse des folgenden Globals enden, das dann deklariert sein muss.
- `&array[i++]` legt den Induktionszeiger erst hinter dem Schleifenwächter an.
- Braucht eine Datei nur eine Methode einer Klasse, vertauscht eine lokale Minimaldeklaration statt des ganzen Headers keine Operanden in fremden Funktionen.
- Ruft das Original Methoden auf, die wir noch expandieren (Inline-Budget erschöpft), erzwingt `#pragma inline_depth(0)` um genau diese Aufrufe den `call`.
- `Toward(const float&, const float&)` spart die Kopien, die By-Value-Parameter auf dem Stack anlegen.
- Oben in der Funktion deklarierte statt blocklokale `Vector3` ändern die Größe des Stackrahmens (`Unk0x004260f0`).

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

## Nachtlauf 13./14.12.2026

- Nur `inc`/`add` am Schleifenende vertauscht: Reihenfolge im Schleifenkopf drehen (`y += 0x1c, i++` bzw. `channel++, i++`). Brachte sechs Funktionen auf 100 %.
- Liegt ein `return 1` aus einer Schleife im Original ganz am Funktionsende: den anderen Zweig zuerst schreiben (`if (p_id & HANDLE_FLAG) {...}` vor dem Treffertest), ohne `else` (`IsPlaying`).
- Eine Kopie des Schleifenindex (`int found = i;`) kostet die Registerzuteilung, `i` selbst ändern und zurückgeben (`FindSound`).
- Reihenfolge unabhängiger Zuweisungsblöcke prüfen, auch wenn der Code im Diff nur verschoben wirkt (`UpdateInput`).
- `DWORD status;` aus dem inneren Block vor den ersten Aufruf davor gezogen ändert die Registerwahl der ganzen Funktion (`TBSoundDeviceDirect::Play` 82 auf 91 %).
- `sound < 0 && j < COUNT` statt `j < COUNT && sound < 0` bestimmt, welche Bedingung am Schleifenende steht (`TBSoundDeviceDirectStream::Play`).
- `((X*) p)->feld->f(a, b)`: das Original wertet erst die Argumente aus, dann das Objekt. Eine Inline-Funktion um den ganzen Aufruf trifft das (`MyScrollBar::Measure`).
- Register von `x |= bit` / `x &= ~bit` getauscht: die Zeile vor die davorstehende Zuweisung ziehen (`MyScrollBar::Measure`).
- `push ebp` am Funktionsanfang, `push ebx/edi` erst im Block: das Aufräumen am Ende steht im `if`, nicht dahinter. Am Sprungziel des `je` prüfen, welche `pop` übersprungen werden (`MyEditButton::Draw`).
- Ein `int`-Feld, das als `mov eax, [..]` an einen `unsigned short`-Parameter geht: der Parameter ist `int` (`FillSpans16`).
- `int bottom = ...;` erst nach dem Aufruf, der denselben Ausdruck benutzt, verschiebt den Spill-Store (`TBBuffer::DrawRect`).
- `dest = bits + x * m_bytesPerPixel + y * m_pitch;` vor `int depth` / `int pitch` lädt in Originalreihenfolge (`TBBuffer::DrawRect`).
- Eine Zwischenvariable `right = x + width` kann viel kosten: den Ausdruck in beide Bedingungen schreiben (`DropButton::HideCovered`, 86 auf 100 %).
- `for (; *p; p++) { char* arg = *p; }` gegen `for (int i = 0; p[i]; i++) { char* arg = p[i]; }`: nur der Index trifft das zweite Laden über `eax` (`ParseCommandLine`, Schleife damit deckungsgleich).
- Ein `RECT`, das das Original mit 0 füllt und als x/y/Breite/Höhe benutzt, als `TBRect` schreiben: andere Registerwahl (`MainWindow::OnViewMessage` 95 auf 100 %).
- `Show(&TBRect(0, 0, m_buffer->m_width, m_buffer->m_height))` lädt vor den Nullen, mit `TBBuffer* buffer = m_buffer;` danach (`SetColorDepth`).
- Zwei Importzeiger in vertauschten Registern (`ebx`/`ebp`): eines der Ergebnisse in eine benannte `ATOM`-Variable legen (`DialogChildProc`).
- Liest das Original ein Global nach jedem Aufruf neu, das ein Inline-Helfer als Parameter bekommt: Parameter `const HWND&` (`LibraryDialogProc`).
- Rahmengröße nachrechnen: zwei nacheinander gefüllte `RECT` können im Original eines sein, ein `POINT` aus einem `case` oben in der Funktion deklariert (`LibraryDialogProc` 83 auf 92 %).
- Ein Aufruf auf eine Adresse, die nur `jmp` ist, braucht eine eigene weiterreichende Methode (`Surface::Shutdown`).
- Fehlt nur der Vergleichsbaum eines `switch` (anderer Pivot), hat das Original einen `case` mehr, dessen Code wegoptimiert wurde. Ein `case X: break;` zählt dabei nicht (`MainWindow::OnFrameMessage`, offen).
- Pusht das Original die Argumente erst nach einem Aufruf, der eines davon berechnet, steht das Ergebnis vorher in einer Variable (`int x = (800 - GetWidth(...)) / 2;`, `const char* relative = MakeRelativePath(0, path);`).
- Die Reihenfolge im `for`-Kopf zählt: `y += 0x1c, row++` und `row++, y += 0x1c` erzeugen verschiedenen Code.
- `xor; test; setle; dec; and` ist `max(wert, 0)` aus `windows.h`.
- Zweimal derselbe Aufruf am Ende (`SetScrollBarValue`) kommt aus `if / else if` mit Zuweisung an die Variable und einem Aufruf dahinter.
- Heißt ein String-Literal im Diff plötzlich `??_R0...+24`, ist der Klassenname zu lang: die Länge des Typdeskriptors verrät den echten Namen (`TBText`).
- Unbenanntes `<OFFSET>` kurz vor einer Tabelle: die Tabelle beginnt früher und wird ohne `- 1` indiziert.
- `push esi/edi` erst hinter dem ersten Test statt am Eingang: die Ausgänge umbauen. `return;` beim fehlgeschlagenen Öffnen und je ein eigenes `Close(); return;` statt gemeinsamem `goto`-Ende (`TBBitmapTable::Load`), oder `if/else` mit einem `return` am Ende statt frühem `return` (`TBFrameList::GetRect`).
- `ATOM atom = FindAtomA(...)` in eigener Zeile: der Aufruf liegt dann vor den `push` des äußeren Aufrufs.
- Zähler im Stack-Slot eines Parameters: der Parameter wird selbst als Schleifenzähler benutzt.
- `cmp byte ptr [stack], 'T'` direkt nach `Read`: Inline-Helfer `ReadChar(file)` im Vergleich, keine eigene `char`-Variable.
- `shr eax,0xf; and eax,1`: Inline-Funktion `bool IsFilled(unsigned short)`, derselbe Ausdruck direkt verliert das `and`.
- `count = rest; if (count >= 0x20) count = 0x20;` ergibt `cmp; mov eax; jl; mov eax,0x20`, der Ternär nicht.
- Zwei Zeiger je Schleifendurchlauf (`unsigned char* color = &a[i * 4];`) treffen die Induktionsvariablen eines Palettenvergleichs.
- Inline-Budget trifft nur einzelne Kopien: das Original ruft `SetIdentity` in zwei von vier expandierten `SetRotation`. Eine eigene `__forceinline`-Kopie mit `#pragma inline_depth(0)` um genau den Aufruf trifft das (`Vehicle::OnDraw`). `inline_depth(1)` oder ein Pragma um den äußeren Aufruf wirken nicht so.
- Bei x87 ändert Vertauschen im Ausdruck die Operandenfolge oft nicht. Teilschritte tun es: `m = a; m *= b;` oder `float t = x * s; t += c * y;` (`OnDraw`, `Rotate`, `Tilt`). Jede Kopie einer Zeile einzeln probieren, die Folge kann je Kopie verschieden sein.
- `float + (unsigned int) int_feld` legt eine andere Umwandlung an als `float + int_feld` (`Vehicle::UpdateProgress`).
- `const Vector2* last = (const Vector2*) &f(); Vector2 from = *last;` speichert x vor dem nächsten `push`, die direkte Kopie `Vector2 from = *(Vector2*) &f();` danach.
- `variants.py` und `climb.py` melden bei Sprungversatz höhere Noten für schlechtere Stände. Verlässlich war `difflib` über die Befehle mit ausgeblendeten Sprungzielen.
- `variants.py` meldet in `physics.cpp` "does not compile", wenn zwischen Funktionsende und nächster Annotation noch Helfer stehen: die Variante muss diese Zeilen mitbringen.
- Springt ein frühes `return` im Original hinter den letzten Block statt ans erste Funktionsende: `do { ...; break; ... } while (0);` um den Rumpf (`Vehicle::Unk0x00427a70`).
- Matrixtausch mit verschränkten Ladebefehlen: ein gemeinsames `float v;` mit ausgeschriebenen Zuweisungen statt `Swap(float&, float&)` (`Prop::Draw`).
- Speichert das Original zwei von drei Feldern über `eax+4`/`eax+8`: `Vector3& position = objekt.m_position;` (`VehicleDisplay::Begin`).
- Liest das Original nach einem Store dasselbe Global neu: Ziel als Referenz auf das Element binden (`ControlMap& map = g_controls[i];`, `SelectDevice`).
- `mov eax, 2; jne; mov eax, edi` entsteht aus `if (a) type = 1; else if (b) type = 2; return type;` (`GetFontType`).
- `return control` am Schleifenende und gemeinsames `xor eax, eax`: `if (control && passt) return control;` und außen `return 0;` (`FindNextControl`).
- `inc` erst nach `add esi, n` am Schleifenende: `channel++, i++` statt `i++, channel++` (`IsPlaying`, `Stop`).
- `sum = parity = 0;` als eigene Kettenzuweisung nach den Zeigern bestimmt die `xor`-Reihenfolge (`TBVolume::Hash`).
- Stehen `fld`-Ladebefehle hinter dem Laden eines Index-Globals: den Zeiger mit diesem Index vor den `float`-Werten deklarieren (`OnTuningSpin`).
- `test bp, bp` und später `and ebp, 0xffff`: lokale Größe ist `unsigned short`, nicht `int` (`Bitmap::Draw`).
- Inline-Helfer, der ein Rechteck füllt: Reihenfolge der Schreibzugriffe (`left`, `right = Breite`, `top`, `bottom`) und vorher berechnete lokale `width`/`height` bestimmen die Auswertungsreihenfolge (PlayVideo auf 100 %).
- Schleifenzähler als Struct-Member (`Point step; for (step.y ...)`) verhindern die Strength Reduction von `step.y + cell.y`.
- Schleifengrenzen direkt als `type->m_maskSize` statt über eine lokale `size`, wenn das Original den Wert jedes Mal neu lädt.
- `Vector2`/`Point` statt loser float/int-Paare, und `x /= n; y /= n; x += 0.5f; y += 0.5f;` als einzelne Anweisungen.
- Ein eigener `{ }`-Block um eine Hilfsvariable kann die Stackslot-Belegung ändern.
- Ein `inline void`-Helfer mit Referenzparameter kann die Registerbelegung der ganzen Funktion verschieben, auch wenn sein eigener Code noch abweicht.
- variants.py bewertet Teiltreffer anders als reccmp: nur `identical` zählt, alles andere mit matching.py gegenprüfen.
- Sprungbaum im switch: leere IDs als einzelne `case X: break;` statt zusammengefasst, `default: return 1;`, `return 0;` dahinter.
- Konstruktor, der alle Felder nullt und `this` in ecx behält: `memset(this, 0, sizeof(*this));`.
- Zeigerschleife mit `jge` raus und `jmp` zurück: `while (1) { ...; i++; if (i < 256) continue; break; }`.
- Zwei float-Member sollen per `mov` kopiert und erst danach verrechnet werden: Kopie über einen Helfer mit Referenzen (`Copy(Vector3&, const Vector3&)`). `Set(v, x, y, z)` mit Wertparametern verschmilzt Kopie und `-=` auf der FPU (`Vehicle::Think`).
- Zwei FPU-Werte einmal laden und mit sich selbst multiplizieren (`fld y; fld z; fld st(0); fmul st(1)`): `double y = v.y; double z = v.z;` vor `Sq(y) + Sq(z) + Sq(v.x)`.
- Bleibt die Summandenfolge an einer einzelnen Aufrufstelle falsch: dort ausschreiben und schrittweise summieren (`double sum = z * z; sum += x * x; sum += y * y;`).
- `fld konst_member; fsubr [ziel]` und später `fld member; fadd st(1)`: das Member über einen Inline-Getter lesen, beide Male, keine lokale Variable.
- `Magnitude(a) < Distance(b, c)`, bei dem das Original zuerst `Distance` rechnet: Inline-Helfer, der `float distance = Distance(b, c);` in eine Variable legt und dann vergleicht.
- Kopie eines Vektors in ein lokales Ziel mit früh geladenem y: `Vector3& position = m_position; ground.x = position.x; ...` (`Vehicle::DrawDebugBox`, 90 auf 100 %).
- Vertauschte Operanden an ganz anderer Stelle (`fld a; fadd b`) verschwinden oft erst, wenn ein entfernter Ausdruck stimmt: zuletzt behandeln.
- Verändern sich viele Varianten gleich, den Befehlsbereich der Stelle getrennt zählen (difflib je Indexbereich), die Gesamtnote verdeckt Teiltreffer durch Stack-Versatz.
- `T* p = 0; if (x) { p = Lock(x); } if (!p) {...}` legt den Fehlerblock direkt hinter den Test.
- `bool unchanged = a && b; if (!unchanged) {...} else if (!flags) return;` ergibt eine andere Blockreihenfolge als `if (!a || !b)`.
- Rechteckkanten über Inline-Helfer `Right(rect)` / `Bottom(rect)` vergleichen.
- Speichert das Original einen Zeiger zweimal: `p = base; p += offset;` schreiben.
- Listen abräumen mit `for (b = first; b; b = remaining) { remaining = b->next; delete b; }` verdoppelt das `mov ecx, esi` am Schleifenende.
- Uninitialisiertes `const char* directory;` lädt den Parameter neu vom Stack.
- `GetColors(this)[i]` wiederholt aufrufen statt lokalen Zeiger halten ändert die Basis der Induktionsvariablen.
- Schleife mit zwei Fehlercodes als Abbruch: beide in die `for`-Bedingung.
- `char* end = text + sprintf(...)` ergibt `lea` direkt nach dem Call.
- `if (*text) count++; while (...)` ungeschachtelt behält den doppelten Test.
- Mehrfaches "Textbreite messen und zentrieren" ist ein Inline-Helfer `CenterText(text)` mit dem Messaufruf im Ausdruck (DrawTime 90 % auf 100 %).
- Ein Klemm-Makro durch Inline-Funktion mit zwei `if` ersetzen: Parameter werden Register-Konstanten, Zuweisung nur einmal (Application::Init).


- `g_array[strlen(s) - 1]` erzeugt die Adresse array-1, die reccmp nach dem Symbol davor benennt. Das Lückenglobal davor annotieren und die aufeinanderfolgenden Globals mit `= {0}` in einer Datei definieren, dann gilt die Deklarationsreihenfolge.
- x bleibt auf der FPU, y läuft über ein Integerregister in einen Stackslot: `Vector2 to; Copy(to, vec3); Subtract(to, position); atan2(to.y, to.x)` mit Inline-Helfern auf Referenzen (elementweise, `-=`).
- Struct-Zuweisung gegen elementweise `Copy(Vector3&, const Vector3&)` verschiebt die Registerrotation im nachfolgenden Code.
- Operandenreihenfolge `velocity + position`: `float x = v.x; p.x = x + p.x;`.
- Rect aus Position und optionaler Größe: erst `rect.right = pos.x; rect.bottom = pos.y;`, dann im `if`/`else` `+=`.


- Liegt ein Store im Original vor Stores, die im Quelltext davor stehen: die Zuweisung im Quelltext nach vorn ziehen, auch wenn sie unabhängig ist (`ResizeView`, `showCmd`).
- Zwei Globals aus demselben Element, das zweite Laden kommt im Original früh: Inline-Setter mit `const T&` (`SelectView`, `SetScroll`).
- `push 0` vor dem Sprung einer Argumentwahl: `if/else` mit zwei Aufrufen statt `button` vorher zu wählen (`SetupPaintShop`).
- `this` vor den übrigen `push` geladen und ein Aggregat erst hinter dem ersten `push` gefüllt: `T* p = obj->m_palette;` als Local und den inneren Aufruf direkt als Argument, `x->SetColor(p->FindNearest(&c, 10, 0xec))` (`DrawRankingList`).
- Byteweiser Vergleich zweier Farbtabellen, Induktionszeiger in der Reihenfolge des Originals: Struktur mit `operator!=` und Cast im Ausdruck, keine Zeiger- oder Referenz-Locals (`PaletteData::IsEqual`).
- `fld st(0); fmul mem` statt `fld mem; fmul st(1)` bei nur einer Komponente: eine Kopie des Faktors vor genau dieser Komponente (`float factor = p_factor; v.y *= factor;`) in einem eigenen Inline (`Vehicle::Tilt`).
- `mov word ptr [stack], dx` und `cmp word ptr [stack], 1`, obwohl der Wert aus einem Feld kommt: `const short& depth = p_image->m_bytesPerPixel;` (`TBBuffer::DrawImage`).
- Ein überzähliges Neuladen eines Flag-Worts nach `if (mode & 1) index = 1;` verschwindet, wenn das Feld per `const unsigned int&` gebunden wird (geprüft als `BlitIndex(const unsigned int&)`, `TBBuffer::DrawImage`; die Form mit lokaler Referenz ist nicht mit reccmp geprüft).


- Vertauschte Reloads oder Operanden ohne sichtbare Ursache: die Zahl der Deklarationen der Datei proben (N mal `extern int` vor die Funktion). Kippt der Diff ab einem N, hilft ein passendes `#include` (`HandleKeyMessage`, ab 6).
- `add eax, ecx` statt `add ecx, eax`: eine früh deklarierte Referenz auf ein Member (`unsigned int& frameCount = m_frameCount;`) dreht die Operanden, ohne Code zu erzeugen (`TBIButton`).
- Scratch-Register eax/ecx/edx nach einem Aufruf um eins verschoben: weiter vorn ein Member als Argument in eine lokale Variable lesen (`AllocateImage`).
- Loop-invariant gezogene Globals in falscher Folge: Punkt als `const MousePoint&` an einen Inline-Helfer geben (`FindControlUnderMouse`).
- Zwei Null-Zuweisungen nacheinander drehen (`left = 0; top = 0;` wurde `top = 0; left = 0;`), auch wenn der Diff ganz woanders liegt, danach die Kettenzuweisung erneut probieren (`TBInterface::Load`).


- Auswahlschleife mit Minimum: `weakest = &g_channels[i]; lowest = weakest->m_priority;` statt zuerst `lowest = g_channels[i].m_priority;`. Danach stimmt die Registerwahl der ganzen Schleife.
- Ein Wert, der über einen Byte-Store hinweg im Register bleibt: in eine lokale Variable legen und dieselbe Variable weiterrechnen (`range -= m_visibleLines;`).
- `jmp` mitten in eine Rechnung hinein (`lea eax, [eax+eax*4]`): beide Zweige setzen nur den Zwischenwert, die Rechnung steht einmal dahinter.
- Ist der Stackrahmen 4 Byte zu groß, endet eine Dateistruktur vielleicht in `m_data[1]` statt `m_data[0]`.
- Fehlt nur ein Store `mov [x], ecx` vor einem Ausgang: den Ausgang ausschreiben statt `goto` auf das gemeinsame Ende.
- Skalierung eines Vektors, bei der das Original den Faktor einmal lädt (`fld faktor; fld x; fmul st(1)`): Inline-Helfer mit `double`-Faktor (`ScaleByDouble`, `PushOutOfWall` 81 auf 92 % zusammen mit komponentenweisen Kopien).
- Skaliert und verschiebt das Original ein Rechteck, direkt in `rect.m_x`/`m_y` rechnen und am Ende `+=` statt eigener Locals `x`/`y`: traf die Registerwahl (`TBAnim::DrawFrame`).
- `mov edx, eax` nach einem Aufruf vor einer Zentrierung: Aufruf direkt im Ausdruck `x = left + ((width - f()) >> 1)` und `int top` danach, ein Local für `f()` lässt den Wert in `eax` (`DrawCredits`).
- `call timeGetTime` vor dem Store eines anderen Feldes: erst `DWORD until = timeGetTime() + n;`, dann beide Zuweisungen. Die Reihenfolge stimmt danach, die Prozentzahl von `DropButton::OnInput` blieb gleich.
- Vektorlänge mit `fld [ecx+8]; fld [ecx+4]; fld [ecx]` und `fstp st(3)` nach `fsqrt`: `inline float Size(const Vector3&)` mit `float result = (float) sqrt(x*x + y*y + z*z); return result;`. Brachte alle sechs Längen näher (45 auf 50 %), die zwei Längen von `pull` am Ende weichen noch ab (Original speichert und lädt vor `fld st(2); fmul st(3)`).
- Dieselbe Länge mit y und z auf der FPU und x aus dem Speicher (`fld z; fld y; fld st(0); fmul st(1)`): `double z = v.z; double y = v.y;` und `sqrt((y * y + z * z) + v.x * v.x)` (`SlipSize`).
- Kopie vor `Transform` ohne `mov ecx, esi`: in der Inline-Hilfe `Vector3 in; Copy(in, p_vector);` statt `Vector3 in = p_vector;`.
- Zufallswinkel über `Set(v, x, y, z)` statt `v = MakeVector(...)`: spart die 12-Byte-Temporäre, tauscht `matrix`/`orientation` im Rahmen in die Originalreihenfolge (50 auf 55 %).
- `SetRotation` mit dem Identitätsfall als echtem `call`, der mit dem `else`-Zweig zusammengelegt wird: eigene `__forceinline`-Kopie mit `#pragma inline_depth(0)` um `SetIdentity`; im Fall 1 `sin`/`cos` vor den Null-Stores, im Fall 2/3 `m[5] = sx` hinter `m[3]`.
- `p_amount < 0 ? a : b` gegen `p_amount >= 0 ? b : a` dreht die Blockfolge (`jne` statt `je`) bei gleichem Ergebnis (`Toward`).
- `cmp dl, cl` nach `sete cl`: Vergleichsergebnisse in eigene `bool`-Locals legen, ein Ausdruck vergleicht als `int`.
- Mittelpunkt zweier Ecken mit Zwischen-Store: `Middle(Vector2&, a, b)` mit `x = a.x + b.x; y = ...; x *= 0.5f; y *= 0.5f;`. Die Null-Initialisierung von Summen, die auf der FPU bleiben, steht vor diesem Block.
- `float grip = a * b * c; grip *= cond ? x : y;` wertet das Produkt vor dem Test aus, der Ternär im selben Ausdruck kommt zuerst.
- `Copy(forces[i], slip)` statt Strukturzuweisung entfernte eine zusätzliche Induktionsvariable (`sub eax, ecx`) aus der Schleife.
- Hier änderte das Vertauschen zweier `Matrix3`-Deklarationen gleicher Lebensdauer die Stack-Anordnung nicht; Blockgrenzen und Temporäre (`MakeVector`) verschieben die Slots, Variablen in getrennten Blöcken teilen sich Slots. Zum Prüfen: Datei mit `/FAs` übersetzen, die `_name$ = -N`-Zeilen vor `PROC` zeigen die eigene Anordnung.
- Rechtecke, die im Original je einen eigenen Stackplatz haben (Rahmen größer als bei uns), sind namenlose Temporaries: `DrawRect(&TBRect(0, 0, w, h))`. Benannte Block-Locals teilen sich den Platz (`EditPropertiesProc`).
- Welcher Puffer näher an `esp` liegt, folgt nicht Namen oder Deklaration: Statement-Reihenfolge um `memset`/`CHOOSECOLORA` hat die Gruppen getauscht.
- `and ecx,0xff; ... and ecx,0xfffffff8` ist `x & ~7`, nicht `x & 0xf8`.
- `for (i = 0;; i++) { if (i >= 8) return 0; if (treffer) break; }` hält das `return 0` direkt hinter der Schleife.
- `mov [point.x]; mov [spill]; mov [point.y]`: erst `POINT point;`, dann `int x = ...; point.x = x; int y = ...; point.y = y;`.
- Zwei Tabellen parallel als `esi` und `esi+ebp`: zwei eigene Zeiger mit `i++, english++, german++`, Deklarationsreihenfolge zählt (`TranslateText`).
- `setl; dec; and` ist `x = x < 0 ? 0 : x;`, ein Inline-`Clamp` mit `if` springt (`DrawToolTip`).
- `x * (a * b)` mit zwei Feldern: die Klammer lässt VC6 `fld a; fmul b; fmulp` erzeugen, ohne sie wird nacheinander multipliziert (`Vehicle::Ground`, 96,6 auf 97,2 %).
- Eine Summe von Produkten (Skalarprodukt ausgeschrieben): die Summandenfolge im Quelltext ändert die Ladefolge, alle Permutationen probieren (`Vehicle::Unk0x00425920`, 84,2 auf 84,5 %).
- `tools/variants.py` hat eine andere Skala als reccmp: den unveränderten Stand als Variante mitlaufen lassen und nur dagegen vergleichen, Treffer mit `matching.py` bestätigen.
- WindowProc: bei `case` mit Aufruf `break` statt eigenem `return DefWindowProcA(...)`, das Ende hinter dem switch erzeugt die Kopien selbst (`MenuBarProc`).
- `mov edi, eax; ...; mov eax, edi` um einen Aufruf und ein totes `mov edi, eax` im anderen Zweig: eine Rückgabevariable `result`, if/else, ein `return` (`TBFile::Seek`).
- Ein Flag-Bit, das im Original auf dem Stack liegt: `p_event & 1` zweimal ausschreiben statt `int down` (`OnChoice`).
- `xor al, al` vor der Schleife und `mov al, 1` vor dem Ausgang: `bool hit`, `break`, ein `return hit`. `Add(Vector3&, const Vector3&)` verhindert das Weiterreichen der FPU-Werte, das `m.x = other.x + m.x` erzeugt (`FindOverlap`).
- Zwei Mischdurchgänge mit Zwischen-Stores in dieselben Bytes: zwei Inline-Helfer (`ScaleColor`, `AddScaledColor`), Kanäle rückwärts (`DrawGlyphAlpha8`).
- Rahmen 8 Byte zu klein bei einem `Size`: Inline `MakeSize(w, h)`, das per Wert zurückgibt (`Trail::Draw`).
- `m_glyphs[(unsigned char) *p_text]` statt eines Alias-Zeigers `text` spart ein Register; `int remaining = p_length - 1;` ergibt das frühe `lea esi, [ecx-1]` (`GetWidth`).
- Mittelpunkt eines Controls als `POINT from;` statt zweier `int` x/y ergibt die Originalslots (`FindControlInDirection`, 84 auf 94 %).
- Wird ein Global im Original schon vor einer Verzweigung in ein Register geladen (dafür wandern Parameter in andere Register): vor dem `if` in eine lokale Variable lesen, `int id = g_focusControl;` (`FindControlInDirection`, 94,5 auf 100 %).
- Derselbe Block in zwei Zweigen, dessen `inc`/Store-Folge in keiner Anweisungsfolge passt: als `inline`-Helfer mit `int&`-Zähler schreiben (`TakeCorner` in `Vehicle::Ground`).

## Farbindex, Inline-Helfer und Referenzen (14.12.2026)

- 15-Bit-Farbindex: `(((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3)) & 0x7fff` erzeugt die Masken 0x1ff8 und 0x7fff. Die Form mit `& 0xf8` und `<< 2` tut das nicht.
- Inline-Helfer, der eine Struktur liefert: eine lokale Variable, in beiden Zweigen gesetzt, ein `return` am Ende (statt frühem `return` im ersten Zweig) ändert die Registerwahl im Aufrufer stark. `const int&` als Parameter und das Feld in einer lokalen Variable (`TBPalette* palette = page->m_palette;`) bringen danach noch etwas, allein kaum.
- Ein ausgeschriebenes Freigeben statt des Aufrufs eines Inline-Helfers kann die Registerwahl der ganzen Funktion treffen (`TBSoundDeviceWave::Unload`).
- `variants.py` zeigt Verdopplungen von Zweigenden nicht an, das Ergebnis immer mit `matching.py` prüfen.

## Zellschleifen und Klemmen (14.12.2026)

- Zellschleifen über eine Maske: `Point tile; tile.x = x + cell.x; tile.y = y + cell.y;` verhindert die Stärkereduktion und ergibt den Rahmen des Originals (GetStepNormal, GetWallNormal).
- Ein nur teilweise genutztes `Point delta` als Zähler durch `int dx, dy` ersetzen.
- Ein `Point` erst direkt vor dem Aufruf deklarieren, der ihn füllt: dann teilt er sich den Stackplatz mit dem Schleifen-Point.
- `add reg,0x1b4` gegen `lea`: die Zeile `mask = m_carType->m_mask;` gehört hinter beide `-= m_maskSize / 2`.
- `int row = y + cell.y;` als eigene Variable dreht die Operanden des `lea`.
- Normieren ohne `fcomp 0.0` im Original: eigener Helfer ohne Längenprüfung.
- `fcom max` vor `fcom min`: Clamp fragt das obere Ende zuerst (`value >= max ? max : ...`).
- Feldweise kopierte Strukturen (abwechselnd ecx/edx ohne `lea`) stehen im Quelltext als Einzelzuweisungen.
- Früh geladene Globals (in ebx/edi vor der FPU-Arbeit) waren im Quelltext lokale Variablen.

## Zweige, Zentrieren, Achsentausch (14.12.2026)

- if/else, das beide Male das Member setzt: in jedem Zweig direkt zuweisen (`m_frame = first + 1;` und `m_frame = first;`), nicht `int next = first;` mit `next++`. `OnTrackKindButton` damit 100 %.
- Zentrierter Text: Inline-Helfer, der `GetWidth` im Ausdruck aufruft, statt `int width` davor. `DrawTrackInfo` 75,36 auf 81,99 %.
- Achsentausch einer Matrix mit EINEM gemeinsamen `float v` statt `Swap(float&, float&)`: `VehicleDisplay::Draw` 56,85 auf 77,14 %, Rahmen 0x54 wie im Original. Nicht allgemein: `Vehicle::GetCorners` braucht den `Swap`-Helfer (sonst 95,74 %).
- `jbe` bei Zählschleifen heißt `count > 0` auf unsigned, nicht `count`. In `DrawRunsMasked` nur zusammen mit "Höhe vor Breite" gemessen: Wert sinkt, deshalb zurückgenommen.
- `DropButton::OnInput`: das Original hat nur einen `StopRepeat`-Block, alle Zweige springen dorthin, nur der Start der Wiederholung überspringt ihn. Einmal geschrieben geht das Nullregister verloren, deshalb noch offen.

## Fahrphysik: Flags, Indexschleifen, Schleifenende (14.12.2026)

- Zweimal `test byte ptr [mem], 1` / `..., 8` auf dasselbe Flag-Wort ohne Neuladen dazwischen ist bei uns ein `mov eax; test al`: den ersten Test als `(char) (flags & 1)` schreiben, dann liest VC6 beide Male vom Speicher (`VModelList::RestoreBackground`, 69 auf 100 %).
- Zähler auf dem Stack mit `dec`/`jne` und Zeigerbasis auf einem Feld-Offset (`lea ebx, [ecx+0x54]`): Indexschleife mit `m_models[i].feld`, keine Zeigerschleife.
- `dir.z = 0; Normalize(dir);` mit dem gemeinsamen Helfer passte nicht: eigener Helfer mit `squared = x * x + y * y; squared += z * z;` brachte den Stackaufbau (`Vehicle::Unk0x00425920`, 84,5 auf 91 %).
- Norm mit y und z auf der FPU: `double z` vor `double y`, Klammer `(y * y + z * z) + x * x` (`BounceOffVehicle`).
- Referenz auf ein Member früh in der Schleife (`Vector2& normal = m_wallNormal;` vor der lokalen Geschwindigkeit) gibt dem Member ein eigenes Basisregister (ebx) bei allen späteren Zugriffen (`SweepWalls`).
- `fld x; fld y; fstp [tmp]; mov ecx, [tmp]; fstp [ziel.x]`: lokales `Vector2` füllen und dann feldweise ins Ziel kopieren. Struct-Zuweisung oder `MakeVector2` ergeben Integer-Kopien (`SweepWalls`).
- Ein Block, den das Original hinter das Schleifenende legt und der mit `return` endet: `if (!bedingung) { ...; continue; }` und der Block danach ohne `else` (`SweepWalls`, 72 auf 100 % mit den zwei Punkten oben, `Dot2(MakeVector2(...), normal)` und Klemme `value <= min ? min : value`).

## Member-Referenz, Mittelpunkt, Rechteck-Enden (14.12.2026)

- Eine früh deklarierte Member-Referenz (`int& marginY = m_marginY;`) dreht die Operandenfolge aller Additionen mit diesem Member in der ganzen Funktion, auch dort, wo direkt auf das Member zugegriffen wird. Eine Referenz nur in einem inneren Block wirkt nicht gleich (`MyEditButton::Draw` 88,26 auf 99,37 %).
- Mittelpunkt, der im Original vor den Differenzen fertig gerechnet ist (sonst zieht VC6 `x - w/2 - left` zusammen): `Point center; center.x = ...; center.y = ...; int dy = p.y - center.y; int dx = p.x - center.x;` (`GetLoudness` 100 %).
- Rechtes und unteres Ende eines Rechtecks: `rect.right = m_width; rect.right += rect.x;` kippte die Registerwahl (`Bitmap::DrawMasked` 75,54 auf 88,12 %).
- Zweite Variable mit demselben Feld (`int columns = glyph->m_width;` statt `= width`) traf die Registerwahl der ganzen Funktion (`TBFont::DrawString` 53 auf 70 %).
- `Size` aus zwei Umrechnungen: erst `int height`, dann `int width`, danach beide in die Struktur schreiben, und den skalierten Versatz in den vorhandenen `Point offset` zurückschreiben (`Billboard::Draw` 84 auf 94 %, `Trail::Prepare` 84 auf 94 % allein durch den Versatz).

## Kopieren und malnehmen (14.12.2026)

- `fld [Teil]; fmul [Faktor]` statt `fld [Faktor]; fmul [Teil]` bei Faktor aus dem Speicher: im Helfer erst kopieren, dann malnehmen (`r.x = v.x; r.x *= f;`). Bei Faktor auf der FPU reicht `r.x = v.x * f`, nur z brauchte die Kopierform (`Vehicle::Unk0x00425920`, 92 auf 94 %).
- Konstante int-Stores hinter dem `fstp` eines float-Members: die Summe in einem Inline-Helfer mit `float&` schreiben (`value = change + value;`), dann zieht der Scheduler die folgenden `= 0.0f` nicht davor.
- Totes `lea reg, [basis+index*4+offset]` neben dem Laden desselben Elements: Ternary mit zwei Lvalues als Ergebnis eines Inline-Helfers, der eine Referenz liefert, aufgerufen unter derselben Bedingung (`return p->m_palette ? farben[i] : fallback;`). Achtung: in `HandleEditMessage` sank der reccmp-Wert damit von 87,58 auf 81,89 %, nicht übernommen.
- Ein zusätzlicher großer Inline-Helfer verschiebt das Inline-Budget: `SetRotation` hat dann `SetIdentity` eingebettet statt aufgerufen.

## Globals, negierte Vektoren, Schleifenkoordinaten (14.12.2026)

- `member * g_global` lädt bei uns das Global zuerst, das Original das Member: `(double) g_global` an der Stelle (bzw. `double turn = member; turn *= g_global;`) dreht die Reihenfolge (`BounceOffWall`).
- Negiertes `Vector2` in ein `Vector3`: `Set((Vector2&) away, -n.x, -n.y)` statt zweier Zuweisungen ändert die FPU-Reihenfolge (`BounceOffWall`).
- `Vector3 h = ...->m_pivot;` gegen `Vector3 h; Copy(h, ...);`: nur die zweite Form liest das erste Feld vor dem `lea` (`BounceOffWall`).
- Schleifenkoordinate, die nur an einen Aufruf geht: den Ausdruck zweimal im Argument statt einer Variable (`DropButton::DrawList`).

## Inline-Setter, abgeschnittenes Original (14.12.2026)

- Inline-Setter, der einen Parameter in ein Global und in ein Feld schreibt (`SetDevice(map, 0)`), ergibt zwei Speicherungen mit Immediate 0 und danach ein Neulesen des Globals. Zwei direkte Zuweisungen von 0 tun das nicht (`SelectBindingPlayer`, 100 %).
- Zeigt der Diff am Funktionsende nur zusätzliche Zeilen (`call`, `delete`, `ret`), ist unsere Funktion meist zu kurz: ohne bekannte Originalgröße liest reccmp vom Original nur so viele Bytes wie bei uns. Das ist kein zusätzlicher Aufruf.
- Die Note von `tools/variants.py` weicht von reccmp ab (z.B. 99,38 gegen 98,88 %). Vor dem Übernehmen mit `matching.py` und dem Diff gegenlesen.

## Parameterslot, eigener Zeiger, unrotierte Schleife (14.12.2026)

- Ein Parameter, der über `int& width = p_width; width = ...;` umgerechnet wird, landet sofort in seinem Parameterslot. Bei `p_width = ...` zieht VC6 die Division an die Verwendung (`BuildDialogTemplate`, 100 %).
- Das Original prüft `cmp byte ptr [esi]` und lädt den Text in der Schleife neu, bei uns liegt das Zeichen in `al`: eigener Zeiger `const char* text = p_text;` (`GetWidth`, 100 %).
- `test al, al; jbe` hinter einer `unsigned char`-Zählung: `count > 0` statt `count` erzeugt diesen Sprung.
- Konstante 1 in `edi` oder `esi` (kein 8-Bit-Register): `test r8, 1` bleibt ein Immediate. Aus `eax`, `ebx`, `ecx` oder `edx` wird `test bl, al`.
- Äußere Schleife ohne Rotation um eine innere: `while (1) { if (n--) { ...; continue; } break; }`, `while (n--)` wird rotiert (`FindChunk`).
- Vertauschte `lea ecx` / `mov edx` vor einem `__fastcall`: die Argumentreihenfolge prüfen (`CompareStringN` in `FindChunk`).

## Früher Ausgang, getrennte Kette, Stackrahmen (14.12.2026)

- Das Original sichert alle Register am Eingang, bei uns wandern `push ebx` / `push esi` hinter den ersten Test: den ersten Ausgang der Schleife als `return wert;` statt `break` schreiben (`LoadNames`, 100 %).
- Zwei Felder bekommen dieselbe Konstante und das Original hält sie früh in einem eigenen Register: die Zuweisungskette auftrennen und die beiden Zuweisungen um den Nachbarblock legen (`MyListBox::MyListBox`, 100 %).
- Stackrahmen um 4 bis 8 Byte daneben: `cl /FAsc` listet die Stackplätze mit Namen (`_x$ = -24`), so ist der falsche Platz schnell gefunden. Eine gemeinsame Ursache gab es nicht.
- Inline-Kreuzprodukt mit Struktur als Ergebnis macht den Rahmen zu klein, drei lose `float` in Inline-Helfern geben Skalar-Slots (`Grid::GetNormal`).
- Zusammengehörige Grenzen als Paar (`Span horizontal; Span vertical;`) statt vier `int`: die untere Grenze wird ausgelagert und ihr Slot später wiederverwendet. Endpunkte als `POINT start; POINT end;` vermeiden das Ausweichen in den Parameterslot (`DirtyList::AddLine`).
- `variants.py` kann die Rangfolge umkehren: ein funktionsweiter Registertausch kostet in reccmp viel. Jeden Kandidaten mit `matching.py` prüfen.

## Schreibweise von Hilfsfunktionen, Schleifenzeiger, Ebenen (15.12.2026)

- Bei x87-Code kann die Verzahnung von FPU- und Ganzzahlbefehlen abweichen, obwohl beide Ströme für sich gleich sind. Die Ursache liegt dann oft weiter vorn: wie eine kleine Inline-Funktion ihre Werte zusammensetzt. Ein Kreuzprodukt mit lokalen Zwischenwerten (`float x = a.y * b.z; x -= a.z * b.y; r.x = x;`) statt direkter Zuweisung legt die Spaltenkopie der Matrix an die Stelle des Originals (`Vehicle::Unk0x004231a0`). `tools/helpers.py` sucht solche Schreibweisen je Aufrufstelle.
- `a * b - c * d`, bei dem das Original `c` bis zum Ende auf dem Stapel hält (`fld st(1)` statt `fxch`): eine Inline-Funktion mit `float value = a * b; float c2 = c; value -= c2 * d;` (`Grid::GetNormal`).
- Ein Zeiger auf das aktuelle Element, den das Original vor der Schleife lädt und im Schritt weiterzählt: `Vehicle* v = &m_vehicles[i];` vor die Schleife und `v = &m_vehicles[i]` in den Schritt, nicht in den Rumpf (`Vehicles::DrawNames`).
- Welche Adresse eines Strukturelements VC6 als Basisregister einer Schleife nimmt, hängt davon ab, über welchen Weg (`m_boxes[i].m_right` oder `box->m_right`) die Felder zuerst gelesen werden. Breite vor Höhe ausrechnen, wenn das Original rechts vor unten lädt; Funktionsargumente werden von rechts nach links ausgewertet (`Trail::Draw`).
- Ein `lea` in das Register der Breite (`lea edx, [ecx + edx - 1]`): das Ende in die Größe zurückschreiben (`size.width += left - 1;`) statt `left + size.width - 1` neu zu bilden (`Trail::Prepare`).
- Die Reihenfolge der Operanden in `fld a; fmul b` eines Skalarprodukts folgt nicht dem Quelltext allein: ein Wert, der im selben Block schon gelesen wurde (etwa `normal.z` für die Prüfung auf 0), wird als zweiter geladen. Die Reihenfolge der Summanden und die Seite jedes Produkts lassen sich nur im Verbund mit der Prüfung davor treffen (`Vehicle::Ground`, offen).
