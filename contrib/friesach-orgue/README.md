# Friesach .orgue csomag készítése (saját használatra)

Ez a mappa **nem tartalmazza** a Friesach mintakészletet. A Friesach Piotr
Grabowski ingyenes, de nem szabad licencű mintakészlete
(https://piotrgrabowski.pl/friesach/, „© Piotr Grabowski. All Rights Reserved.”),
ezért a mintákat és az ebből készült .orgue csomagot nem terjesztjük.
Mindenki a szerző oldaláról töltse le a készletet.

A `Friesach_orgue_csomag.ps1` a saját gépeden lévő (akár módosított)
Friesach ODF-ből és mintákból GrandOrgue .orgue csomagot készít:

1. kigyűjti az ODF összes fájlhivatkozását (wav/wv minták, képek),
2. ellenőrzi, hogy mind megvan-e,
3. megírja a tömörítetlen ZIP64 .orgue fájlt az `organindex.ini`-vel együtt.

Az eredeti fájlokhoz nem nyúl. Nem használja a `GrandOrgueTool`-t, mert
annak a jelenlegi változata abszolút ODF-útvonalat ír az `organindex.ini`-be
(`GOArchiveCreator` → `GOOrgan::SetODFPath` normalizálja az útvonalat).

## Használat

Kattints duplán a `Friesach_orgue_csomag.bat` fájlra, vagy PowerShellben:

```powershell
.\Friesach_orgue_csomag.ps1 -Odf "C:\Friesach_orgona\Friesach_GrandOrgue\Friesach.organ" `
    -Kimenet "C:\Friesach_orgona\Friesach_modositott.orgue"
.\Friesach_orgue_csomag.ps1 -CsakEllenorzes   # csak ellenőriz, nem ír csomagot
```

Utána: GrandOrgue → Fájl → Orgonacsomag telepítése (Ctrl+I). A .orgue fájlt
hagyd a helyén, a GrandOrgue onnan olvassa a mintákat.
