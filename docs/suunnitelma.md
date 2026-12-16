# Vihko: suunnitelma

Luonnos 16.12.2026.

## Tavoite

Oma tekstieditori muistiinpanoille, Notepadin korvaaja **omaan käyttöön**. Tiedostot pysyvät
tavallisina .txt-tiedostoina, mutta Vihko korostaa [Vihko-formaatin](vihko-formaatti.txt)
merkinnät (otsikot, listat, tehtävät, taulukot, tagit jne.) ja käsittelee tabulaattorit
paremmin kuin Notepad.

Vanhat muistiinpanot korjataan vähitellen uuden formaatin mukaisiksi. Formaattia ei
soviteta vanhoihin tiedostoihin.

**Tärkein syy koko ohjelmalle (kehittäjä 16.12.2026):** sisennettyjen pitkien rivien rivitys
sisennettynä (ks. formaatin kohta "Sisennys ja pitkät rivit"). Tämä tehdään ensimmäisenä ja
sen toimivuus ratkaisee editorikomponentin valinnan.

## Tekniikka

- C++17 ja Qt 6 (Widgets), CMake, Windows. Sama pohja kuin Lipastossa.
- Valittu C++ (16.12.2026) nopean käynnistyksen ja pienen exen takia. Koodin kirjoittaa
  Claude, kehittäjä testaa ja ohjaa.
- Editori `QPlainTextEdit`, korostus `QSyntaxHighlighter`.
- Elastiset tabulaattorit: sarakkeiden leveydet lasketaan taulukkolohkon riveistä ja
  asetetaan riveittäin (`QTextOption::setTabs`).

## Ensimmäinen versio (v0.1)

0. **Ensin prototyyppi rivityksestä:** sisennetyn rivin ja listarivin jatkorivit oikeaan kohtaan.
   Kokeillaan `QPlainTextEdit`, tarvittaessa `QTextEdit` tai oma rivitys.
1. Avaa, tallenna, tallenna nimellä; UTF-8, säilyttää tiedoston rivinvaihdot (CRLF/LF).
2. Korostus Vihko-formaatin mukaan.
3. Listojen jatkaminen Enterillä, Tab / Shift+Tab sisentää.
4. Elastiset tabulaattorit taulukoille.
5. Otsikot rivin vaihto- ja korostuskomennoilla: Ctrl+1/2/3 tekee rivistä otsikon (auttaa
   vanhojen muistiinpanojen korjaamisessa), Ctrl+0 poistaa.
6. Sisennettyjen ja listarivien rivitys sisennettynä (riippuva sisennys, vain näytössä).
   Toteutus: rivikohtainen `QTextBlockFormat` (vasen marginaali + negatiivinen `textIndent`).
7. Sivupalkki (piilotettavissa), kaksi välilehteä:
   - **Otsikot:** tiedoston otsikot tasoittain, klikkaus siirtyy kohtaan.
   - **Merkintäopas:** lyhyt lunttilappu formaatin merkinnöistä ja pikanäppäimistä.

## Myöhemmin

- Otsikon alla olevan osion taittaminen kiinni.
- Useampi tiedosto välilehdillä.
- **Teemat ja valittavat värit Pumin tyyliin** (kehittäjä 16.12.2026): Vihkon voi halutessa
  tehdä Pumin näköiseksi (musta 80-luvun pääte, amber, hehkuvat reunat), jos se onnistuu
  helposti. Teemamoottori kuten Pumissa: jokaisella merkintätyypillä (otsikko 1–3, tagi,
  tehtävä, kommentti, TODO…) on roolivärinsä, ja käyttäjä voi vaihtaa jokaisen värin itse.
  Teemoja ainakin: Amber-pääte, 80-luvun neon, CGA, vaalea, **Nakkikioski** (ks. tiekartta).
- Linkin avaus Ctrl+klikkauksella, tehtävän tilan vaihto Ctrl+Enterillä.
- Tiedostoliitos .txt-tiedostoihin.
