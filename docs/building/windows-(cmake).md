# OTClient Redemption

## Supported OS

- Windows 11

## 1. Install the required software

To compile on Windows, you will need to download and install:
- [Git](https://git-scm.com/download/win)
- [Visual Studio 2026 Community](https://visualstudio.microsoft.com/vs/) (compiler and english language pack)

You must install **Visual Studio 2026** with the "Desktop development with C++" workload selecting the following components:

- MSVC Build Tools for x64/x86 (Latest)
- C++ ATL for x64/x86 (Latest MSVC) 
- C++ Build Insights
- C++ profiling tools
- C++ CMake tools for Windows
- Windows 11 SDK

**Important:** Do not select to install the option "vcpkg package manager" on Visual Studio.

You must also install the **English** language pack.

## 2. Set up vcpkg

To open _Powershell_, navigate to your desired directory e.g. `C:\` and choose `Open PowerShell window here` (shift + right click).

Then you can safely proceed with configuring vcpkg:

```powershell
git clone https://github.com/Microsoft/vcpkg
cd vcpkg
.\bootstrap-vcpkg.bat
.\vcpkg integrate install
```

Execute the following command in _Powershell_ with Administrator permission to set vcpkg environment variable:

**Note:** If you cloned vcpkg to a different directory, replace 'C:\vcpkg' in the command below with the correct path.

```powershell
[System.Environment]::SetEnvironmentVariable('VCPKG_ROOT','C:\vcpkg', [System.EnvironmentVariableTarget]::Machine)
```

## 3. Download the source code
```powershell
cd C:\
git clone --branch main https://github.com/dandpb/tibia-otclient.git
cd tibia-otclient
```

## 4. Build

- Open Visual Studio. In "**Get started**", select "**Open a local folder**" and open the otclient main folder.

- Wait for the Visual Studio to load. It will automatically install the libraries and generate the cmake cache. (Be patient, the first cache may take a few minutes).

- After the cmake cache is successfully generated, you can compile the otclient by going to the menu **Build** and choose **Build All**.

## 5. Verify the Windows executable

- Use the `windows-tests` preset for native tests. For a separate release configuration with `OTCLIENT_BUILD_TESTS=ON` and the vcpkg `tests` feature, point CTest at that build directory and pass its configuration, for example `ctest --test-dir build/windows-release-tests -C RelWithDebInfo --output-on-failure`.
- Inspect the output path in the CMake cache. With `TOGGLE_BIN_FOLDER=ON`, the executable is under the build tree. A desktop shortcut may still use an older executable in the repository root.
- If a unity build reports no work after a C++ change, verify that the build directory belongs to the checkout. Rebuild the generated artifacts with `cmake --build <build-dir> --clean-first` and run the tests before replacing the installed executable.
- Launch the tested binary with a working directory that contains `init.lua` and the runtime data. Use `--user-dir=<qa-directory>` for an isolated profile. When updating a local server preset, check the protocol in the saved profile as well as in `init.lua`.
- When installing a new binary, preserve the previous executable and verify that the file opened by the shortcut has the same hash as the tested build.

### Audio and cast smoke test

Use a running [Canary 15.25 server](https://github.com/dandpb/canary-bots-with-cast/blob/main/deployment/client/README.md) and matching `data/things/1525/` and `data/sounds/1525/` assets. Use a separate `--user-dir` for each run.

1. With the default output device, open `@cast` and play an in-game sound. Confirm the live map and audio.
2. In a temporary PowerShell session, set `$env:ALSOFT_DRIVERS = 'nosuch_canary_test_driver'` before launching the test client. Open `@livestream` or `@cast` and trigger the same sound. Confirm the map still opens and the client stays usable. Close that PowerShell session after the test.

---
