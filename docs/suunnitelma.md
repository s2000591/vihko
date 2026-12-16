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

## Ensimmäinen versio (v0.1) ✅ tehty v0.1.0 (16.12.2026)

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

- ✅ *Tehty v0.3.0:* Otsikon alla olevan osion taittaminen kiinni.
- ✅ *Tehty v0.2.0:* Useampi tiedosto välilehdillä.
- ✅ *Tehty v0.2.0:* **Teemat ja valittavat värit Pumin tyyliin** (kehittäjä 16.12.2026): Vihkon voi halutessa
  tehdä Pumin näköiseksi (musta 80-luvun pääte, amber, hehkuvat reunat), jos se onnistuu
  helposti. Teemamoottori kuten Pumissa: jokaisella merkintätyypillä (otsikko 1–3, tagi,
  tehtävä, kommentti, TODO…) on roolivärinsä, ja käyttäjä voi vaihtaa jokaisen värin itse.
  Teemoja ainakin: Amber-pääte, 80-luvun neon, CGA, vaalea, **Nakkikioski** (ks. tiekartta).
- ✅ *Tehty v0.5.0:* **Yhteinen teemaluettelo (kehittäjä 16.12.2026: "yhteinen teemaluettelo ok, hyvä idea").** src/teemat.* on yhteinen tiedosto Kotiruudun ja Ullakon kanssa
  (pidä samana kaikissa). Vihkon omat käsin tehdyt teemat käytetään sellaisenaan; muut lasketaan
  perussävyistä (`johda` teema.cpp:ssä). Uusi teema lisätään yhteiseen tiedostoon, jolloin se tulee
  kaikkiin kolmeen ohjelmaan. Vihkon "vaalea" on yhteisen luettelon "light".
- ✅ *Tehty v0.3.0:* Tiedostoliitos .txt-tiedostoihin (scripts/liitos.ps1) ja yksi Vihko kerrallaan.
- ✅ *Tehty v0.3.0:* Etsi ja korvaa, Siirry riville, tilarivi, zoomaus, viimeisimmät tiedostot.
