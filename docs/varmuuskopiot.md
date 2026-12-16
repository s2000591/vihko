# Varmuuskopiot ja automaattitallennus (v0.4.0)

## Automaattitallennus

Tiedosto → Automaattinen tallennus (oletus päällä). Nimetty tiedosto tallentuu itsestään:

- 2 sekunnin kirjoitustauon jälkeen
- välilehteä vaihtaessa ja suljettaessa
- kun Vihko menettää fokuksen (toinen ohjelma eteen)
- Vihkosta poistuttaessa

Nimetöntä tiedostoa ei tallenneta: siitä kysytään suljettaessa kuten ennen. Epäonnistunut
automaattitallennus näkyy tilarivillä, ja tiedosto jää tallentamattomaksi (merkki välilehdessä).

## Varmuuskopiot

Jokainen tallennus (myös Ctrl+S) ja tiedoston sisältö avaushetkellä kopioidaan Vihkon
datakansioon, ei muistiinpanojen viereen:

    %LOCALAPPDATA%\Attic Workshop\Vihko\varmuus\<tiiviste polusta>\
        tiedosto.txt                  alkuperäinen polku (tunnistamista varten)
        20261216-215503-120.txt       tiedoston tavut sellaisenaan (merkistö, rivinvaihdot)

Samaa sisältöä kuin uusin kopio ei tallenneta uudelleen.

**Karsinta** jokaisen tallennuksen jälkeen:

| Ikä | Säilyy |
|---|---|
| alle 2 h | yksi kopio 5 minuutin jaksoa kohden |
| 2 h – 1 vrk | yksi tunnissa |
| 1 – 30 vrk | yksi päivässä |
| yli 30 vrk | poistetaan |

Jaksosta säilyy **vanhin** kopio (tila jakson alussa), ja lisäksi uusin aina. Näin heti
avaamisen jälkeen sotkettu ja automaattisesti tallennettu tiedosto ei korvaa avaushetken versiota.

## Palautus

Tiedosto → Aiemmat versiot…: lista (aika, "12 min sitten", koko) ja esikatselu. **Palauta tämä
versio** korvaa editorin sisällön tavallisena muokkauksena: Ctrl+Z tuo nykyisen takaisin, ja
automaattitallennus tallentaa palautetun (nykyinen jää varmuuskopioihin). **Avaa kansio** avaa
tiedoston varmuuskopiokansion Resurssienhallintaan.

Toteutus: `src/varmuus.cpp` (testit: `varmuus*` tiedostossa tests/testit.cpp).
