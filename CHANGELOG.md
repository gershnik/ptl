# Changelog
All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),

## Unreleased

## [1.12] - 2026-12-27

### Added
- `connectSocket()`, `listenSocket()`, `acceptSocket()` and `shutdownSocket()` wrappers for `connect()`, `listen()`, `accept()` and `shutdown()`
- `SpawnAttr::setSigMask()` method wrapping `posix_spawnattr_setsigmask()`
- `SpawnAttr::get()` and `SpawnFileActions::get()` now have non-const overloads, allowing their use with not-yet-wrapped mutating APIs.
- `getResourceLimit()` and `setResourceLimit()` wrappers for `getrlimit()` and `setrlimit()`

## [1.11] - 2026-07-03

### Added
- Official support for NetBSD and HaikuOS

### Fixed
- `signalMessage` now correctly clears passed error code on success.

## [1.10] - 2026-07-02

### Fixed
- `mkdirat` presence is now detected during configuration rather than assumed. 

## [1.9] - 2026-06-19

### Changed
- Building tests is now gated behind `-DBUILD_TESTING=ON`.
- Build now supports `ctest`

### Fixed
- CMake install now puts the *.cmake files and .cppm module under `share/ptl` rather than `/lib/{.../}ptl` as it
  should always have done, since they aren't architecture dependent. This should be completely transparent to clients 
  unless you hardcode the paths into the install location for some reason.
- CMake install no longer erroneously installs `fmt` library

## [1.8] - 2026-05-25

### Fixed
- `setProcessGroupId` now works properly. It was broken previously due to a typo.
- `c_pid` is now defined for `ChildProcess`.
- The return type for `c_pid` is now properly `pid_t` rather than `int`.
- `SockOptRcvTimeout` definition is now correct. 
- Error message for `getSocketOption` now names the function correctly.
- `sendSignal` and `raiseSignal` now properly clear error code on success.

### Added

- `readFile`, `writeFile` and socket functions for sending and receiving now all
  throw exceptions on overflow of the length argument on platforms where the
  underlying syscalls have length type that is smaller than `io_size_t`.

### Changed
- The library should now compile cleanly with `-Wconversion` and `-Wsign-conversion`
  compiler options enabled.

## [1.7] - 2025-08-01

### Added
- `MemoryMap` wrapper for `mmap`/`munmap`

## [1.6] - 2025-05-12

### Fixed
- Added missing includes reported by GCC 15 in C++23 mode
- Fixed interface to `setGroups`. It now accepts `span<const gid_t>` and `std::initializer_list<gid_t>`

## [1.5] - 2025-01-23

### Added
- Ability for the user to override format library detection

## [1.4] - 2025-01-23

### Fixed
- `std::format` presence is now detected better on libc++
- Various fixes to to tests. In particular tests now run on Emscripten 

## [1.3] - 2024-10-02

### Fixed
- Compilation break when using with `fmt` library version 11

## [1.2] - 2024-05-02

### Added
- Support for illumos derived systems

### Fixed
- Incorrect handling of IPV6_MULTICAST_LOOP socket option on some platforms

## [1.1] - 2024-04-30

### Added
- Support for OpenBSD
- Support for Alpine Linux and musl libc

## [1.0] - 2024-04-20

### Fixed
- Build break with GCC 14
- Build Break with Visual Studio 17.9

### Changed
- Unit tests now use Doctest instead of Catch2

## [0.6] - 2023-10-17
### Fixed
- Portability fixes for usage with fmt lib

## [0.5] - 2023-08-02

### Added
- Support for `getgroups`/`setgroups`

## [0.4] - 2023-07-25

### Added
- Additional socket calls: `bind`, `recvxxx`, `sendxx`, `getsockname`

## [0.3] - 2023-07-20

### Added
- Initial support for socket APIs
- Some helpful error handling utilities

### Changed
- Cleaned up error processing machinery

## [0.2] - 2023-07-11

### Added
- Initial version

[0.2]: https://github.com/gershnik/ptl/releases/v0.2
[0.3]: https://github.com/gershnik/ptl/releases/v0.3
[0.4]: https://github.com/gershnik/ptl/releases/v0.4
[0.5]: https://github.com/gershnik/ptl/releases/v0.5
[0.6]: https://github.com/gershnik/ptl/releases/v0.6
[1.0]: https://github.com/gershnik/ptl/releases/v1.0
[1.1]: https://github.com/gershnik/ptl/releases/v1.1
[1.2]: https://github.com/gershnik/ptl/releases/v1.2
[1.3]: https://github.com/gershnik/ptl/releases/v1.3
[1.4]: https://github.com/gershnik/ptl/releases/v1.4
[1.5]: https://github.com/gershnik/ptl/releases/v1.5
[1.6]: https://github.com/gershnik/ptl/releases/v1.6
[1.7]: https://github.com/gershnik/ptl/releases/v1.7
[1.8]: https://github.com/gershnik/ptl/releases/v1.8
[1.9]: https://github.com/gershnik/ptl/releases/v1.9
[1.10]: https://github.com/gershnik/ptl/releases/v1.10
[1.11]: https://github.com/gershnik/ptl/releases/v1.11
[1.12]: https://github.com/gershnik/ptl/releases/v1.12
