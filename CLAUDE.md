# Vihko: ohjeet koodia tai suunnitelmaa muuttavalle

Lue ennen muutoksia [docs/suunnitelma.md](docs/suunnitelma.md) ja
[docs/vihko-formaatti.txt](docs/vihko-formaatti.txt).

- **Tiedostot pysyvät puhtaana tekstinä.** Vihko ei koskaan kirjoita tiedostoon mitään muuta
  kuin käyttäjän kirjoittaman tekstin: ei piilotettua metatietoa, ei muotoilukoodeja. Tiedoston
  merkistö (UTF-8) ja rivinvaihdot (CRLF/LF) säilyvät.
- **Formaatin muutokset** tehdään ensin tiedostoon docs/vihko-formaatti.txt ja vasta sitten koodiin.
- **Ei tuhoja huomaamatta:** tallentamattomista muutoksista kysytään aina ennen sulkemista.
  Automaattitallennus (v0.4.0, voi kytkeä pois) tallentaa nimetyt tiedostot itse, mutta silloin
  jokaisesta tallennuksesta jää varmuuskopio (docs/varmuuskopiot.md). Nimetön tiedosto kysytään aina.
- **Teemat:** src/teemat.* on yhteinen tiedosto Kotiruudun ja Ullakon kanssa (pidä samana kaikissa).
- **Työtapa:** kehittäjän ideoita ei toteuteta heti, vaan ne kirjataan tiedostoon
  [docs/tiekartta.md](docs/tiekartta.md), ja toteutetaan vasta luvalla. Bugit saa korjata heti.
