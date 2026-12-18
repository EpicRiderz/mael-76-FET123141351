# Clone1176 (VST3)

C++/JUCE implementation of the compressor model fitted in your `clone1176` Python project
(`model3.simulate3` + HPF + knob tapers + stereo link, zero latency).

## Get the Windows VST3 (no tools needed)
1. Create a GitHub repo, upload this folder, push.
2. Open the **Actions** tab, run **build**, download the `Clone1176-Windows-vst3` artifact.
3. Copy `Clone1176.vst3` into `C:\Program Files\Common Files\VST3\`.

## Build locally
Needs CMake 3.22+ and a C++17 compiler (Visual Studio 2022 on Windows):

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release

JUCE 8.0.15 is fetched automatically. Output: `build/Clone1176_artefacts/Release/VST3/`.

## Layout
- `Source/Clone1176Core.h` – framework-free DSP (port of your numba kernel)
- `Source/ModelData.h` – generated from `tools/data/*.json` by `tools/gen_model_data.py`
  (4:1/8:1/12:1/20:1 use the fit4 results, ALL uses fit3)
- `tools/verify.cpp` + `tools/verify.py` – nulls the C++ core against your captured plugin output

## Verified (null vs. captured output, mean / worst)
4:1 -28.6 / -18.4 dB, 20:1 -27.9 / -21.9 dB, ALL -14.3 / -9.9 dB (identical to your Python fit logs).

## Known limits
- Static harmonic distortion (H2 about -44 dBc at 0 dBFS) is not modelled; your fit covered gain dynamics only.
- ALL mode fit is the roughest (0.8 dB RMS gain error).
- Fitted at 96 kHz; time constants scale with host rate, level behaviour matched across 44.1-96 kHz in your tests.
- Attack/Release knobs interpolate in log time between the seven fitted positions.
- JUCE is AGPLv3/commercial: fine for personal use; check its licence before distributing.
- Don't use the original manufacturer's name or branding if you share this.
