# Rekisteroi Vihkon .txt-tiedostoille (vain nykyiselle kayttajalle, ei vaadi jarjestelmanvalvojaa).
# - Vihko tulee "Avaa sovelluksessa" -listaan
# - Vihko nakyy Windowsin oletussovelluksissa, josta sen voi valita .txt-tiedostojen oletukseksi
#   (Windows ei anna ohjelman asettaa itseaan oletukseksi, joten viimeinen klikkaus on sinun)
# Vihko on jo auki -> tuplaklikattu tiedosto avautuu sen uuteen valilehteen.
#
# Kaytto:  liitos.ps1                         rekisteroi C:\dev\vihko\Vihko.exe
#          liitos.ps1 -Exe D:\jokin\Vihko.exe muu sijainti
#          liitos.ps1 -Poista                 poistaa rekisteroinnin
#
# hae-vihko.ps1 asentaa aina samaan kansioon, joten rekisterointi sailyy paivityksissa.

param(
    [string]$Exe = "C:\dev\vihko\Vihko.exe",
    [switch]$Poista
)
$ErrorActionPreference = 'Stop'

$luokat = "HKCU:\Software\Classes"
$progId = "Vihko.txt"
$kyvyt = "HKCU:\Software\Vihko\Capabilities"

function Ilmoita-Shellille {
    # Resurssienhallinta lukee liitokset uudelleen (SHChangeNotify SHCNE_ASSOCCHANGED).
    Add-Type -Namespace Vihko -Name Shell -MemberDefinition @'
[System.Runtime.InteropServices.DllImport("shell32.dll")]
public static extern void SHChangeNotify(int eventId, int flags, System.IntPtr item1, System.IntPtr item2);
'@ -ErrorAction SilentlyContinue
    [Vihko.Shell]::SHChangeNotify(0x08000000, 0, [IntPtr]::Zero, [IntPtr]::Zero)
}

function Aseta([string]$polku, [string]$nimi, $arvo, [string]$tyyppi = "String") {
    if (-not (Test-Path $polku)) { New-Item -Path $polku -Force | Out-Null }
    if ($nimi -eq "") { Set-Item -Path $polku -Value $arvo }
    else { New-ItemProperty -Path $polku -Name $nimi -Value $arvo -PropertyType $tyyppi -Force | Out-Null }
}

if ($Poista) {
    foreach ($p in "$luokat\$progId", "$luokat\Applications\Vihko.exe", "HKCU:\Software\Vihko\Capabilities") {
        if (Test-Path $p) { Remove-Item $p -Recurse -Force }
    }
    Remove-ItemProperty -Path "$luokat\.txt\OpenWithProgids" -Name $progId -ErrorAction SilentlyContinue
    Remove-ItemProperty -Path "HKCU:\Software\RegisteredApplications" -Name "Vihko" -ErrorAction SilentlyContinue
    Ilmoita-Shellille
    Write-Host "Vihkon rekisterointi poistettu. Jos Vihko oli .txt-tiedostojen oletus, Windows kysyy seuraavalla kerralla uudelleen." -ForegroundColor Green
    exit 0
}

if (-not (Test-Path $Exe)) {
    Write-Host "Ei loydy: $Exe (aja ensin hae-vihko.ps1 tai anna -Exe)" -ForegroundColor Red
    exit 1
}
$Exe = (Resolve-Path $Exe).Path
$komento = "`"$Exe`" `"%1`""

# Tiedostotyyppi (ProgID)
Aseta "$luokat\$progId" "" "Vihko-muistiinpano"
Aseta "$luokat\$progId\DefaultIcon" "" "`"$Exe`",0"
Aseta "$luokat\$progId\shell\open\command" "" $komento
# .txt -> "Avaa sovelluksessa" -lista
Aseta "$luokat\.txt\OpenWithProgids" $progId ([byte[]]@()) "None"
# Sovellus itse (nimi listoissa)
Aseta "$luokat\Applications\Vihko.exe" "FriendlyAppName" "Vihko"
Aseta "$luokat\Applications\Vihko.exe\SupportedTypes" ".txt" ""
Aseta "$luokat\Applications\Vihko.exe\shell\open\command" "" $komento
# Oletussovellukset-sivu
Aseta $kyvyt "ApplicationName" "Vihko"
Aseta $kyvyt "ApplicationDescription" "Muistiinpanoeditori .txt-tiedostoille"
Aseta "$kyvyt\FileAssociations" ".txt" $progId
Aseta "HKCU:\Software\RegisteredApplications" "Vihko" "Software\Vihko\Capabilities"
Ilmoita-Shellille

Write-Host "Vihko rekisteroity: $Exe" -ForegroundColor Green
Write-Host ""
Write-Host "Oletukseksi .txt-tiedostoille (kerran):"
Write-Host "  Asetukset avautuu Vihkon sivulle -> .txt -> valitse Vihko."
Write-Host "  Tai: hiiren oikea .txt-tiedoston paalla -> Avaa sovelluksessa -> Valitse toinen sovellus"
Write-Host "       -> Vihko -> Aina."
$vastaus = Read-Host "Avataanko oletussovellusten asetukset nyt? (k/e)"
if ($vastaus -eq "k") { Start-Process "ms-settings:defaultapps?registeredAppUser=Vihko" }
