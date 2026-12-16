# Versiohistoria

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
