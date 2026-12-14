# Installér Briiz

## macOS
1. Pak `Briiz-macOS.zip` ud.
2. Kopiér filerne:
   - `Briiz.component` (AU, til Logic, GarageBand og MainStage) → `~/Library/Audio/Plug-Ins/Components/`
   - `Briiz.vst3` (Ableton, Bitwig, Cubase, Reaper m.fl.) → `~/Library/Audio/Plug-Ins/VST3/`
   - `Briiz.app` (standalone) → `Programmer`
   (Mappen `~/Library` er skjult. I Finder: tryk ⌘⇧G og indsæt stien.)
3. Pluginet er ikke signeret af Apple, så macOS blokerer det første gang. Åbn Terminal og kør:
   ```
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/Briiz.component
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Briiz.vst3
   xattr -dr com.apple.quarantine /Applications/Briiz.app
   ```
4. Genstart din DAW. Logic Pro skal måske scanne plugins igen (Indstillinger → Plug-in Manager).

## Windows
1. Pak `Briiz-Windows.zip` ud.
2. Kopiér `Briiz.vst3` til `C:\Program Files\Common Files\VST3\`.
3. `Briiz.exe` er standalone-versionen og kan køre hvor som helst.

---

# Installing Briiz (English)

**macOS:** copy `Briiz.component` to `~/Library/Audio/Plug-Ins/Components/`, `Briiz.vst3` to
`~/Library/Audio/Plug-Ins/VST3/` and `Briiz.app` to Applications. The plugin is not notarised, so run
`xattr -dr com.apple.quarantine <path>` on each file once, then restart your DAW.

**Windows:** copy `Briiz.vst3` to `C:\Program Files\Common Files\VST3\`. `Briiz.exe` is the standalone app.
