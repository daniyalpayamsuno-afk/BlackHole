# D.A PRODUCTION — BLACK HOLE · Null Field

This source project builds a Windows x64 VST3 and a universal macOS Audio Unit effect. Open the repository at the level containing CMakeLists.txt and .github. Commit the extracted contents, including the hidden .github directory. A push starts both builds. A manual run is also available under Actions → Build BLACK HOLE → Run workflow.

## Build outputs

Download Black-Hole-Windows-x64-VST3 or Black-Hole-macOS-Universal-AU from a successful run. Extract the inner ZIP and keep the bundle intact. Typical destinations are C:/Program Files/Common Files/VST3 and ~/Library/Audio/Plug-Ins/Components. Rescan in the DAW. macOS CI uses an ad-hoc signature. Developer ID signing and notarization are separate release steps.

Each job also captures the actual JUCE editor at default and extreme settings in 640, 960 and 2304 pixel widths. Native-editor-Windows and Native-editor-macOS allow direct comparison after a successful run. The two PNGs under design are artboards, rendered locally from the component assets. DAWs may draw their own host toolbar above the editor.

## Artwork

Assets contains the textures loaded into the plugin via JUCE BinaryData. The 3168 × 1980 housing, brushed metal caps, title wordmarks, eight legends and button state images are drawn from original procedural sources. No design compiler or external texture folder is needed to run the plugin. design/layers holds editable component exports. Independent of the underlying material, Editor.cpp draws the pointers, illuminated arcs, navigation icons, number readouts, switch thumb and live field at the host display scale. The reference shows all controls at maximum, including bypass. The plugin opens at the musical defaults with bypass off.

To rebuild the art: install Python, Pillow and NumPy, run design/render_materials.py followed by design/assemble.py. Windows Segoe UI Light was used for the shipped lettering. A different available font will change regenerated lettering. Artwork in the build is the checked-in version.

## Audio

Engine.h implements a streaming 2048-point phase vocoder with a 512-sample hop, peak-region phase locking, frequency-weighted diffusion and a resonant spectral boundary. A four-line Householder feedback network adds a damped tail. Freeze retains frame magnitudes and instantaneous frequencies. Each channel has its own buffers. Dry, wet and host bypass share a fixed 2048-sample latency. Gravity, Pull, Event Horizon, Mass, Time, Motion and Mix are continuous host parameters. Freeze and Bypass are switches. The preset menu includes 50 factory settings. The disk button writes one replaceable user snapshot. Reload it using Recall saved settings. Host session recall uses the APVTS state. A captured audio frame is transient and is not serialised.

## Local build

Install a C++17 toolchain and CMake 3.22 or later. The first configure downloads the JUCE 9.0.6 tag. For an offline checkout, provide -DFETCHCONTENT_SOURCE_DIR_JUCE=/absolute/path/to/JUCE.

Windows: configure with cmake -S . -B build -G "Visual Studio 17 2022" -A x64 and build with cmake --build build --config Release.
macOS: configure with cmake -S . -B build -G Xcode '-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64' -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 and build with cmake --build build --config Release.
Run ctest --test-dir build -C Release --output-on-failure. A framework-free engine test build is available with -DBLACK_HOLE_DSP_ONLY=ON.

## Verification status at packaging

Artwork generation and decoding, reference dimensions, referenced asset names, preset count, archive contents and checksums were checked locally. Neither native plugin was compiled in the authoring environment. CI tests check latency, zero-Gravity neutrality, freeze/feedback finite output at five rates, an octave-down pitch estimate, presence of the Windows x64 executable, macOS architectures and auval. These are configured checks, pending their first successful run. Audio listening, measured CPU cost and comparison in the target DAW remain pending. The middle field is a parameter-driven visualisation with wet-signal level telemetry.

