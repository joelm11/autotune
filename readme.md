# Autotune

A straightforward autotune implementation using a phase vocoder + resampler for pitch shifting, and YIN for pitch detection.

## June DAW Plugin

This project also builds the June plugin, which is a simple plugin wrapper for the implemented algorithms.

![plugin_v0.1_sc](resources/plugin_v0.1.png)

### Places I've allowed agentic work

This work is my own, and as with all personal projects primarily for learning purposes. I have allowed some tool use for cleanup and test coverage.

- Processor tests
- Pitch correct tests
- Phase vocoder phase locking algorithm implementation (`src/vocoder/`)
