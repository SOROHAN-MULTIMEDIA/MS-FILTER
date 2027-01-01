# MS Filter 1.0.0
![MS Filter 1.0.0](Assets/MS-Filter-1.0.0.webp)
**Free, open-source stereo and Mid/Side filter and saturation plugin.**  
Released 1 January 2027 — Sorohan Multimedia.

Designed by Mihai Sorohan, a musician and music teacher, with AI-assisted development. Built to make sound shaping intuitive and useful both in music production and in the classroom, with visual feedback for filters, frequency content, input/output levels, mid-side processing and saturation.

## Download

Get the Windows x64 VST3 binary from the [v1.0.0 release](https://github.com/SOROHAN-MULTIMEDIA/MS-FILTER/releases/tag/v1.0.0). The corresponding source archive is available alongside it. No installer is required.

## Features

- Independent high-pass and low-pass filters with adjustable resonance and 12, 24, 48 or 96 dB/oct slopes.
- Independent Stereo, Mid and Side routing.
- Clean, Tape, Tube and Transistor modes (analogue-inspired, not hardware emulations), with 4× oversampling for saturation.
- Input/output gain, automatic gain compensation and dry/wet mix.
- Live input/output spectra, draggable filter response controls, segmented stereo peak meters and click-to-reset overload indicators.
- Logarithmically linked cutoff controls for manual filter sweeps.
- Resizable interface, large illuminated knobs, editable numerical values and double-click resets.
- Five accent colours in a collapsible settings drawer, independent of sound presets.
- 21 factory presets, portable user preset save/load (.msfilterpreset), previous/next buttons and modified-preset indicator.

## Factory presets

| Category | Presets |
|---|---|
| Default | Init |
| Mixing & Mastering | Subsonic Cleanup, Tight Sub Cut, Vocal Rumble Cut, Brass Rumble Cut, Smooth Brightness |
| Mid-Side | Side Low-End Tidy, Subtle Mix Cleanup, Mid Rumble Cut, Darker Sides |
| Analog Colour | Tape Softening, Tube Warmth, Transistor Edge, Worn-Out Tape |
| Creative & Lo-Fi | Radio Focus, Old Radio, Phone, Sort of Wah (automate low pass cutoff), The Corridor, Underwater, Side Resonance |

## Installation

Extract the Windows x64 binary ZIP and copy the entire `MS Filter.vst3` bundle into `C:\Program Files\Common Files\VST3` (or your DAW's configured VST3 folder). Back up and replace any older bundle with the DAW closed, then rescan. To uninstall, remove the bundle. The source ZIP is not the installable plugin.

The VST3 binary is not code-signed. If Windows reports missing Visual C++ runtime libraries, obtain the Visual C++ Redistributable (x64) from Microsoft. Other operating systems and plugin formats are not provided in this release.

## Cutoff linking

Enable LINK CUTOFFS to move both cutoffs together by the same number of octaves, preserving their frequency ratio. The pair stops at frequency limits; disable the link to edit independently. Preset loading does not change link mode or accent colour. The link works for manual editor adjustments; record or otherwise automate both cutoff parameters to reproduce a linked sweep during DAW playback.

## Feedback

Please report bugs and suggestions using [Issues](https://github.com/SOROHAN-MULTIMEDIA/MS-FILTER/issues), including host, OS, sample rate, settings and reproduction steps. Host compatibility may vary. Parallel dry/wet processing may exhibit phase interaction, particularly with steep filters and saturation. The graph shows the linear filter response, not nonlinear saturation. Output levels depend on the source and settings; auto gain is not a limiter.

This is a spare-time project without guaranteed support or warranty.

## Building and licensing

See [BUILD.md](BUILD.md), [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and [LICENSE](LICENSE). Release licence: GNU AGPL v3; third-party components retain their own terms.

What does MS stand for? That's classified.
