# Javor: violina, viola, čelo i kontrabas u jednom pluginu

Originalan gudački synth zasnovan na fizičkom modelovanju. Ne koristi semplove.

## Kako do gotovog VST3 (bez programiranja)

1. Napravi nalog na github.com i novi prazan repozitorij.
2. Otpremi sav sadržaj ovog foldera, uključujući skriveni folder `.github`.
3. Otvori karticu **Actions**, sačekaj da se "Build Javor" završi i preuzmi `Javor-Windows` ili `Javor-macOS`.
4. Kopiraj `Javor.vst3`:
   - Windows: `C:\Program Files\Common Files\VST3`
   - macOS: `~/Library/Audio/Plug-Ins/VST3` (za Logic: `Javor.component` u `~/Library/Audio/Plug-Ins/Components`)
5. U DAW-u pokreni ponovno skeniranje plugina.

Plugin nije digitalno potpisan. Ako ga macOS blokira:
`xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Javor.vst3`

## Kompajliranje na svom računaru

Potrebni su CMake 3.22+, Git i Visual Studio 2022 (C++) ili Xcode.

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release

Rezultat je u `build/Javor_artefacts/Release`.

## Sviranje

| Kontrola | Djelovanje |
|---|---|
| CC1 (mod wheel) | dinamika: krešendo i dekrešendo dok nota traje |
| Jačina udara, aftertouch | dinamika kad se CC1 ne koristi |
| CC21 | dodatni vibrato |
| CC11 | ekspresija |
| CC74 / MPE slide | položaj gudala |
| CC64 | sustain |
| MIDI note 12-21 | izbor artikulacije, redom kao dugmad |

- **Legato** uključen: jedan glas, preklopljene note klize. Isključen: do 12 glasova.
- **Swell**: automatsko bujanje i stišavanje dugih nota. Isključuje se čim pomjeriš CC1.
- **Dyn range**: raspon između najtišeg i najglasnijeg.
- **MPE**: kanal 1 je glavni, 2-16 su note, a bend je 48 polutonova.
- Za kvartet otvori četiri instance, svaku sa svojim instrumentom.

## Testovi zvučnog motora

    g++ -O2 -std=c++17 Tests/stress.cpp -o stress && ./stress

## Licenca

Plugin koristi JUCE, koji ima svoje licencne uslove. Provjeri ih na juce.com prije javne objave ili prodaje.
