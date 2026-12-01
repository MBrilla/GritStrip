# GritStrip

**GritStrip** is a modular all-rounder analog channel strip built with **JUCE 8 (C++20)** and a procedural **Native Direct2D Grunge UI**. It ships as a **64-bit VST3 plugin** and a **Standalone Windows application**, designed for vocals, drums, guitars, synths, and mix buses.

## Download (Windows 64-bit)

**[Download Latest Release (v1.0.0)](https://github.com/MBrilla/GritStrip/releases/latest)**

- **`GritStrip-1.0.0-Setup.exe`** — One-click Windows installer (installs VST3 + Standalone + Start Menu shortcut + Windows Uninstaller).
- **`GritStrip-1.0.0-Windows-x64.zip`** — Portable archive with `GritStrip.vst3` and `GritStrip.exe` if you prefer manual installation.

---

## Signal Flow

```
Input Gain ─► [ Reorderable Core Modules ] ─► Brickwall Limiter ─► Output Gain ─► Global Dry/Wet Mix
                 • EQ > GRIT > COMP
                 • EQ > COMP > GRIT
                 • COMP > EQ > GRIT
```

---

## Installation (Windows 64-bit)

### Option 1: One-Click Installer (Recommended)
1. Double-click **`dist\GritStrip-1.0.0-Setup.exe`** and approve the Windows UAC prompt.
2. It automatically installs:
   - **VST3 Plugin**: `C:\Program Files\Common Files\VST3\GritStrip.vst3`
   - **Standalone App**: `C:\Program Files\GritAudio\GritStrip\GritStrip.exe`
   - **Start Menu shortcut** + **Windows Uninstall entry** (uninstallable from Windows *Settings → Apps*).

### Option 2: PowerShell Quick Install (From Repo)
```powershell
.\install.ps1
```

### Loading in Your DAW
- **FL Studio**:
  1. Go to **Options → Manage plugins**.
  2. Confirm `C:\Program Files\Common Files\VST3\` is scanned as **VST3**, check **Verify plugins**, and click **Find installed plugins**.
  3. Open the **Mixer (`F9`)** → select a track → click an **FX Slot** → **More plugins...** → **GritStrip**. *(GritStrip is an Effect, so it loads on Mixer tracks, not in the Channel Rack.)*
- **Ableton Live**: *Preferences → Plug-Ins → Use VST3 Plug-In System Folders = ON* → **Rescan** → load from `Plug-Ins → VST3 → GritAudio → GritStrip`.
- **Reaper**: *Preferences → Plug-ins → VST → Re-scan* → add `VST3: GritStrip (GritAudio)` to a track's FX chain.

---

## How to Use GritStrip

### Top Control Bar
- **Signal Order Dropdown**: Flip the order of the three main stages on the fly:
  - `EQ > GRIT > COMP` *(Default)* — Cleanly sculpt tone before driving the saturator and gluing with compression.
  - `EQ > COMP > GRIT` — Lock dynamics first, then push into saturation for gritty drum/vocal bus punch.
  - `COMP > EQ > GRIT` — Tame peaks early before boosting EQ into saturation.
- **Factory Presets**:
  - `INIT STRIP` — Neutral starting point with subtle tape warmth.
  - `GRUNGE VOCAL` — Tight low-cut, 3.1 kHz presence boost, asymmetric `TUBE` grit, and fast vocal compression.
  - `DRUM SMASH` — `EQ > COMP > GRIT` punchy parallel smash (80% wet).
  - `WARM BUS` — Gentle low/air lift, subtle `TAPE` glue, slow-attack 2.2:1 bus compression.
  - `LO-FI DIRT` — Band-limited midrange crunch with heavy `FUZZ` drive.
- **A / B Comparison & `COPY`**:
  - Click **A** or **B** to toggle between two independent plugin states.
  - Click **COPY** to copy the active slot's settings into the other slot before tweaking.

### Live Metering Strip (60 fps Lock-Free)
- **IN / OUT LED Meters**: Segmented stereo peak meters (green → amber → red clip).
- **SPEC // FFT**: Real-time 2048-point Hann-windowed CRT spectrum analyzer (25 Hz – 20 kHz).
- **GR Meter**: Scrolling gain-reduction history trace + live `-dB` readout from the compressor.

### Modules

#### `01 // 4-BAND EQ`
Zero-allocation stereo biquad EQ with per-section `ON / BYP` switch:
- **LOW**: Low Shelf (`30–300 Hz`, `±15 dB`)
- **LM (Low-Mid)**: Parametric Bell (`150–1800 Hz`, `±15 dB`, `Q 0.4–5.0`)
- **HM (High-Mid)**: Parametric Bell (`800–7000 Hz`, `±15 dB`, `Q 0.4–5.0`)
- **HI**: High Shelf (`3–16 kHz`, `±15 dB`)

#### `02 // GRIT SAT` (2x Oversampled)
2x polyphase IIR oversampling prevents aliasing even at extreme drive settings (latency is automatically reported to the DAW for PDC):
- **Mode**:
  - `TAPE` — Smooth `tanh` soft-clipping.
  - `TUBE` — Asymmetric even-harmonic warmth.
  - `FUZZ` — Harder grunge diode-style crunch.
- **DRIVE** (`0–24 dB`) — Input drive with automatic output level compensation.
- **TONE** (`-1.0` to `+1.0`) — Post-saturation tilt filter (dark/warm to bright/cutting).
- **MIX** (`0–100%`) — Parallel saturation blend.

#### `03 // COMP`
Stereo-linked soft-knee (4 dB knee) feed-forward compressor:
- **THRESH** (`-48` to `0 dB`), **RATIO** (`1:1` to `20:1`)
- **ATTACK** (`0.5–100 ms`), **RELEASE** (`10–1000 ms`)
- **MAKEUP** (`0–24 dB`)

#### `04 // LIMIT + IO`
- **IN GAIN** (`±24 dB`) — Trim input level before the strip.
- **CEILING** (`-12.0` to `-0.1 dB`) — Brickwall output limiter ceiling (toggleable via `ON / BYP`).
- **DRY/WET** (`0–100%`) — Global parallel mix across the entire channel strip.
- **OUT GAIN** (`±24 dB`) — Final output trim.

> **Tip:** Double-click any knob to reset it to its default value.

---

## Project Structure

```text
vstproject/
├── CMakeLists.txt                  # JUCE 8.0.9 FetchContent + VST3/Standalone targets
├── build.ps1                       # One-command Release build script
├── install.ps1                     # Quick local VST3 installer script
├── installer/
│   ├── build-installer.ps1         # Compiles dist/GritStrip-1.0.0-Setup.exe (native x64)
│   ├── bootstrapper.cpp            # Native Win32 UAC installer bootstrapper
│   ├── setup-payload.ps1           # Embedded installer & Windows uninstaller logic
│   └── GritStrip.iss               # Optional Inno Setup 6 script
└── Source/
    ├── PluginProcessor.h/.cpp      # APVTS, presets, A/B state, audio callback, PDC
    ├── PluginEditor.h/.cpp         # 1000×580 Grunge rack layout & 60 fps timer
    ├── dsp/
    │   ├── ChannelStripDSP.h       # 4-band EQ, 2x OS Saturator, Compressor, Limiter
    │   └── MeterFifo.h             # Lock-free FFT ring buffer & atomic meter values
    └── ui/
        ├── GrungeLookAndFeel.h     # Procedural steel/rust/tape Direct2D LookAndFeel
        └── MeterComponents.h       # CRT FFT spectrum, GR curve, stereo LED meters
```

---

## Building from Source (Windows)

### Prerequisites
- **CMake 3.22+** (`winget install --id Kitware.CMake --exact`)
- **Visual Studio 2022 Build Tools** with C++ Desktop workload (`winget install --id Microsoft.VisualStudio.2022.BuildTools --exact --override "--wait --passive --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"`)
- **Git** (used by CMake `FetchContent` to pull JUCE 8.0.9)

### Compile & Package Installer
```powershell
# 1. Build Release VST3 + Standalone
.\build.ps1

# 2. Build distributable Windows installer (dist\GritStrip-1.0.0-Setup.exe)
.\installer\build-installer.ps1
```
