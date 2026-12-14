# Installér Briiz på din Mac

1. Pak den hentede zip-fil ud (dobbeltklik) og dobbeltklik på **Briiz-Installer.pkg**.
2. Første gang siger macOS, at den ikke kan bekræfte udvikleren, fordi Briiz ikke er
   signeret af Apple. Tryk **OK**, og gør så følgende:
   - Åbn **Systemindstillinger → Anonymitet & sikkerhed**
   - Rul ned til beskeden om "Briiz-Installer.pkg" og tryk **Åbn alligevel**
   - Skriv din adgangskode
3. Følg installeren: **Fortsæt → Installer**. Under *Tilpas* kan du fravælge AU, VST3 eller appen.
4. Genstart din DAW og find **Briiz** blandt dine instrumenter.

Installeren lægger filerne her:

| Del | Til | Placering |
|---|---|---|
| Audio Unit | Logic Pro, GarageBand, MainStage | `/Library/Audio/Plug-Ins/Components/Briiz.component` |
| VST3 | Ableton Live, Bitwig, Cubase, Reaper m.fl. | `/Library/Audio/Plug-Ins/VST3/Briiz.vst3` |
| App | Spil uden DAW | `/Programmer/Briiz.app` |

**Logic Pro finder den ikke?** Åbn *Logic Pro → Indstillinger → Plug-in-manager* og tryk *Nulstil og scan igen*.

**Afinstallér:** slet de tre filer ovenfor.

---

## English
Unzip the download, double-click **Briiz-Installer.pkg**. As Briiz is not signed by Apple, macOS blocks it the first time:
open **System Settings → Privacy & Security** and click **Open Anyway**. Then click Continue → Install
and restart your DAW. Files go to `/Library/Audio/Plug-Ins/Components`, `/Library/Audio/Plug-Ins/VST3` and `/Applications`.
