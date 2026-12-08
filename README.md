# MultiLeaderboard (PC & Quest Native)

An open-source combined leaderboard mod for Beat Saber.

Now you can have **BeatLeader**, **ScoreSaber**, and **AccSaber Reloaded** combined in one Dark Gold UI — on both **PC** (`1.40.8` & `1.44.1`) and **Meta Quest Native** (`1.40.8_7379`, Scotland2)!

> Note: You still need the ScoreSaber mod installed to upload your scores to ScoreSaber.

### PC
![PC preview](./Media/cover.png)

### Quest Native (1.40.8)
![Quest Native preview](./Media/quest-native.jpg)

## Usage

### PC (`1.40.8` / `1.44.1`)
- Download the `.zip` archive for your Beat Saber version from [Releases](https://github.com/avalage/MultiLeaderBoard/releases) and extract it into your Beat Saber installation directory (`Plugins/MultiLeaderboard.dll`).
- Make sure all required [PC dependencies](#dependencies) are installed and up to date.

### Quest Native (`1.40.8_7379`, Scotland2)
- Download `MultiLeaderboard-Quest-1.40.8.qmod` from [Releases](https://github.com/avalage/MultiLeaderBoard/releases).
- Install it via **ModsBeforeFriday (MBF)**, **Encore**, or **QuestPatcher** (standalone `libmultileaderboard.so` — installs alongside stock `BeatLeader`, delegating score uploads to official `BeatLeader` when installed).
- Make sure all required [Quest Native dependencies](#dependencies) are installed.

If you have any suggestions or bug reports, you can leave them in my DMs on Discord: `avalage`.

## Dependencies

### PC — Beat Saber `1.40.8`
- **BSIPA** (`^4.2.2`)
- **BeatSaberMarkupLanguage (BSML)** (`^1.6.6`)
- **SiraUtil** (`^3.1.0`)
- **SongCore** (`^3.15.2`)
- **BS Utils** (`^1.12.1`)
- **[LeaderboardCore](https://github.com/rithik-b/LeaderboardCore)** (`^1.7.0`)
- **[BeatLeader `0.10.666` (`1.40.8`)](https://github.com/BeatLeader/beatleader-mod/releases/tag/v0.10.666)** *(includes `Reactive.BeatSaberSDK ^0.2.0` and handles official BeatLeader score submission)*
- **ScoreSaber** *(optional, required to submit ScoreSaber scores)*

Most PC dependencies are available in [BSManager](https://github.com/Zagrios/bs-manager), [ModAssistant](https://github.com/Assistant/ModAssistant/releases/latest), or on [BeatMods](https://beatmods.com/).

### PC — Beat Saber `1.44.1`
- **BSIPA** (`^4.2.2`)
- **BeatSaberMarkupLanguage (BSML)** (`^1.6.6`)
- **SiraUtil** (`^3.1.0`)
- **SongCore** (`^3.15.2`)
- **BS Utils** (`^1.12.1`)
- **[LeaderboardCore](https://github.com/rithik-b/LeaderboardCore)** (`^1.7.0`)
- **Reactive** (`^1.0.0`)
- **ScoreSaber** *(optional, required to submit ScoreSaber scores)*

### Quest Native — Beat Saber `1.40.8_7379` (Scotland2)
- **[beatsaber-hook](https://github.com/QuestPackageManager/beatsaber-hook)** (`^6.4.2`)
- **[custom-types](https://github.com/QuestPackageManager/Il2CppQuestTypePatching)** (`^0.18.3`)
- **[paper2_scotland2](https://github.com/Fernthedev/paperlog)** (`^4.8.0`)
- **[BSML](https://github.com/bsq-ports/Quest-BSML)** (`^0.4.55`)
- **[SongCore](https://github.com/raineaeternal/Quest-SongCore)** (`^1.1.24`)
- **[PlaylistCore](https://github.com/Metalit/PlaylistCore)** (`^1.5.5`)
- **[MetaCore](https://github.com/Metalit/MetaCore)** (`^1.4.0`)
- **BeatLeader Quest** *(optional, recommended — when installed, official BeatLeader handles replay recording & score submission)*
- **ScoreSaber Quest** *(optional, required to submit ScoreSaber scores)*

*(All Quest dependencies are declared in `mod.json` inside `MultiLeaderboard-Quest-1.40.8.qmod` with `downloadIfMissing` links.)*
