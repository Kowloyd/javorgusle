# Javor: violina, viola, čelo i kontrabas u jednom pluginu

Originalan gudački synth zasnovan na fizičkom modelovanju. Ne koristi semplove.

![Interfejs](docs/interfejs.png)

Zvučni demo: [solo i kvartet](demo/Javor-demo.mp3), [sve tehnike i divisi](demo/Javor-tehnike.mp3), [glissando](demo/Javor-glissando.mp3), [kontrabas](demo/Javor-kontrabas.mp3), [preseti](demo/Javor-preseti.mp3), [pizzicato](demo/Javor-pizzicato.mp3), [staccato, martelé, snap i col legno](demo/Javor-kratke-tehnike.mp3)

## Kako do gotovog VST3 (bez programiranja)

1. Prijavi se na GitHub i otvori karticu **Actions** u ovom repozitoriju.
2. Otvori najnoviji uspješan "Build Javor".
3. Na dnu stranice, pod **Artifacts**, preuzmi `Javor-Windows` ili `Javor-macOS` i raspakuj.
4. Kopiraj `Javor.vst3`:
   - Windows: `C:\Program Files\Common Files\VST3`
   - macOS: `~/Library/Audio/Plug-Ins/VST3` (za Logic: `Javor.component` u `~/Library/Audio/Plug-Ins/Components`)
5. U DAW-u pokreni ponovno skeniranje plugina.

Plugin nije digitalno potpisan. Ako ga macOS blokira:
`xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Javor.vst3`

## Logic Pro (macOS)

1. Kopiraj `Javor.component` u `~/Library/Audio/Plug-Ins/Components`.
2. U Terminalu pokreni: `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/Javor.component`
3. Pokreni Logic, napravi Software Instrument traku i izaberi AU Instruments > Javor Audio > Javor.
4. Ako ga nema: Logic Pro > Settings > Plug-in Manager, pa Reset & Rescan Selection.

## Ableton Live (Windows)

1. Kopiraj `Javor.vst3` u `C:\Program Files\Common Files\VST3`.
2. U Settings > Plug-Ins uključi VST3 System Folders i klikni Rescan.
3. Prevuci Javor iz Plug-Ins na MIDI traku.

## Preseti

Biraju se iz menija pored imena Javor. Preset ne mijenja MPE i Bend range. Izmjene preseta DAW pamti u projektu.

**Random** nasumično mijenja sve kontrole osim MPE i Bend range, u granicama koje ostaju svirljive. Uključi **Keep instr.** da instrument, tehnika, Divisi, Legato i Output ostanu isti. **Undo** vraća zvuk prije posljednjeg klika na Random.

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
| MIDI note 12-24 | izbor artikulacije, redom kao dugmad |

- **Legato** uključen: jedan glas, preklopljene note klize. Isključen: do 12 glasova.
- **Swell**: automatsko bujanje i stišavanje dugih nota. Isključuje se čim pomjeriš CC1.
- **Dyn range**: raspon između najtišeg i najglasnijeg.
- **MPE**: kanal 1 je glavni, 2-16 su note, a bend je 48 polutonova.
- **Divisi**: svaki glas akorda svira drugi instrument, najviši violina, najniži kontrabas. Note koje već zvuče zadržavaju svoj instrument.
- **Fortepiano**: jak početak pa nagli pad. Sa CC1 poslije pada crtaš krešendo.
- **Glissando**: drži notu i odsviraj sljedeću. Ton ravnomjerno klizi do nje, a trajanje određuje **Gliss time** (0,1 do 6 s). Uz Divisi drži akord i odsviraj sljedeći: svaki instrument klizi do svoje nove note.
- **Pizzicato**: dužinu zvonjenja određuje **Release**.
- **Harmonics** (flažoleti): sviraš visinu koja treba da zazvuči.
- Za potpunu kontrolu nad kvartetom otvori četiri instance, svaku sa svojim instrumentom.

## Testovi zvučnog motora

    g++ -O2 -std=c++17 Tests/stress.cpp -o stress && ./stress
    g++ -O3 -std=c++17 Tests/render.cpp -o render && python3 Tests/tuning.py ./render

## Licenca

Plugin koristi JUCE, koji ima svoje licencne uslove. Provjeri ih na juce.com prije javne objave ili prodaje.
