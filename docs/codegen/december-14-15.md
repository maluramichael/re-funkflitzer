# Funde vom 14. und 15.12.2026

Part of [codegen.md](../codegen.md).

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
