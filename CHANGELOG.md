# Changelog

This file follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased]

## [0.4.0] - 2027-01-01

This release moves to Blood 0.0.30, adds opt-in WASI Preview 1 polyfill layers for clock, random
bytes, environment variables and preopened-directory files, and improves the documentation site with
`llms.txt`, inline SVG diagrams and a theme switcher. A plug-in for 0.3.1 builds without changes.

### Added

- Opt-in WASI Preview 1 polyfill layers (`Wasi`, `WasiClock`, `WasiRandom`, `WasiEnv`, `WasiFs`,
  `WasiFs.Wasi` and `WasiFs.Memory`) over `wasi.c`, plus `examples/wasi` and WASI documentation in
  `docs/build.md`. Plug-ins that do not provide `Wasi` keep zero WASI imports.
- `llms.txt`, `llms-full.txt` and per-page Markdown files (`<slug>.md`) on the documentation site,
  so AI agents can read the guides and API reference as plain Markdown.
- Inline SVG diagrams across the documentation guides, styled for light and dark mode.
- A light, dark and system theme switcher in the header of the documentation site.

### Changed

- The package is pinned to Blood 0.0.30.

## [0.3.1] - 2026-12-31

This release moves to Blood 0.0.28, reduces allocations and copies, adds Windows x86-64 CI and
guides, and aligns the native test stand-ins with the Extism host. A plug-in for 0.3.0 builds
without changes.

### Added

- A guide that tells you how to run a plug-in in a browser, with Extism's JavaScript SDK. CI runs its
  code in the SDK.
- Windows x86-64: CI runs all checks there, and the guides tell you how to build on Windows.

### Changed

- The package is pinned to Blood 0.0.28.
- Fewer allocations and copies across host, config, variable, HTTP and block calls, and fewer empty
  calls into the Extism kernel.
- `Host.Capture` accepts bytes as well as text and skips empty log messages, and `Config.Fixed`
  ignores an empty key, to match the Extism host.

## [0.3.0] - 2026-12-30

This release adds helpers for bytes, JSON and text, and a documentation site. It is for Blood 0.0.27.
A plug-in for 0.2.0 builds without changes.

### Added

- `run_bytes`: run a plug-in function that takes and returns bytes.
- `Vars.get_json` and `Vars.set_json`: keep a value as JSON between calls.
- `HttpRequest.post_json` and `HttpResponse.json`: send and read JSON.
- `store_text` and `take_text`: pass text to host functions of your own.
- A documentation site, with guides, an API reference and plug-ins that run in the browser.

### Fixed

- `Config.get`, `Vars.get` and `take_block` return `.None` for a missing value in Extism's JavaScript
  SDK. Before, the first call could return one byte.
- The README shows the `ffi` line that `package.blood` must have. Without it, a plug-in did not
  build. The README also calls its example with the correct input.
- The README no longer tells you that Apple's `clang` has no `wasm32` target. New versions have it.

## [0.2.0] - 2026-12-30

This release adds config, variables, HTTP and host functions of your own. It is for Blood 0.0.27.
A plug-in for 0.1.0 builds without changes.

### Added

- `run_text` and `run_json`: run a plug-in function that takes and returns text or JSON, and
  report its failure to the host.
- `Config`: the settings that the host gives to a plug-in, with `Config.Fixed` for native tests.
- `Vars`: data that a plug-in keeps between calls, with `Vars.Memory` for native tests.
- `examples/count`: a plug-in that counts its calls.
- `Http`: HTTP requests that the host sends for a plug-in, with `Http.Fake` for native tests.
- `examples/relay`: a plug-in that sends its input to a server.
- `store_block`, `take_block` and `free_block`: pass text and bytes to host functions of your own.
- `examples/loud`: a plug-in that calls a function of its host.

### Changed

- A log message below the host's log level is not sent. A plug-in that logs now imports
  `get_log_level` from the host.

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

[Unreleased]: https://github.com/Eleven19/extism-blood-pdk/compare/v0.4.0...HEAD
[0.4.0]: https://github.com/Eleven19/extism-blood-pdk/compare/v0.3.1...v0.4.0
[0.3.1]: https://github.com/Eleven19/extism-blood-pdk/compare/v0.3.0...v0.3.1
[0.3.0]: https://github.com/Eleven19/extism-blood-pdk/compare/v0.2.0...v0.3.0
[0.2.0]: https://github.com/Eleven19/extism-blood-pdk/compare/v0.1.0...v0.2.0
[0.1.0]: https://github.com/Eleven19/extism-blood-pdk/releases/tag/v0.1.0
