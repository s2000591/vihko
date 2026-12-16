# Tiekartta

## 1. Työn alla nyt

- v0.5.0 testattavana ([historia.md](historia.md)): yhteinen teemaluettelo.

## 2. Seuraavaksi

- Palautteen mukaan. Muutosjonossa: taulukon solun sisäinen rivitys. Ehdotettu (ei lupaa):
  tagit (Ctrl+klikkaus hakee, sivupalkkiin Tagit-välilehti), nimettömien luonnokset.

## 3. Muutosjono (uudet ideat)

### Ideat 16.12.2026

- **Taulukon solun sisäinen rivitys** (harkitaan myöhemmin, kehittäjä 16.12.2026): pitkä solu
  rivittyy oman sarakkeensa sisällä ja muut sarakkeet pysyvät paikallaan (rivistä tulee
  korkeampi, kuten Excelissä). Nyt liian pitkä taulukkorivi rivittyy kuten muutkin rivit.

- ✅ *Tehty v0.2.0.* **Valittavat värit ja teemat Pumin tyyliin**: ks.
  [suunnitelma.md](suunnitelma.md), Myöhemmin. Pumin teemamoottori ja roolivärit soveltuvin osin.
- ✅ *Tehty v0.2.0.* **Nakkikioski-teema**. Luonnos väreistä:
  tausta yö-asfaltti (lähes musta sininen), teksti kioskin loisteputken valkoinen,
  otsikot neonkyltin punainen ja keltainen hehkulla, tagit sinapinkeltainen,
  TODO ja !! ketsupinpunainen, tehtävät ja tehdyt kurkkusalaatin vihreä,
  kommentit paahdetun sipulin ruskea, erotinviiva hintataulun reunus.
  Kursori kuin paistolevyllä kärähtänyt nakki (kehittäjä 16.12.2026: "hyvä", mukaan teemaan).

- ✅ *Tehty v0.4.0 (lupa 16.12.2026).* **Automaattinen tallennus ja varmuuskopiot.** Päätökset
  (kehittäjä hyväksyi ehdotuksen 16.12.2026):
  - Tallennus 2 s kirjoitustauon jälkeen, välilehteä vaihtaessa ja ikkunasta poistuttaessa.
    Päälle / pois: Tiedosto → Automaattinen tallennus (oletus päällä).
  - Varmuuskopiot Vihkon datakansioon (`%LOCALAPPDATA%\Attic Workshop\Vihko\varmuus\`), ei muistiinpanojen
    viereen. Säilytys: tunnin välein päivän ajalta, päivän välein kuukauden ajalta (lisäksi
    tiheämmin viimeisiltä tunneilta). Tiedoston alkuperäinen sisältö talteen heti avattaessa.
  - Palautus: Tiedosto → Aiemmat versiot… (esikatselu, palautus kumottavana muutoksena).
  - Nimetön, tallentamaton tiedosto kysytään yhä suljettaessa (luonnokset myöhemmin, jos tarvitaan).
- ✅ *Tehty v0.4.0.* **Rivikomennot:** Alt+↑/↓ siirtää rivejä, Ctrl+D monistaa, Ctrl+Shift+K
  poistaa, F5 päivämäärä, Shift+F5 päivämäärä ja kellonaika.
- ✅ *Tehty v0.4.0.* **Muutosloki ohjelmaan** (kehittäjä 16.12.2026): Ohje → Muutosloki.

### Nakkikioskin ideat, joita ei vielä tehty

- ✅ *Tehty v0.3.0:* Hakutulokset ketsupinpunaisina.
