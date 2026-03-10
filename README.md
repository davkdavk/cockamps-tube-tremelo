# TubeTremolo VST3

A Tube Tremolo VST3 plugin for Linux (x86_64) and Windows (x64).

## Build (Linux)

```bash
./build-linux.sh
cp -r build/**/TubeTremolo.vst3 ~/.vst3/
```

## Build (Windows)

```powershell
./build-windows.ps1
```

## Parameters

- RATE (0.1–12 Hz)
- DEPTH (0.0–1.0)
- BIAS (0.0–1.0)
- MIX (0.0–1.0)
- WAVE (Sine, Triangle, Bias-warped)
- POWER (bypass)
