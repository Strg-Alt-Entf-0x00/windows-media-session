# windows-media-session

[![Version](https://img.shields.io/badge/version-0.8.0-blue.svg)](https://github.com/Strg-Alt-Entf-0x00/windows-media-session)
[![License](https://img.shields.io/badge/license-PolyForm%20Noncommercial-blue.svg)](LICENSE)
[![CI](https://github.com/Strg-Alt-Entf-0x00/windows-media-session/actions/workflows/ci.yml/badge.svg)](https://github.com/Strg-Alt-Entf-0x00/windows-media-session/actions/workflows/ci.yml)
[![C++](https://img.shields.io/badge/C++-20-orange.svg)](https://isocpp.org/)

A C++20 library for updating Windows System Media Transport Controls (SMTC)
from a desktop application. It exposes playback status, media metadata,
thumbnails, timeline updates, button availability, and callbacks for system
media-control requests.

## Requirements

- Windows 10 version 1607 (build 14393) or later
- CMake 3.20 or later
- Visual Studio 2022 with a C++20 compiler and Windows SDK

## Build, test, install, and package

Use the build script from PowerShell:

```powershell
.\build.ps1 -Configuration Release -Architecture x64
```

Supported architectures are `x86`, `x64`, and `arm64`. For example:

```powershell
.\build.ps1 -Configuration Release -Architecture arm64
```

The script configures and builds the library and examples, runs automated tests
when the target can run on the host, installs the CMake package, builds and
tests a separate installed-package consumer, and creates a ZIP archive. The
interactive examples are built but are not run by CTest.

`BUILD_EXAMPLES` controls example targets. The standard `BUILD_TESTING` option
controls automated tests.

## CMake integration

For source-tree integration:

```cmake
add_subdirectory(path/to/windows-media-session)
target_link_libraries(your_target PRIVATE
    windows_media_session::windows_media_session)
```

For an installed package:

```cmake
find_package(windows-media-session CONFIG REQUIRED)
target_link_libraries(your_target PRIVATE
    windows_media_session::windows_media_session)
```

Use an installation prefix in `CMAKE_PREFIX_PATH`. The exported CMake target
provides the public include directory, C++20 requirement, and Windows SDK
link dependency.

## Basic use

`MediaSession::create` requires a valid top-level window handle for desktop
applications. Check the returned pointer and each operation result:

```cpp
#include <windows.h>
#include <media_session/media_session.h>

#include <chrono>
#include <iostream>

int configure_media_session(HWND hwnd) {
    // Pass a valid top-level window owned by the application.
    auto session = windows_platform::MediaSession::create(hwnd);
    if (!session) {
        std::cerr << "Could not create the Windows media session.\n";
        return 1;
    }

    windows_platform::Metadata metadata{};
    metadata.title = "Example track";
    metadata.artist = "Example artist";
    metadata.duration = std::chrono::minutes(3);

    auto result = session->setMetadata(metadata);
    if (!result.isSuccess()) {
        std::cerr << result.message << '\n';
        return 1;
    }

    result = session->setEnabled(true);
    if (!result.isSuccess()) {
        std::cerr << result.message << '\n';
        return 1;
    }

    result = session->setPlaybackState(windows_platform::PlaybackState::Playing);
    if (!result.isSuccess()) {
        std::cerr << result.message << '\n';
        return 1;
    }
    return 0;
}
```

`Metadata` text fields are UTF-8 encoded. `setMetadata` requires a non-empty
title. A positive metadata duration initializes the timeline at position zero.
The supplied window must remain valid while the session is in use.

Use `updateTimeline(position, duration)` to publish playback position and
duration. Register callbacks such as `onPlay` and `onSeekRequested` to forward
system control requests to the application's playback engine. The library
reports requests; it does not play media itself. The deprecated
`setPosition()` method forwards to `updateTimeline()`. `enableSeekbar()` is
retained for compatibility but has no effect because Windows exposes no
independent seekbar-visibility property.

The library has no built-in UI. Applications choose how to expose playback
state, metadata, and callbacks to their users. Public operations return
`ErrorInfo` where applicable; check `isSuccess()` before treating an operation
as successful.

## Thumbnails

`setThumbnail` accepts in-memory PNG, JPEG, or BMP data. The implementation
checks the format signature before passing the bytes to Windows; malformed
image data can still be rejected by the Windows API. The library does not
decode or resize images.

## Threading

Create, use, and destroy a `MediaSession` on the same thread. That thread must
continue servicing its Windows/WinRT apartment for system-control callbacks.
Callbacks are invoked by the WinRT event handler; applications that need work
on another thread should marshal it themselves. The class does not promise
general cross-thread safety. If the library initializes WinRT for a thread,
that apartment remains initialized until the thread exits.

## Examples and tests

The `examples` directory contains:

- `basic_player.cpp` — creates a session and sets basic metadata and callbacks
- `advanced_player.cpp` — demonstrates metadata and thumbnail input
- `complete_demo.cpp` — exercises the broader API, including timeline,
  shuffle, repeat, and button callbacks

Automated Windows tests are in `tests/unit`; the installed-package consumer
check is in `tests/package-consumer`. The examples demonstrate API integration
and are not automated media-player integration tests.

## Project layout

```text
include/media_session/   Public headers
src/                     WinRT implementation
examples/                Example applications
tests/unit/              Automated unit tests
tests/package-consumer/  Installed CMake package check
cmake/                   Package configuration template
```

## License

This project is distributed under the
[PolyForm Noncommercial License 1.0.0](LICENSE). It permits noncommercial use;
commercial use requires separate permission from the rights holder.
