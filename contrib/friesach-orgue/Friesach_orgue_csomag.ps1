<#
  Friesach_orgue_csomag.ps1

  A saját gépen lévő (módosított) Friesach ODF-ből és a hozzá tartozó
  mintákból GrandOrgue .orgue csomagot (organ package) készít.

  Csak SAJÁT HASZNÁLATRA. A Friesach mintakészlet Piotr Grabowski
  tulajdona (© All Rights Reserved), az elkészült .orgue fájlt ne tedd
  közzé és ne add tovább a szerző engedélye nélkül.

  Mit csinál:
   1. Beolvassa az ODF-et, és kigyűjti belőle az összes hivatkozott fájlt
      (wav/wv minták, képek, InfoFilename).
   2. Ellenőrzi, hogy mind megvan-e a lemezen.
   3. Megírja a .orgue fájlt (tömörítetlen ZIP64, ahogy a GrandOrgue
      várja): az ODF-et, a mintákat pontosan az ODF-ben szereplő néven,
      és az organindex.ini-t. Az ODF mappáján kívülre mutató vagy abszolút
      hivatkozások a csomagban a "kulso\" mappába kerülnek, és a csomagba
      tett ODF-másolatban ezeket átírja.
  Az eredeti ODF-hez és mintákhoz nem nyúl. Nem kell hozzá GrandOrgueTool
  (annak a mostani változata hibás organindex.ini-t ír: abszolút ODF-útvonalat).

  Használat (PowerShell):
    .\Friesach_orgue_csomag.ps1
    .\Friesach_orgue_csomag.ps1 -Odf "C:\Friesach_orgona\Friesach_GrandOrgue\Friesach.organ" `
        -Kimenet "C:\Friesach_orgona\Friesach_modositott.orgue"
    .\Friesach_orgue_csomag.ps1 -CsakEllenorzes    (csak megnézi, minden fájl megvan-e)
#>
[CmdletBinding()]
param(
  [string]$Odf = 'C:\Friesach_orgona\Friesach_GrandOrgue\Friesach.organ',
  [string]$Kimenet = '',
  [string]$Cim = 'Friesach (módosított, saját használatra)',
  [switch]$CsakEllenorzes
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version 2

function Hiba([string]$uzenet) {
  Write-Host ''
  Write-Host "HIBA: $uzenet" -ForegroundColor Red
  exit 1
}

# ---------------------------------------------------------------- ODF ------
if (-not (Test-Path -LiteralPath $Odf -PathType Leaf)) {
  Hiba "Nem találom az ODF-et: $Odf  (add meg: -Odf ""...\Friesach.organ"")"
}
$Odf = (Resolve-Path -LiteralPath $Odf).ProviderPath
$odfDir = Split-Path -Parent $Odf
$odfName = Split-Path -Leaf $Odf
if (-not $Kimenet) {
  $Kimenet = Join-Path (Split-Path -Parent $odfDir) 'Friesach_modositott.orgue'
}
$Kimenet = [IO.Path]::GetFullPath($Kimenet)

$bytes = [IO.File]::ReadAllBytes($Odf)
if ($bytes.Length -ge 2 -and $bytes[0] -eq 0x1F -and $bytes[1] -eq 0x8B) {
  Hiba 'Az ODF tömörített formátumú; ezt a script nem tudja feldolgozni.'
}
# A GrandOrgue ugyanígy dönt: UTF-8, ha van BOM, különben ISO-8859-1.
$bom = ($bytes.Length -ge 3 -and $bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF)
if ($bom) {
  $enc = New-Object System.Text.UTF8Encoding($true)
  $text = $enc.GetString($bytes, 3, $bytes.Length - 3)
} else {
  $enc = [Text.Encoding]::GetEncoding(28591)
  $text = $enc.GetString($bytes)
}

$kiterjesztesek = @('.wav', '.wv', '.bmp', '.png', '.jpg', '.jpeg', '.gif')

# A GrandOrgue a hivatkozást normalizálja (. és .. feloldása), és a
# csomagban PONTOSAN ezzel a névvel (kis-/nagybetű is számít) keresi.
function Normalizal([string]$p) {
  $p = $p.Replace('/', '\')
  $resz = New-Object System.Collections.Generic.List[string]
  $kilog = $false
  foreach ($s in $p.Split('\')) {
    if ($s -eq '' -or $s -eq '.') { continue }
    if ($s -eq '..') {
      if ($resz.Count -gt 0) { $resz.RemoveAt($resz.Count - 1) } else { $kilog = $true }
      continue
    }
    $resz.Add($s)
  }
  return @{ Nev = ($resz -join '\'); Kilog = $kilog }
}

$sorok = [regex]::Split($text, '(?<=\n)')
$ujSorok = New-Object System.Collections.Generic.List[string]
$fajlok = @{}          # csomagbeli név (kisbetűs kulcs) -> @{Nev; Forras}
$hianyzik = New-Object System.Collections.Generic.List[string]
$atirt = 0
$hivatkozas = 0
$szakasz = ''
$orgonaAdat = @{ ChurchName = ''; OrganBuilder = ''; RecordingDetails = '' }

foreach ($sor in $sorok) {
  $vege = ''
  $tartalom = $sor
  if ($tartalom.EndsWith("`r`n")) { $vege = "`r`n"; $tartalom = $tartalom.Substring(0, $tartalom.Length - 2) }
  elseif ($tartalom.EndsWith("`n")) { $vege = "`n"; $tartalom = $tartalom.Substring(0, $tartalom.Length - 1) }

  $megj = ''
  $torzs = $tartalom
  $pv = $torzs.IndexOf(';')
  if ($pv -ge 0) { $megj = $torzs.Substring($pv); $torzs = $torzs.Substring(0, $pv) }
  $eq = $torzs.IndexOf('=')
  $tt = $torzs.Trim()
  if ($tt.StartsWith('[') -and $tt.EndsWith(']')) { $szakasz = $tt.Substring(1, $tt.Length - 2) }
  if ($tt.StartsWith('[') -or $eq -le 0) { $ujSorok.Add($sor); continue }

  $kulcs = $torzs.Substring(0, $eq)
  $ertek = $torzs.Substring($eq + 1).Trim()
  if ($szakasz -eq 'Organ' -and $orgonaAdat.ContainsKey($kulcs)) { $orgonaAdat[$kulcs] = $ertek }
  $ext = [IO.Path]::GetExtension($ertek).ToLowerInvariant()
  $fajlE = ($kiterjesztesek -contains $ext) -or ($kulcs.Trim() -eq 'InfoFilename' -and $ertek -ne '')
  if (-not $fajlE -or $ertek.Contains('GO:')) { $ujSorok.Add($sor); continue }

  $hivatkozas++
  $abszolut = ($ertek -match '^[A-Za-z]:' -or $ertek.StartsWith('\') -or $ertek.StartsWith('/'))
  if ($abszolut) { $forras = $ertek } else { $forras = [IO.Path]::Combine($odfDir, $ertek) }
  $forras = [IO.Path]::GetFullPath($forras)

  if (-not [IO.File]::Exists($forras)) {
    if (-not $hianyzik.Contains($ertek)) { $hianyzik.Add($ertek) }
    $ujSorok.Add($sor); continue
  }

  $n = Normalizal $ertek
  if ($abszolut -or $n.Kilog) {
    # Külső fájl: a csomagban a kulso\ alá kerül.
    $nev = 'kulso\' + ((Normalizal ($forras -replace ':', '')).Nev)
  } else {
    $nev = $n.Nev
  }
  $k = $nev.ToLowerInvariant()
  if ($fajlok.ContainsKey($k)) {
    $nev = $fajlok[$k].Nev   # azonos fájl más kis-/nagybetűvel: egységesítjük
  } else {
    $fajlok[$k] = @{ Nev = $nev; Forras = $forras }
  }

  if ($nev -cne $ertek) {
    $atirt++
    $sor = $kulcs + '=' + $nev + $megj + $vege
  }
  $ujSorok.Add($sor)
}

Write-Host "ODF:               $Odf"
Write-Host "Fájlhivatkozások:  $hivatkozas"
Write-Host "Csomagolandó fájl: $($fajlok.Count)"
Write-Host "Átírt hivatkozás:  $atirt"
if ($hianyzik.Count -gt 0) {
  Write-Host ''
  Write-Host "Hiányzó fájlok ($($hianyzik.Count)):" -ForegroundColor Yellow
  $hianyzik | Select-Object -First 30 | ForEach-Object { Write-Host "  $_" }
  Hiba 'Az ODF olyan fájlokra hivatkozik, amelyek nincsenek meg. Csomag nem készült.'
}
$meret = 0
foreach ($f in $fajlok.Values) { $meret += (New-Object IO.FileInfo($f.Forras)).Length }
Write-Host ("Minták+képek:      {0:N1} GB" -f ($meret / 1GB))
if (-not $orgonaAdat['ChurchName']) { Hiba 'Az ODF [Organ] szakaszából hiányzik a ChurchName.' }
if ($CsakEllenorzes) { Write-Host 'Ellenőrzés kész (-CsakEllenorzes), csomag nem készült.'; exit 0 }

# ------------------------------------------------------- csomagíró --------
Add-Type -TypeDefinition @'
using System;
using System.IO;
using System.Text;
public static class FriesachOrgue {
  static uint[] tbl;
  static void InitCrc() {
    tbl = new uint[256];
    for (uint i = 0; i < 256; i++) {
      uint c = i;
      for (int k = 0; k < 8; k++) c = ((c & 1) != 0) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
      tbl[i] = c;
    }
  }
  static uint Crc(uint crc, byte[] b, int n) {
    crc = ~crc;
    for (int i = 0; i < n; i++) crc = tbl[(crc ^ b[i]) & 0xFF] ^ (crc >> 8);
    return ~crc;
  }
  // Egy bejegyzés: helyi fejléc + ZIP64 extra + adat, majd a fejléc CRC-jének utólagos beírása.
  static void Entry(FileStream o, BinaryWriter w, MemoryStream cd, string name, Stream src) {
    byte[] nb = Encoding.UTF8.GetBytes(name.Replace('\\', '/'));
    long off = o.Position;
    w.Write(0x04034b50u); w.Write((ushort)45); w.Write((ushort)0x0800); w.Write((ushort)0);
    w.Write((ushort)0); w.Write((ushort)0);
    long crcPos = o.Position;
    w.Write(0u); w.Write(0xFFFFFFFFu); w.Write(0xFFFFFFFFu);
    w.Write((ushort)nb.Length); w.Write((ushort)20); w.Write(nb);
    w.Write((ushort)1); w.Write((ushort)16);
    long sizePos = o.Position;
    w.Write(0L); w.Write(0L);
    w.Flush();
    byte[] buf = new byte[1 << 20];
    uint crc = 0; long len = 0; int n;
    while ((n = src.Read(buf, 0, buf.Length)) > 0) { o.Write(buf, 0, n); crc = Crc(crc, buf, n); len += n; }
    long end = o.Position;
    o.Position = crcPos; w.Write(crc); w.Flush();
    o.Position = sizePos; w.Write(len); w.Write(len); w.Flush();
    o.Position = end;
    BinaryWriter c = new BinaryWriter(cd);
    c.Write(0x02014b50u); c.Write((ushort)45); c.Write((ushort)45); c.Write((ushort)0x0800); c.Write((ushort)0);
    c.Write((ushort)0); c.Write((ushort)0); c.Write(crc); c.Write(0xFFFFFFFFu); c.Write(0xFFFFFFFFu);
    c.Write((ushort)nb.Length); c.Write((ushort)28); c.Write((ushort)0); c.Write((ushort)0); c.Write((ushort)0);
    c.Write(0u); c.Write(0xFFFFFFFFu); c.Write(nb);
    c.Write((ushort)1); c.Write((ushort)24); c.Write(len); c.Write(len); c.Write(off);
    c.Flush();
  }
  public static void Write(string outPath, string[] names, string[] sources,
                           string odfName, byte[] odf, byte[] index) {
    InitCrc();
    MemoryStream cd = new MemoryStream();
    long count = 0;
    using (FileStream o = new FileStream(outPath, FileMode.CreateNew, FileAccess.ReadWrite, FileShare.None, 1 << 20)) {
      BinaryWriter w = new BinaryWriter(o);
      Entry(o, w, cd, odfName, new MemoryStream(odf)); count++;
      for (int i = 0; i < names.Length; i++) {
        using (FileStream s = new FileStream(sources[i], FileMode.Open, FileAccess.Read, FileShare.Read, 1 << 20))
          Entry(o, w, cd, names[i], s);
        count++;
        if ((i + 1) % 500 == 0) Console.WriteLine("  " + (i + 1) + " / " + names.Length + " fájl");
      }
      Entry(o, w, cd, "organindex.ini", new MemoryStream(index)); count++;
      long cdOff = o.Position;
      cd.Position = 0; cd.CopyTo(o);
      long end64 = o.Position;
      w.Write(0x06064b50u); w.Write(44L); w.Write((ushort)45); w.Write((ushort)45);
      w.Write(0u); w.Write(0u); w.Write(count); w.Write(count); w.Write(cd.Length); w.Write(cdOff);
      w.Write(0x07064b50u); w.Write(0u); w.Write(end64); w.Write(1u);
      w.Write(0x06054b50u); w.Write((ushort)0); w.Write((ushort)0); w.Write((ushort)0xFFFF); w.Write((ushort)0xFFFF);
      w.Write(0xFFFFFFFFu); w.Write(0xFFFFFFFFu); w.Write((ushort)0);
      w.Flush();
    }
  }
}
'@

# A csomagba kerülő ODF (szükség esetén átírt hivatkozásokkal)
$ki = New-Object System.Collections.Generic.List[byte]
if ($bom) { $ki.AddRange([byte[]](0xEF, 0xBB, 0xBF)) }
$ki.AddRange($enc.GetBytes((-join $ujSorok)))
$odfBytes = $ki.ToArray()

# organindex.ini (UTF-8 BOM-mal, ezt a GrandOrgue így olvassa)
function IniErtek([string]$v) { return ($v -replace '[\r\n]', ' ') }
$index = "[General]`r`nTitle=$(IniErtek $Cim)`r`nDependencyCount=0`r`nOrganCount=1`r`n" +
  "[Organ001]`r`nFilename=$odfName`r`nChurchName=$(IniErtek $orgonaAdat['ChurchName'])`r`n" +
  "OrganBuilder=$(IniErtek $orgonaAdat['OrganBuilder'])`r`nRecordingDetails=$(IniErtek $orgonaAdat['RecordingDetails'])`r`n"
$indexBytes = [byte[]]((New-Object System.Text.UTF8Encoding($true)).GetPreamble() + [Text.Encoding]::UTF8.GetBytes($index))

$nevek = New-Object System.Collections.Generic.List[string]; $forrasok = New-Object System.Collections.Generic.List[string]
foreach ($f in ($fajlok.Values | Sort-Object { $_.Nev })) { $nevek.Add($f.Nev); $forrasok.Add($f.Forras) }

$kiDir = [IO.Path]::GetDirectoryName($Kimenet)
[IO.Directory]::CreateDirectory($kiDir) | Out-Null
if ([IO.File]::Exists($Kimenet)) {
  $regi = $Kimenet + '.regi'
  if ([IO.File]::Exists($regi)) { [IO.File]::Delete($regi) }
  [IO.File]::Move($Kimenet, $regi)
  Write-Host "A korábbi csomagot átneveztem: $regi"
}

Write-Host ''
Write-Host "Csomag írása: $Kimenet"
Write-Host '(a minták méretétől függően ez több percig is tarthat)'
try {
  [FriesachOrgue]::Write($Kimenet, $nevek.ToArray(), $forrasok.ToArray(), $odfName, $odfBytes, $indexBytes)
} catch {
  if ([IO.File]::Exists($Kimenet)) { [IO.File]::Delete($Kimenet) }
  Hiba ("A csomag írása nem sikerült: " + $_.Exception.GetBaseException().Message)
}

$kesz = Get-Item -LiteralPath $Kimenet
Write-Host ''
Write-Host ("KÉSZ: {0}  ({1:N1} GB)" -f $kesz.FullName, ($kesz.Length / 1GB)) -ForegroundColor Green
Write-Host 'Telepítés: GrandOrgue > Fájl > Orgonacsomag telepítése (Ctrl+I), majd válaszd ki ezt a fájlt.'
Write-Host 'A .orgue fájlt hagyd ezen a helyen: a GrandOrgue innen olvassa a mintákat.'
Write-Host 'Saját használatra készült: a szerző engedélye nélkül ne add tovább.'
