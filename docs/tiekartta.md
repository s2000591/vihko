# Tiekartta

## 1. Työn alla nyt

- v0.2.0 testattavana ([historia.md](historia.md)).

## 2. Seuraavaksi

- Palautteen mukaan. Suunnitelman "Myöhemmin"-lista: osion taittaminen, tiedostoliitos
  ([suunnitelma.md](suunnitelma.md)).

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

- **Automaattinen tallennus ja varmuuskopiot** (kirjattu, ei toteutuslupaa, kehittäjä
  16.12.2026): tiedostot tallentuvat automaattisesti, ja niistä pidetään varmuuskopioita siltä
  varalta, että tiedoston sotkee vahingossa. Avoimet kysymykset ennen toteutusta:
  - Milloin tallennetaan: tauon jälkeen (esim. 2 s kirjoittamatta), välilehteä vaihtaessa,
    ikkunasta poistuttaessa?
  - Mihin varmuuskopiot: Vihkon omaan datakansioon (`%LOCALAPPDATA%\Vihko\varmuus\`), ei
    muistiinpanojen viereen, jotta kansiot pysyvät siisteinä.
  - Montako versiota ja kuinka kauan (esim. tunnin välein päivän ajalta, päivän välein kuukauden
    ajalta) ja miten vanha versio palautetaan (Tiedosto → Aiemmat versiot…, vertailu).
  - Uusi tiedosto, jota ei ole vielä tallennettu: luonnos datakansioon, ettei mitään katoa.
  - Sääntö "kysytään tallentamattomista" (CLAUDE.md) muuttuu, kun automaattitallennus on päällä.

### Nakkikioskin ideat, joita ei vielä tehty

- Hakutulokset ketsupinpunaisina (kun haku tulee).
