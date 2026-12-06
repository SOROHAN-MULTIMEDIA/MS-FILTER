# MS Filter

**Free, open-source stereo and Mid/Side filter and saturation plugin — v0.6 Public Beta.**

![MS Filter running in MuLab](Assets/MS-Filter-0.6.png)

Designed by Mihai Sorohan, a musician and music teacher, with AI-assisted development. Built to make sound shaping intuitive and useful in music production and education.

## Features

- Independent high-pass and low-pass filters with adjustable resonance and 12, 24, 48 or 96 dB/oct slopes.
- Independent Stereo, Mid and Side routing.
- Clean, Tape, Tube and Transistor modes (analogue-inspired, not hardware emulations).
- 4× oversampling for saturation, input/output gain and automatic gain compensation.
- Dry/wet mix, live input/output spectra, stereo peak meters and draggable filter response controls.
- Resizable interface, editable numerical values and double-click resets.

## Installation

When a Windows x64 VST3 release is available, download its binary ZIP from Releases, extract it and copy the entire `MS Filter.vst3` bundle into `C:\Program Files\Common Files\VST3`. Rescan plugins in your DAW. To uninstall, remove the bundle. No installer is required. The source ZIP is not the installable plugin.

## Beta status and feedback

Tested by the author in MuLab on Windows. Other hosts and operating systems have not been validated. Phase interaction may be audible in parallel dry/wet processing, particularly with steep filters and saturation. The graph shows linear filter response, not a nonlinear saturation response. Please report bugs and suggestions using Issues, including host, OS, sample rate, settings and reproduction steps. This is a spare-time project without guaranteed support or warranty.

## Building and licensing

See [BUILD.md](BUILD.md), [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and [LICENSE](LICENSE). Intended release licence: GNU AGPL v3, subject to confirmation of rights to all included assets and code before publication.

What does MS stand for? That's classified.
