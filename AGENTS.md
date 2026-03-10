# AGENTS.md — Cockamps Tube Tremolo VST3

---

## READ THIS FIRST

Read this entire file before touching any code. After every change rebuild and reinstall:
```bash
rm -rf build && ./build-linux.sh && cp -r build/**/TubeTremolo.vst3 ~/.vst3/
```
Do not ask for confirmation on routine tasks. Only pause for irreversible changes
(plugin IDs, parameter tree restructure, deleting state serialisation).

---

## What this plugin is

A standalone VST3 tube tremolo plugin for Linux (x86_64) and Windows (x64).
No macOS. No AU. No AAX.

**Signal chain:**
```
Guitar In → Mix Blend → Tube Tremolo Stage → Output
```

- The tremolo stage always runs unless the master POWER switch is off
- Mix blends the dry and wet signal before the tremolo processing
- The master POWER switch bypasses the entire plugin — clean dry signal passes through

**Framework**: JUCE 7.0.9. Do not upgrade without instruction.
**Build**: CMake 3.22+ via `build-linux.sh`. Never use Projucer.

---

## Plugin Identity — NEVER CHANGE THESE

- **Plugin name**: TubeTremolo
- **PLUGIN_MANUFACTURER_CODE**: Ystu
- **PLUGIN_CODE**: Ttvs
- **Manufacturer**: Cockamps Audio

---

## Directory map

```
TubeTremoloVST/
├── AGENTS.md
├── CMakeLists.txt
├── README.md
├── build-linux.sh
├── build-windows.ps1
├── .github/workflows/build.yml
└── Source/
    ├── TremEngine.h / .cpp      ← Tube tremolo DSP engine
    ├── PluginProcessor.h / .cpp ← owns engine + all parameters
    ├── PluginEditor.h / .cpp    ← UI + power switch + LED + knobs + wave selector
    └── TubeTremoloBG.png        ← background image 1408x768
```

---

## Parameters — complete list

Read all parameters using:
```cpp
apvts.getRawParameterValue("paramID")->load()
```
Never use `getParameter()->getValue()` on the audio thread.

| APVTS ID    | Label     | Range      | Default | Notes                          |
|-------------|-----------|------------|---------|--------------------------------|
| `rate`      | RATE      | 0.1–12 Hz  | 4.0     | LFO speed                      |
| `depth`     | DEPTH     | 0.0–1.0    | 0.70    | Modulation intensity           |
| `bias`      | BIAS      | 0.0–1.0    | 0.30    | Tube asymmetry / waveform warp |
| `mix`       | MIX       | 0.0–1.0    | 0.80    | Dry/wet blend                  |
| `waveform`  | WAVE      | 0=Sine, 1=Triangle, 2=Bias-warped | 0 | Selector |
| `bypass`    | POWER     | bool       | false   | Master power switch            |

---

## processBlock() — exact flow

```cpp
void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // Master bypass — pass dry signal untouched
    if (apvts.getRawParameterValue("bypass")->load() > 0.5f)
        return;

    updateEngineParams();
    tremEngine.process(buffer);
}
```

---

## updateEngineParams() — exact flow

```cpp
void updateEngineParams()
{
    tremEngine.rate     = apvts.getRawParameterValue("rate")->load();
    tremEngine.depth    = apvts.getRawParameterValue("depth")->load();
    tremEngine.bias     = apvts.getRawParameterValue("bias")->load();
    tremEngine.mix      = apvts.getRawParameterValue("mix")->load();
    tremEngine.waveform = (int)(apvts.getRawParameterValue("waveform")->load() + 0.5f);
}
```

---

## DSP: TremEngine

### Public fields
```cpp
float rate     = 4.0f;    // Hz
float depth    = 0.70f;
float bias     = 0.30f;
float mix      = 0.80f;
int   waveform = 0;       // 0=Sine, 1=Triangle, 2=Bias-warped
```

### Private fields
```cpp
double sampleRate  = 48000.0;
int    numChannels = 2;
double lfoPhase    = 0.0;  // MUST be double, never float
```

### process() behaviour per sample

1. Advance LFO phase:
```cpp
lfoPhase += rate / sampleRate;
if (lfoPhase >= 1.0) lfoPhase -= 1.0;
```

2. Compute raw LFO value based on waveform:
```cpp
float lfo = 0.0f;

if (waveform == 0) // Sine
{
    lfo = 0.5f + 0.5f * std::sin((float)(lfoPhase * juce::MathConstants<double>::twoPi));
}
else if (waveform == 1) // Triangle
{
    lfo = (float)(lfoPhase < 0.5 ? lfoPhase * 2.0 : 2.0 - lfoPhase * 2.0);
}
else // Bias-warped sine (waveform == 2)
{
    float raw = 0.5f + 0.5f * std::sin((float)(lfoPhase * juce::MathConstants<double>::twoPi));
    // Tube asymmetry: bias warps the LFO asymmetrically
    float biasShift = bias * 0.4f;
    lfo = juce::jlimit(0.0f, 1.0f, raw + biasShift * (raw - 0.5f) * 2.0f);
}
```

3. Apply bias to sine and triangle waveforms too (subtle asymmetry):
```cpp
if (waveform != 2)
{
    float biasShift = bias * 0.25f;
    lfo = juce::jlimit(0.0f, 1.0f, lfo + biasShift * (lfo - 0.5f));
}
```

4. Compute gain:
```cpp
float gain = 1.0f - (depth * (1.0f - lfo));
```

5. Apply per channel:
```cpp
for (int ch = 0; ch < numChannels; ++ch)
{
    float dry = buffer.getSample(ch, i);
    float wet = dry * gain;
    buffer.setSample(ch, i, dry * (1.0f - mix) + wet * mix);
}
```

LFO phase must be `double` — never change to float.

---

## UI

### Window
Fixed size: **1408 x 768 px**. Background is `TubeTremoloBG.png` as JUCE binary resource,
drawn filling the entire window in `paint()`. Nothing else drawn as background.

### Knob layout
Knob size: 90x90. Labels white, font Courier New bold 9pt, positioned below each knob.
Knob arc colour: `#E8B85A`. Knob body: semi-transparent dark.
Rotary parameters:
```cpp
slider.setRotaryParameters(
    juce::MathConstants<float>::pi * 1.25f,   // 7 o'clock at minimum
    juce::MathConstants<float>::pi * 2.75f,   // 5 o'clock at maximum
    true
);
```

**Knob row (y=400, centered in panel):**
Rate x=400, Depth x=550, Bias x=700, Mix x=850

### Waveform selector
Three buttons in a row at y=520, centered in panel:
- SINE x=450, width=120, height=36
- TRIANGLE x=600, width=120, height=36
- WARPED x=750, width=120, height=36

Style: dark background, gold border `#E8B85A` when selected, white text.
Only one active at a time — radio button behaviour.
Attach to the `waveform` parameter.

### Power switch (bottom right of background image)
An invisible `juce::ToggleButton` sits over the power switch graphic at
**x=1310, y=685, width=50, height=60**. No visual of its own — fully transparent.
Attached to the `bypass` parameter.

On click, calls `repaint()` immediately so the LED and switch lever update.

In `paint()`, draw the power state on top of the background image:

```cpp
bool isPowered = apvts.getRawParameterValue("bypass")->load() < 0.5f;

// LED globe
if (isPowered)
{
    g.setColour(juce::Colour(0xFFFFAA00).withAlpha(0.85f));
    g.fillEllipse(1238, 690, 28, 28);
    g.setColour(juce::Colour(0xFFFFAA00).withAlpha(0.25f));
    g.fillEllipse(1228, 680, 48, 48);
}
else
{
    g.setColour(juce::Colour(0xFF332200).withAlpha(0.85f));
    g.fillEllipse(1238, 690, 28, 28);
}

// Switch lever
const float switchX = 1335.0f;
const float switchY = isPowered ? 715.0f : 695.0f;
g.setColour(juce::Colour(0xFF888888));
g.fillRoundedRectangle(switchX - 6, switchY - 14, 12, 28, 4.0f);
g.setColour(juce::Colour(0xFF444444));
g.drawRoundedRectangle(switchX - 6, switchY - 14, 12, 28, 4.0f, 1.5f);
```

---

## CMakeLists.txt requirements

```cmake
cmake_minimum_required(VERSION 3.22)
project(TubeTremolo VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)

# JUCE path
if(NOT DEFINED JUCE_PATH)
    set(JUCE_PATH "${CMAKE_SOURCE_DIR}/../JUCE")
endif()
add_subdirectory(${JUCE_PATH} JUCE EXCLUDE_FROM_ALL)

juce_add_plugin(TubeTremolo
    PLUGIN_MANUFACTURER_CODE Ystu
    PLUGIN_CODE             Ttvs
    FORMATS                 VST3
    PRODUCT_NAME            "TubeTremolo"
    COMPANY_NAME            "Cockamps Audio"
    IS_SYNTH                FALSE
    NEEDS_MIDI_INPUT        FALSE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

juce_add_binary_data(TubeTremoloData
    SOURCES Source/TubeTremoloBG.png
)

target_sources(TubeTremolo PRIVATE
    Source/TremEngine.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_definitions(TubeTremolo PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

if(UNIX AND NOT APPLE)
    target_compile_options(TubeTremolo PRIVATE -fvisibility=hidden)
endif()

if(WIN32)
    target_compile_definitions(TubeTremolo PUBLIC NOMINMAX)
endif()

target_link_libraries(TubeTremolo PRIVATE
    TubeTremoloData
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
```

---

## Build

```bash
# Clean build
rm -rf build
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DJUCE_PATH=$(realpath ../JUCE)
cmake --build build --parallel $(nproc)

# Install to Reaper
cp -r build/**/TubeTremolo.vst3 ~/.vst3/
```

---

## build-linux.sh

```bash
#!/bin/bash
set -e
JUCE_PATH=$(realpath ../JUCE)
if [ ! -d "$JUCE_PATH" ]; then
    echo "ERROR: JUCE not found at $JUCE_PATH"
    echo "Run: git clone --branch 7.0.9 --depth 1 https://github.com/juce-framework/JUCE.git ../JUCE"
    exit 1
fi
rm -rf build
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DJUCE_PATH="$JUCE_PATH"
cmake --build build --parallel $(nproc)
echo "Build complete."
```

---

## GitHub Actions — .github/workflows/build.yml

Build on push to main and on version tags (v*).
Release artifacts on tags.

```yaml
name: Build

on:
  push:
    branches: [ main, master ]
    tags: [ 'v*' ]
  pull_request:
    branches: [ main, master ]

jobs:
  build-linux:
    runs-on: ubuntu-22.04
    steps:
      - uses: actions/checkout@v3
      - name: Install dependencies
        run: |
          sudo apt-get update
          sudo apt-get install -y build-essential cmake ninja-build pkg-config \
            libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxext-dev \
            libfreetype6-dev libasound2-dev libfontconfig1-dev libgl1-mesa-dev
      - name: Clone JUCE
        run: git clone --branch 7.0.9 --depth 1 https://github.com/juce-framework/JUCE.git ../JUCE
      - name: Build
        run: |
          cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DJUCE_PATH=$(realpath ../JUCE)
          cmake --build build --parallel
      - name: Upload artifact
        uses: actions/upload-artifact@v3
        with:
          name: TubeTremolo-Linux-VST3
          path: build/**/*.vst3

  build-windows:
    runs-on: windows-2022
    steps:
      - uses: actions/checkout@v3
      - name: Clone JUCE
        run: git clone --branch 7.0.9 --depth 1 https://github.com/juce-framework/JUCE.git ..\JUCE
      - name: Build
        run: |
          cmake -B build -G "Visual Studio 17 2022" -A x64 -DJUCE_PATH="..\JUCE"
          cmake --build build --config Release --parallel
      - name: Upload artifact
        uses: actions/upload-artifact@v3
        with:
          name: TubeTremolo-Windows-VST3
          path: build/**/*.vst3

  release:
    if: startsWith(github.ref, 'refs/tags/v')
    needs: [build-linux, build-windows]
    runs-on: ubuntu-22.04
    steps:
      - uses: actions/download-artifact@v3
        with:
          name: TubeTremolo-Linux-VST3
          path: artifacts/linux
      - uses: actions/download-artifact@v3
        with:
          name: TubeTremolo-Windows-VST3
          path: artifacts/windows
      - name: Create Release
        uses: softprops/action-gh-release@v1
        with:
          files: |
            artifacts/linux/**/*.vst3
            artifacts/windows/**/*.vst3
        env:
          GITHUB_TOKEN: ${{ secrets.GITHUB_TOKEN }}
```

---

## Hard rules — never break these

| Rule | Consequence |
|---|---|
| Keep `-fvisibility=hidden` in Linux CMake block | Symbol collisions crash Reaper |
| Keep `NOMINMAX` in Windows CMake block | Breaks std::min/max on MSVC |
| Keep `FORMATS VST3` only | AU breaks Linux/Windows build |
| Never change `PLUGIN_CODE Ttvs` or `PLUGIN_MANUFACTURER_CODE Ystu` | Breaks all existing Reaper sessions |
| LFO phase must be `double` | Float phase drift becomes audible pitch error over time |
| Never use std::cout or printf | Use DBG() only |
| getRawParameterValue()->load() only on audio thread | |
| processBlockBypassed must pass audio through untouched | |

---

## Glossary

| Term | Meaning |
|---|---|
| Rate | LFO speed in Hz — how fast the volume pulses |
| Depth | How deep the volume cuts — 0=no effect, 1=full cut to silence |
| Bias | Tube asymmetry — warps the LFO waveform unevenly, like a real tube circuit |
| Mix | Dry/wet blend — 0=fully dry, 1=fully processed |
| Sine | Smooth round tremolo wave |
| Triangle | Linear ramp up/down — slightly harder edge |
| Bias-warped | Sine distorted by the bias parameter — most vintage/authentic |
| bypass | Master power switch — true = plugin fully bypassed |
