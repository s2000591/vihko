# Versiohistoria

## v0.5.0 (16.12.2026): yhteinen teemaluettelo

- Yhteinen teemaluettelo (kehittäjä 16.12.2026: "yhteinen teemaluettelo ok, hyvä idea"): samat teemat samoilla tunnuksilla Vihkossa, Kotiruudussa ja Ullakossa
  (src/teemat.*, yhteinen tiedosto).
- Uudet teemat: Tumma, Paperi, Solarized vaalea, Solarized tumma, Nord, C64 ja Vihreä fosfori.
  Ne lasketaan yhteisen teeman perussävyistä ja rooliväreistä (otsikot linkkiväristä, tagit,
  tehtävät ja TODO tilaväreistä). Valinta ja hakuosuma mukautuvat kontrastiin.
- Vihkon omat teemat (Vaalea, Amber-pääte, 80-luvun neon, CGA, Nakkikioski) ennallaan, samoin
  itse muokatut värit (Näytä → Värit…) kaikille teemoille.
- Testi teematLuettavia: jokaisessa teemassa teksti 4.5:1 ja merkinnät 3:1 taustaa vasten.

## v0.4.0 (16.12.2026): automaattitallennus, varmuuskopiot, rivikomennot ja muutosloki

- **Automaattinen tallennus** (Tiedosto → Automaattinen tallennus, oletus päällä): tallentaa
  2 s kirjoitustauon jälkeen, välilehteä vaihtaessa, toiseen ohjelmaan siirryttäessä, välilehteä
  suljettaessa ja Vihkosta poistuttaessa. Nimetön tiedosto kysytään yhä. Epäonnistuminen näkyy
  tilarivillä (ei ponnahdusikkunaa).
- **Varmuuskopiot:** tiedoston sisältö avaushetkellä ja jokainen tallennus talteen Vihkon
  datakansioon (`%LOCALAPPDATA%\Attic Workshop\Vihko\varmuus`). Säilytys: 2 tuntia 5 minuutin,
  päivä tunnin ja 30 päivää päivän välein; jaksosta säilyy vanhin, joten heti sotkettu tiedosto ei
  korvaa avausversiota. Ks. [varmuuskopiot.md](varmuuskopiot.md).
- **Tiedosto → Aiemmat versiot…:** versiot ajan mukaan ("12 min sitten"), esikatselu, Palauta
  (kumottavissa Ctrl+Z:lla), Avaa kansio.
- **Rivikomennot:** Alt+↑ / Alt+↓ siirtää riviä tai valittuja rivejä, Ctrl+D monistaa,
  Ctrl+Shift+K poistaa, F5 päivämäärä (16.12.2026), Shift+F5 päivämäärä ja kellonaika (21.55).
- **Ohje-valikko:** Muutosloki (tämä tiedosto), Pikanäppäimet, Tietoja Vihkosta. Ne ovat ohjelman
  sisällä, joten ne vastaavat aina asennettua versiota. Päivityksen jälkeen tilarivillä vihje.

## v0.3.0 (16.12.2026): haku, taittaminen, zoomaus ja tiedostoliitos

- **Etsi ja korvaa** (Ctrl+F / Ctrl+H): palkki editorin alareunassa. Löytää jo kirjoittaessa,
  kaikki osumat korostetaan teeman hakuvärillä (uusi rooli *Hakuosumat*; Nakkikioskissa
  ketsupinpunainen), laskuri "2 / 4". Enter / Shift+Enter ja F3 / Shift+F3 seuraava / edellinen,
  haku kiertää. Valinnat Aa (isot ja pienet erikseen) ja Koko sana. Korvaa (Enter
  korvauskentässä) ja Korvaa kaikki (Ctrl+Alt+Enter), joka kumoutuu yhdellä Ctrl+Z:lla. Esc sulkee.
  Valittu teksti tulee haettavaksi.
- **Siirry riville** (Ctrl+G) ja **Tiedosto → Viimeisimmät** (12 tiedostoa, Alt+T V 1–9).
- **Tilarivi:** rivi / rivejä, sarake, sanamäärä, merkistö ja rivinvaihdot, zoomaus.
- **Zoomaus:** Ctrl++ / Ctrl+- ja Ctrl+rulla (50–300 %), Ctrl+Numpad 0 palauttaa (ei Ctrl+Alt+0,
  koska se on suomalaisella näppäimistöllä AltGr+0 = `}`). Kaikki välilehdet, muistetaan.
  Kumoamishistoria säilyy (fontin vaihto Fontti…-valikosta tyhjentää sen yhä). Rajoitus: jos
  heti zoomauksen jälkeen kumoaa jotain, Tee uudelleen ei ole sen jälkeen käytössä.
- **Osion taittaminen** (vain näytössä): Ctrl+M taittaa / avaa kursorin otsikon osion,
  Ctrl+Shift+M kaikki, sivupalkissa otsikon tuplaklikkaus. Taitetun otsikon perässä
  "⋯ n riviä", klikkaus avaa. Osion lopun tyhjät rivit jäävät näkyviin. Nuolet hyppäävät
  taitetun osion yli; haku, Ctrl+G ja sivupalkki avaavat osion, jos kohde on sen sisällä.
  Otsikkomerkin poisto tuo rivit näkyviin. Taitot eivät tallennu.
- **Tiedostoliitos:** `scripts/liitos.ps1` rekisteröi Vihkon .txt-tiedostoille (nykyinen
  käyttäjä): Avaa sovelluksessa -lista ja oletussovellukset-sivu (oletukseksi valitaan siellä
  itse, Windows ei salli ohjelman asettaa sitä). `-Poista` poistaa.
- **Yksi Vihko kerrallaan:** tiedosto, joka avataan Vihkolla (tuplaklikkaus, Avaa sovelluksessa),
  kun Vihko on jo auki, avautuu auki olevaan ikkunaan uudeksi välilehdeksi. Vihkon käynnistys
  ilman tiedostoa tuo auki olevan ikkunan esiin.
- Merkintäoppaaseen haku- ja näkymänäppäimet.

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
