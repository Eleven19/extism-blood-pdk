# Changelog

This file follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased]

## [0.1.0] - 2026-12-30

The first release. It is for Blood 0.0.27.

### Added

- `Host`: input, output, errors and logging for an Extism plug-in.
- `Live`: the layer that an exported plug-in function provides.
- `input_text`, `output_text` and `fail_with`.
- `Host.Capture` and `Captured`: a host in memory, for native tests.
- `examples/greet`: a plug-in with JSON input and output.

### Fixed

- A plug-in now stops when the host cannot allocate memory. Before, it copied its data to
  offset 0 of the host's memory.

[Unreleased]: https://github.com/Eleven19/extism-blood-pdk/compare/v0.1.0...HEAD
[0.1.0]: https://github.com/Eleven19/extism-blood-pdk/releases/tag/v0.1.0
