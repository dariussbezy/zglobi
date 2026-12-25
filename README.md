# Zglobi

Joc nativ pentru iPhone: bile de jeleu cu fizică soft-body. Două la fel se unesc într-una mai mare, până la Curcubeu.

## Ce are

- 12 bile, fiecare cu fața ei, care se turtesc, tremură și se uită după bila care cade
- trei moduri: Clasic, 2 minute, Relax (fără final)
- patru abilități: schimbă, scutură, lărgește paharul, sparge o bilă
- serii de uniri și Turbo: puncte duble, bilele la fel se atrag, primești o abilitate
- salvare automată a partidei în fiecare mod, recorduri, temă de noapte, română și engleză
- 120 Hz pe iPhone 15 Pro, vibrații Taptic Engine, sunet și muzică sintetizate în timp real

Merge pe orice iPhone cu iOS 16 sau mai nou. Nu are reclame, cont sau conexiune la internet.

## Compilare pe GitHub Actions

Workflow-ul `.github/workflows/ios.yml` rulează pe `macos-26-intel` la fiecare push pe `main`, sau manual din fila Actions.
Rezultatul e artefactul **Zglobi-unsigned.ipa**, care se descarcă direct, fără zip. Pentru un release cu link direct (`Zglobi.ipa`): Actions, iOS, **Run workflow**, scrii versiunea și confirmi.

IPA-ul nu e semnat, iar iPhone-ul acceptă doar aplicații semnate. Variante:

- **Feather**: Library, +, Import from URL, cu linkul din release; are nevoie de certificatul tău
- **Sideloadly** sau **AltStore**, cu un Apple ID gratuit: semnează la instalare; se reînnoiește la 7 zile
- **Xcode** pe un Mac: deschide `Zglobi.xcodeproj`, alege echipa ta la Signing, apasă Run
- **cont Apple Developer**: valabil un an, plus TestFlight

## Structură

| Folder | Conține |
|---|---|
| `Core/` | C++17 portabil: fizica, regulile, desenul, sunetul |
| `App/` | Swift: Metal, atingeri, vibrații, audio, salvare |
| `Tests/` | teste de fizică și joc, cu un bot care joacă partide întregi |
| `Web/` | același nucleu în WebAssembly, pentru previzualizare |
| `Tools/` | scripturi: compilare iOS, simulator, atlas de fonturi, iconiță |

```sh
Tests/run.sh              # testele nucleului, pe Mac sau Linux
Tools/build_ios.sh ipa    # IPA nesemnat (pe Mac)
Web/build.sh              # Web/zglobi.html (pip install ziglang)
```

## De unde reglezi jocul

- mărimea bilelor: `kRadius` în `Core/game.cpp`
- cât de moale e jeleul: `stiff` în `setMaterial` și amortizarea `kd`, în `Core/physics.cpp`
- frecvența bilelor: `randomTier` în `Core/game.cpp`
- culorile: `kTier` în `Core/view.cpp`

Fonturile Bagel Fat One și Rubik sunt sub licența SIL OFL (`Tools/fonts`).
