# Changelog

Notable project changes are recorded here. Entries remain under `Unreleased`
until included in a versioned release.

## [Unreleased]

### Changed

- Add x86, x64, and ARM64 build, package, and CI targets.
- Export a relocatable CMake package and verify it with an installed-package consumer.
- Organize automated tests under `tests/unit`.
- Validate timeline ranges and make the deprecated `setPosition` method forward
  to `updateTimeline`.
- Apply metadata duration to the system timeline and clear absent optional
  metadata fields instead of retaining values from the previous track.
- Replace outdated README examples and feature claims with the implemented API.
- Install the changelog with the project documentation.
- Use the PolyForm Noncommercial License 1.0.0 consistently.

## [0.8.0]

### Added

- C++20 Windows media-session support for system transport controls, playback
  metadata, thumbnails, timelines, state, and media-key callbacks.
- Unit tests, examples, and CMake installation support.
