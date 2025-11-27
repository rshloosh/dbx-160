# DBX-160 Compressor Plugin

This is a JUCE-based audio plugin that emulates the classic DBX-160 compressor/limiter hardware unit.

## Features

- Faithful emulation of the DBX-160 compressor circuit
- 64-bit audio processing for pristine sound quality
- VU meter displaying gain reduction
- Threshold, Compression, and Output Gain controls
- Above/Below threshold indicators
- Mix control for parallel compression

## Supported Formats

- VST3
- Audio Unit (AU)

## Building the Plugin

1. This project requires JUCE framework.
2. Open the `dBX-160.jucer` file in Projucer.
3. Configure your preferred exporter (Xcode, Visual Studio, etc.)
4. Generate the project files.
5. Build in your IDE.

## How to Use

- **Threshold:** Controls the level at which compression starts (10mV - 300mV).
- **Compression:** Controls the compression ratio (1:1 to 20:1).
- **Output Gain:** Adjusts the output level after compression (-20dB to +20dB).
- **Mix:** Blends between the unprocessed and compressed signal (0-100%).

The VU meter shows the amount of gain reduction being applied. The yellow LED lights when the signal is below threshold, and the red LED lights when compression is being applied.

## Technical Details

The DBX-160 uses a VCA-based compression circuit with a feedforward design. This emulation implements the classic "Over Easy" style compression curve with asymmetrical attack and release times for a musical response.

## License

This project is available under the terms of the GPL v3 license.

## Credits

Created with JUCE framework. 