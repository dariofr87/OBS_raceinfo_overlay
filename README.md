# OBS_raceinfo_overlay

OBS Studio plugin that shows the upcoming iRacing race on your stream:

`Next Race - [series logo] - Formula Vee - starts in 12:34`

In an official race's practice and qualifying, iRacing already sends the race that follows.
The plugin reads that and keeps two OBS sources up to date.

## Install (step by step)

1. Close OBS.
2. Open https://github.com/dariofr87/OBS_raceinfo_overlay/releases/latest
3. Under **Assets**, click `OBS_raceinfo_overlay-<version>-windows-x64-installer.exe` to download it.
4. Run the downloaded file.
   - Windows may show "Windows protected your PC", because the installer is not code-signed.
     Click **More info**, then **Run anyway**.
   - Allow it to make changes (it installs to `C:\ProgramData\obs-studio\plugins\OBS_raceinfo_overlay`).
5. Click through the installer and finish.

To uninstall: Windows Settings → Apps → "OBS Race Info Overlay (OBS plugin)" → Uninstall.

## Set up

1. In your scene, add a **Text** source with the fixed text `Next Race -`.
2. Add an **Image** source named exactly `iR Series Logo`.
3. Add a **Text** source named exactly `iR Next Race`.
4. Line them up left to right.

The plugin fills `iR Next Race` with `<series name> - starts in <time>`, and points `iR Series Logo` at the series logo.
Both go blank when no race follows (in the race itself, in a standalone practice, or with the sim closed).

- Series names come from `data/series.json` in the plugin folder: `{ "231": "Formula Vee", ... }`.
  iRacing only sends the series ID, not its name. An ID not in the file shows just `starts in <time>`.
- Logos come from `data/logos/<series id>.png` in the plugin folder.
- The start time is an estimate: time left in this session plus the length of each session before the race.
  It does not count the short gaps between sessions.

## Build

Uses the official [obs-plugintemplate](https://github.com/obsproject/obs-plugintemplate) build system.

- Every push builds the plugin and the installer (`build-aux/installer.iss`) on GitHub Actions.
- Pushing a version tag such as `1.0.1` also publishes a GitHub Release with the installer.
  Bump `version` in `buildspec.json` to match before tagging.
- Locally (Visual Studio 2022): `cmake --preset windows-x64` then `cmake --build --preset windows-x64`.

## Tests

```bash
g++ -std=c++17 -Isrc tests/test_logic.cpp src/iracing.cpp src/next-race.cpp -o test_logic && ./test_logic
```
