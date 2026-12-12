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
