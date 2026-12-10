# qmmf-camera-list

Small CLI tool that lists cameras exposed by the QMMF camera server (`cam-server`).

It connects to the running QMMF recorder service and prints one row per app-facing camera with:
- `index`: QMMF camera index
- `facing`: lens facing reported by camera metadata (`front`/`back`/`external`)
- `sensor-hints`: values derived from static camera characteristics (physical size, focal length, active array size)

## Usage

`cam-server` must be running:

```sh
systemctl is-active --quiet cam-server
./build/qmmf-camera-list
```

Example output:

```text
Detected cameras: 3

  index  facing  sensor-hints
  -----  ------  ------------
  0      back    6.29x4.71mm 6.04mm array 4056x3040
  1      back    6.29x4.71mm 6.04mm array 4056x3040
  2      back    6.29x4.71mm 2.65mm array 4608x2592
```

The tool exits with an error if `cam-server` is not running or if the QMMF static camera info query fails.

## Building

Dependencies:
- CMake (>= 3.16)
- C++17 compiler
- QMMF SDK headers/libraries (`qmmf-sdk/qmmf_recorder.h`, `libqmmf_recorder_client`, `libqmmf_camera_metadata`)
- Camera metadata headers (`system/camera_metadata.h`)

On systems packaging QMMF development files, install the QMMF dev package (for example `libqmmf-dev`) and build:

```sh
cmake -B build -S .
cmake --build build -j
```

If the SDK is installed in a non-standard location:

```sh
cmake -B build -S . -DQMMF_SDK_ROOT=/path/to/sdk
cmake --build build -j
```

Install:

```sh
cmake --install build
```

## TODO

- [ ] List sensor name and slot/module ID per camera.
  - Not possible right now with the current QMMF interface used by this tool: the camera server only exposes static camera characteristics, not the underlying sensor identity (name/slot). Retrieving that identity would require extending the camera server/QMMF API; there is currently no safe, supported way to obtain it from a running camera server through the existing client API.
