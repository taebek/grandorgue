# Crescendo pedál (Rollschweller)

A GrandOrgue beépített crescendója a Setter része: 4 program (A–D), mindegyik 32 lépés.
A pedált egy ODF panelre `Type=Swell` elemmel lehet kitenni (a `Type=CrescendoLabel`
az aktuális lépés számát mutatja). A lépések a beállításfájlban (.cmb) tárolódnak,
ezért az orgona mellé egy alapértelmezett `<odf neve>.cmb` fájl tehető (csomagban is),
ezt használja a GrandOrgue, amíg a felhasználónak nincs saját beállítása.

`OverrideMode=N` (hozzáadó mód): a crescendo a kézzel behúzott regiszterekhez
hozzáad, visszafelé csak a saját maga által behúzottakat veszi le.

## Demo V1

- `packages/demo-*.orgue`: új `Cresc.` pedál a R és GO redőnypedál mellett,
  és beépített `demo.cmb` 16 fokozatú crescendóval (A program, 32 lépés).
- Mivel a csomag tartalma megváltozott, új azonosítót kapott (a fájlnév a SHA1-e).

## crescendo_cmb.py

Crescendo programot ír egy .cmb fájlba (újat hoz létre vagy a meglévőt frissíti
biztonsági mentéssel). Lásd a fájl elején a leírást és a `demo_spec.json` mintát.

    python crescendo_cmb.py --cmb demo.cmb --spec demo_spec.json --church "GrandOrgue demo V1"
