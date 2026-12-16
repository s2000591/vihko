#pragma once
// Sivupalkin merkintäopas. Kirjoitettu Vihko-formaatilla, joten se näkyy korostettuna.

inline const char *merkintaopas()
{
    return R"(# Merkintäopas

## Otsikot
Ctrl+1	# Otsikko
Ctrl+2	## Ala
Ctrl+3	### Taso 3
Ctrl+0	ei otsikkoa
Ctrl+Shift+L	ISOT → Isot

## Listat
- viiva
* tähti
1. numero
Enter	jatkaa
Enter tyhjällä	lopettaa
Tab	sisentää
Shift+Tab	vähentää
Shift+Enter	ei listaa

## Tehtävät
[ ] tekemättä
[x] tehty
Ctrl+Enter	vaihtaa

## Taulukot
Solut tabilla:
Nimi	Väri
Daalia	punainen

## Muut
++tagi
16.12.2026  2026-12-16
https://linkki.fi
(Ctrl+klikkaus avaa)
> sivuhuomio
// kommentti
TODO ja !! huomioksi
**lihavointi**  _alleviivaus_
--- erotinviiva

```
koodi: ei korostusta
```

## Haku ja siirtyminen
Ctrl+F	etsi
Ctrl+H	korvaa
F3	seuraava
Shift+F3	edellinen
Ctrl+G	riville
Esc	sulje haku

## Rivit
Alt+↑ / ↓	siirrä
Ctrl+D	monista
Ctrl+Shift+K	poista
F5	päivämäärä
Shift+F5	+ kello

## Näkymä
Ctrl+M	taita osio
Ctrl+Shift+M	kaikki
Ctrl++	suurenna
Ctrl+-	pienennä
Ctrl+Num 0	koko 100 %
F9	sivupalkki
)";
}
