# TOTF2 AI Mod

A native C++ mod for **Thrill of the Fight 2** on Meta Quest that gives you full control over AI difficulty with an in-game tablet UI.

## Features

### 17 Adjustable Settings
Change AI behavior in real-time using +/- buttons on the in-game tablet:

| Setting | Description | Range |
|---------|-------------|-------|
| Aggression | How aggressive the AI fights | 0 - 1 |
| Attack Cooldown | Seconds between attacks | 0.5 - 10 |
| Punch Speed | How fast punches are thrown | 0.1 - 2.0 |
| Counter Chance | Chance to counter-punch | 0 - 1.5 |
| Dodge Delay | Reaction time for dodges | 0 - 10 |
| Guard Time | How long AI holds guard | 0.01 - 5 |
| Defend Cooldown | Defense recovery speed | 0.1 - 3 |
| Roll Speed | Roll dodge speed | 0.1 - 2 |
| Lean Speed | Lean dodge speed | 0.1 - 2 |
| Head Stun | Head hit stun duration | 0.1 - 5 |
| Body Stun | Body hit stun duration | 0.1 - 5 |
| Damage Rate | Damage accumulation speed | 0.1 - 10 |
| Recovery | AI recovery speed | 0.1 - 10 |
| KO Threshold | Damage needed for knockdown | 5 - 200 |
| Stun Duration | How long stuns last | 0.1 - 10 |
| Punch Force | Physical impact of AI punches | 0.1 - 5 |
| Time Scale | Game speed (slow-mo to fast) | 0.1 - 2.0 |

### 14 Presets
One-tap preset buttons for instant difficulty changes:

- **Punching Bag** - AI barely moves, perfect for warmup
- **Easy** - Slow, forgiving AI
- **Medium** - Balanced difficulty
- **Hard** - Fast and aggressive
- **One Punch** - Any hit stuns the AI for ages
- **Drunk** - Slow reactions, wobbly, half-speed time
- **Slippery** - Dodges everything at 2x speed
- **Boss Fight** - Insanely fast, barely takes damage
- **Slow Mo** - 0.3x game speed
- **Brawler** - Max aggression, zero defense, just throws hands
- **Counter Pro** - Patient AI that counters everything
- **Glass Cannon** - Hits hard but drops in 1-2 punches
- **Superhuman** - Everything maxed
- **Bullet Time** - Hard AI at 0.4x speed

## Requirements

- **Meta Quest 2/3/Pro** with Developer Mode enabled
- **Linux** (tested on Arch Linux)
- **Android NDK** (`yay -S android-ndk` on Arch)
- **Android SDK Build Tools** (`yay -S android-sdk-build-tools` on Arch)
- **ADB** (`yay -S android-tools` on Arch)
- **Python 3** (for APK repacking)
- **Thrill of the Fight 2** installed on your Quest

## Quick Start

### 1. Pull the game files from your Quest
```bash
# Get the APK
adb shell pm path com.HalfbrickStudios.TheThrilloftheFight2
adb pull <path from above> base.apk

# Get the OBB
adb pull /sdcard/Android/obb/com.HalfbrickStudios.TheThrilloftheFight2/*.obb .
```

### 2. Place files in this directory
```
totf2-mod/
  base.apk          <- original APK from Quest
  main.*.obb         <- OBB file from Quest
  libmain_wrapper.cpp
  build.sh
```

### 3. Build and deploy
```bash
./build.sh deploy
```

This will:
- Compile the mod for ARM64
- Inject it into the APK
- Sign with a debug keystore
- Install on your Quest
- Push the OBB file

### 4. Play
- Launch the game on your Quest
- Open the tablet (main menu page)
- Use the +/- buttons to adjust AI settings
- Tap preset buttons to instantly change difficulty
- Changes apply to ALL difficulty tiers in real-time

## Manual Build

```bash
# Compile only
./build.sh build

# Install pre-built APK
./build.sh install
```

## How It Works

The mod replaces `libmain.so` in the APK with a custom native library that:

1. **Loads normally** - Forwards Unity's JNI initialization so the game starts as usual
2. **Hooks into the game** - Swaps the method pointer on `OVRManager.LateUpdate` to run mod code on the Unity main thread every frame
3. **Patches AI configs** - Finds all 5 `AIDifficultyConfig` objects via `GameManager -> GameConfig -> AIDifficultyConfigs[]` and modifies their `ArchetypeConfig`, `StunConfig`, and `ImpulseMultiplier` fields
4. **Creates tablet UI** - Clones existing game buttons and text objects onto the MainMenu canvas for the in-game interface
5. **Detects input** - Reads `<isPointerDown>k__BackingField` on cloned Button components to detect tablet stylus taps

## Troubleshooting

**Game stuck on loading screen:** The OBB file is missing or has wrong permissions. Re-push it:
```bash
adb shell rm -rf /sdcard/Android/obb/com.HalfbrickStudios.TheThrilloftheFight2
adb shell mkdir -p /sdcard/Android/obb/com.HalfbrickStudios.TheThrilloftheFight2
adb push main.*.obb /sdcard/Android/obb/com.HalfbrickStudios.TheThrilloftheFight2/
```

**Game crashes on start:** The APK or OBB version might be mismatched. Pull fresh copies from the Quest.

**Mod menu not visible:** Wait 25 seconds after launch for the mod to initialize. Check the MainMenu page of the tablet.

**Calibration lost:** Reinstalling the APK with `adb install -r` preserves data. Only a full uninstall + reinstall wipes calibration.

## Disclaimer

This is an unofficial fan project. It is **not affiliated with, endorsed by, or connected to Halfbrick Studios** or the makers of *Thrill of the Fight 2*. All trademarks, artwork, and game content belong to their respective owners.

This repository contains **only original source code**. It does not include, redistribute, or decompile any part of the game — no APK, no OBB, no game assets, no reverse-engineered code. The mod is built and injected by the end user onto their own legally purchased copy of the game, on their own device, for their own personal offline use.

Do not use this mod in multiplayer, online matchmaking, or anything that interacts with Halfbrick's servers. It is intended for **singleplayer sparring only**.

Use at your own risk. Modding can crash the game, wipe calibration, or require a reinstall.
