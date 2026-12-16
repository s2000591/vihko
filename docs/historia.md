# Versiohistoria

## v0.2.0 (16.12.2026): teemat ja välilehdet

- **Teemat** (Näytä → Teema): Vaalea, Amber-pääte (Pumin musta pääte, lohkokursori, hehkuvat
  reunat), 80-luvun neon, CGA (16 väriä, sininen sivupalkki ja koodilohko) ja **Nakkikioski**.
  Teema värittää koko ikkunan (Fusion-tyyli). Valinta muistetaan.
- **Värit…** (Näytä): jokaisen roolin värin voi vaihtaa itse, tallentuu teemakohtaisesti;
  "Palauta teeman värit" palauttaa alkuperäiset.
- **Kursorit:** viiva, lohko (Amber, CGA) ja **nakki** (Nakkikioski): nakki tirisee ja kärähtää,
  kun kursori seisoo paikallaan (alkaa 20 s, täysin kärähtänyt 5 min), liike tuo tuoreen nakin.
  Tallentamaton tiedosto: Nakkikioskissa ♨, muissa ●.
- **Välilehdet:** useampi tiedosto auki. Ctrl+N / Ctrl+T uusi, Ctrl+W sulkee (kysyy
  tallentamattomista), keskinappi sulkee, Ctrl+Tab / Ctrl+Shift+Tab ja Ctrl+PgDown / PgUp
  vaihtavat, välilehtiä voi järjestää raahaamalla. Avaa voi valita monta tiedostoa, jo auki
  oleva tiedosto vain valitaan. Tallenna kaikki: Ctrl+Alt+S.
- **Istunto:** auki olleet (tallennetut) tiedostot avautuvat seuraavalla käynnistyksellä.
- **Raahaus:** tiedostojen pudotus editoriin avaa ne välilehtiin.
- Sivupalkin otsikot seuraavat valittua välilehteä.

## v0.1.0 (16.12.2026): korostus, listat, taulukot, sivupalkki

- **Korostus** formaatin mukaan: otsikot (kolme tasoa, isommalla), listamerkit, tehtävät (tehty
  yliviivattuna), `++tagit`, päivämäärät, linkit, `>` sivuhuomiot, `//` kommentit, `TODO` ja `!!`,
  `**lihavointi**`, `_alleviivaus_`, koodilohko ``` (ei korostusta sisällä), erotinviiva `---`
  piirretään viivana.
- **Elastiset tabit:** peräkkäiset tabirivit samalla sisennyksellä ovat taulukko, sarakkeet
  linjassa pisimmän solun mukaan (rako = tabin leveys). Listarivitkin voivat olla taulukkoa.
- **Listat:** Enter jatkaa listaa (numero kasvaa, tehtävä alkaa tekemättömänä), tyhjällä
  rivillä lopettaa; Shift+Enter ilman jatkoa. Tab listarivin alussa sisentää, Shift+Tab vähentää,
  usean rivin valinta sisentyy kerralla.
- **Komennot:** Ctrl+1/2/3 otsikko, Ctrl+0 pois, Ctrl+Shift+L isot kirjaimet tavallisiksi,
  Ctrl+Enter tehtävän tila, Ctrl+klikkaus avaa linkin. Muokkaa-valikossa kaikki.
- **Sivupalkki** (F9): tiedoston otsikot puuna (klikkaus siirtyy) ja merkintäopas.
- **Fontti** valittavissa (Näytä → Fontti…, vain tasalevyiset), muistetaan.
- Liittäminen: Windowsin CRLF-rivinvaihdot eivät enää tuplaa rivejä.
- Pikanäppäimet: [pikanappaimet.md](pikanappaimet.md).

## v0.0.1 (16.12.2026): rivityksen prototyyppi

- Perusikkuna: Uusi, Avaa, Tallenna, Tallenna nimellä. Kysyy tallentamattomista muutoksista.
- Tiedosto säilyy tavulleen: UTF-8 (myös BOM) tai vanha ANSI, CRLF/LF, sitovat välilyönnit.
  Tallennus väliaikaisen tiedoston kautta (keskeytynyt tallennus ei riko tiedostoa).
- **Rivitys sisennyksen kohdalta:** tabilla sisennetyn rivin jatkorivit alkavat sisennyksen
  kohdalta, listarivin (`- `, `* `, `1. `, `[ ] `, `- [ ] `, `> `) jatkorivit merkin jälkeen.
  Vain näytössä, tiedostoon ei lisätä mitään.
- Tabin leveys valittavissa (Näytä → Tabin leveys), oletus 4. Fontti Consolas 11.
- Ctrl+Z kumoaa tekstin ja sisennyksen yhdellä painalluksella.
- Tekniikka: `QTextEdit` (rivikohtainen marginaali + negatiivinen ensimmäisen rivin sisennys),
  koska `QPlainTextEdit` ei huomioi rivikohtaisia marginaaleja.
