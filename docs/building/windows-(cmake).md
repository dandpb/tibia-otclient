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
git clone --depth 1 https://github.com/opentibiabr/otclient.git
```

## 4. Build

- Open Visual Studio. In "**Get started**", select "**Open a local folder**" and open the otclient main folder.

- Wait for the Visual Studio to load. It will automatically install the libraries and generate the cmake cache. (Be patient, the first cache may take a few minutes).

- After the cmake cache is successfully generated, you can compile the otclient by going to the menu **Build** and choose **Build All**.

## 5. Verify the Windows executable

- Inspect the output path in the CMake cache. With `TOGGLE_BIN_FOLDER=ON`, the executable is under the build tree. A desktop shortcut may still use an older executable in the repository root.
- If a unity build reports no work after a C++ change, verify that the build directory belongs to the checkout. Rebuild the generated artifacts with `cmake --build <build-dir> --clean-first` and run the tests before replacing the installed executable.
- Launch the tested binary with a working directory that contains `init.lua` and the runtime data. Use `--user-dir=<qa-directory>` for an isolated profile. When updating a local server preset, check the protocol in the saved profile as well as in `init.lua`.
- When installing a new binary, preserve the previous executable and verify that the file opened by the shortcut has the same hash as the tested build.

---
