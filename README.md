# Vihko

Oma tekstieditori muistiinpanoille (C++ / Qt 6, Windows). Tiedostot ovat tavallisia
.txt-tiedostoja, joiden merkinnät Vihko korostaa.

- Formaatti: [docs/vihko-formaatti.txt](docs/vihko-formaatti.txt)
- Suunnitelma: [docs/suunnitelma.md](docs/suunnitelma.md)
- Tiekartta ja ideat: [docs/tiekartta.md](docs/tiekartta.md)

## Käännös ja testiversio

GitHub Actions kääntää Windows-version jokaisesta mainiin tulevasta koodimuutoksesta.
Uusin versio kansioon `C:\dev\vihko`: `scripts\hae-vihko.ps1` (vaatii GitHub CLI:n).

Paikallisesti: `cmake -B build && cmake --build build --config Release`, testit `build/Release/testit`.
Versiohistoria: [docs/historia.md](docs/historia.md).
