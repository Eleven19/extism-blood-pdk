# Changelog

This file follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased]

### Added

- `Host`: input, output, errors and logging for an Extism plug-in.
- `Live`: the layer that an exported plug-in function provides.
- `input_text`, `output_text` and `fail_with`.
- `Host.Capture` and `Captured`: a host in memory, for native tests.
- `examples/greet`: a plug-in with JSON input and output.

### Fixed

- A plug-in now stops when the host cannot allocate memory. Before, it copied its data to
  offset 0 of the host's memory.
