# J4valoader Hypervisor Launcher

Windows C++ application that loads kernel level hypervisor drivers (bypassing Driver Signature Enforcement) before launching a game, then cleanly unloads the driver when the game exits.

## Features

DSE Bypass via RTCore64 BYOVD (patch g_CiOptions to 0)
DSE Bypass via WinIO64 Physical Memory Hook (patch SeValidateImage functions)
AMD SVM (SimpleSvm.sys) and Intel VT-x (hyperkd.sys) hypervisor driver support
Automatic CPU vendor detection via CPUID
VBS / HVCI / Windows Hypervisor state detection, disable, and revert
Automatic vulnerable driver loading via Windows Service Control Manager (SCM)
File dialog for game executable and custom driver selection
INI based configuration (javaloader.ini)

## Project Structure

```
sciseng/
  javaloader.ini              Runtime configuration
  compile.bat                 Build script (w64devkit)
  src/
    launcher.cpp              Thin orchestrator (main entry point)
    core/
      result.hpp              Result<T> error handling type
      handles.hpp             RAII wrappers (FileHandle, ServiceHandle)
      logging.hpp             ILogger interface + ConsoleLogger declaration
      logging.cpp             ConsoleLogger implementation
      platform.hpp            Platform detection API
      platform.cpp            CPU vendor, OS build, admin check
      config.hpp              IniFile parser + AppConfig struct
      config.cpp              Config loading, defaults, path resolution
    system/
      registry.hpp            Registry helper API
      registry.cpp            Registry get/set/delete DWORD
      service_manager.hpp     ServiceManager class
      service_manager.cpp     SCM install, unload, cleanup
      process.hpp             Process launcher API
      process.cpp             CreateProcess wrapper + output capture
    security/
      hde64.hpp               x86-64 instruction length decoder header
      hde64.cpp               HDE64 disassembler table and implementation
      memory_io.hpp            Abstract memory R/W interface
      rtcore64.hpp            RTCore64 vulnerable driver wrapper
      rtcore64.cpp            RTCore64 IOCTL read/write implementation
      winio64.hpp             WinIO64 physical memory driver wrapper
      winio64.cpp             WinIO64 map/unmap/read/write/pattern scan
      dse_bypass.hpp          IDseBypass strategy interface + DseInfo struct
      dse_rtcore.hpp          RTCore64 DSE bypass strategy
      dse_rtcore.cpp          g_CiOptions patch via CI.DLL pattern scanning
      dse_hook.hpp            WinIO64 DSE hook strategy
      dse_hook.cpp            SeValidateImage patch via physical memory
    vbs/
      vbs_manager.hpp         VBS/HVCI/Hypervisor management header
      vbs_manager.cpp         VBS state detection, disable, revert
  driver_amd/
    SimpleSvm.sys             AMD SVM hypervisor kernel driver
  driver_intel/
    hyperkd.sys               Intel VT-x hypervisor kernel driver
  javaloader/
    vulndriver/
      RTCore64.sys            Place RTCore64.sys here (user provided)
      WinIO64.sys             Place WinIO64.sys here (user provided)
  compile.bat                 Build script (w64devkit)
```

## Architecture

The codebase is organized into four modules under the `j4va` namespace:

**core** provides foundational types: `Result<T>` for error handling, RAII handle wrappers (`FileHandle`, `ServiceHandle`), `ILogger` abstraction, platform detection, and INI config parsing.

**system** wraps Win32 system APIs: `Registry` for registry operations with `Result<T>`, `ServiceManager` for SCM driver install/unload, and `ProcessLauncher` for game process management.

**security** implements DSE bypass strategies using the Strategy pattern. `IDseBypass` is the abstract interface. `DseRtCore64` patches `g_CiOptions` via RTCore64 BYOVD. `DseHook` patches `SeValidateImageData/Header` via WinIO64 physical memory mapping. `RtCore64Driver` and `WinIo64Driver` are the low level driver wrappers. `hde64.hpp` is an embedded x86-64 instruction length decoder used for kernel pattern scanning.

**vbs** manages Virtualization Based Security: `VbsManager` detects VBS/HVCI/Hypervisor state via registry and bcdedit, can disable them with state backup, and can revert to original settings.

## Building

### Requirements

MinGW-w64 toolchain (w64devkit recommended)
Windows 10 or later
Administrator privileges to run the compiled binary

### Using w64devkit

Download w64devkit from https://github.com/skeeto/w64devkit and extract it. Edit `compile.bat` and set the `W64DEVKIT` path to your local installation:

```batch
set "W64DEVKIT=E:\w64devkit"
```

Then run the build script from the project root:

```batch
compile.bat
```

This produces `launcher.exe` in the project root.

### Manual Build Command

If you prefer to build directly without the script, run this from the project root:

```batch
E:\w64devkit\bin\g++ -std=c++17 -O2 -static -static-libgcc -static-libstdc++ -D_WIN32 -DUNICODE -Isrc -IE:\w64devkit\include -IE:\w64devkit\lib\gcc\x86_64-w64-mingw32\16.1.0\include\c++ -IE:\w64devkit\lib\gcc\x86_64-w64-mingw32\16.1.0\include\c++\x86_64-w64-mingw32 -IE:\w64devkit\lib\gcc\x86_64-w64-mingw32\16.1.0\include -o launcher.exe src\core\platform.cpp src\core\config.cpp src\core\logging.cpp src\system\registry.cpp src\system\service_manager.cpp src\system\process.cpp src\security\hde64.cpp src\security\rtcore64.cpp src\security\winio64.cpp src\security\dse_rtcore.cpp src\security\dse_hook.cpp src\vbs\vbs_manager.cpp src\launcher.cpp -lAdvapi32 -lntdll -lcomctl32 -lcomdlg32
```

Adjust the include paths to match your w64devkit version and installation directory.

### Build Flags Explained

| Flag | Purpose |
|------|---------|
| `-std=c++17` | C++17 standard (filesystem, structured bindings) |
| `-O2` | Optimization level 2 |
| `-static` | Static linking (no external DLL dependencies) |
| `-static-libgcc` | Static link MinGW runtime |
| `-static-libstdc++` | Static link C++ standard library |
| `-D_WIN32` | Windows platform target |
| `-DUNICODE` | Wide character API usage |
| `-lAdvapi32` | Windows service management (SCM) |
| `-lntdll` | Native API (NtQuerySystemInformation) |
| `-lcomctl32` | Common controls |
| `-lcomdlg32` | File open/save dialogs |

## Configuration

On first run, if `javaloader.ini` does not exist, the launcher creates a default one. Edit it to configure your game and driver:

```ini
[Game]
exe = C:\Games\MyGame\game.exe

[Driver]
service_name = DenuvOwO
amd_sys = SimpleSvm.sys
intel_sys = hyperkd.sys
cpu_override = auto
```

**[Game] exe** is the path to the game or hypervisor launcher executable. Can be absolute or relative to the launcher directory. If set to `game.exe` or left empty, a file dialog will appear on startup.

**[Driver] service_name** is the Windows service name used when installing the hypervisor driver via SCM.

**[Driver] amd_sys** and **[Driver] intel_sys** are the driver filenames inside `driver_amd\` and `driver_intel\` respectively.

**[Driver] cpu_override** forces a specific CPU vendor. Valid values are `auto`, `amd`, or `intel`. Leave as `auto` for automatic CPUID detection.

## Usage

Run `launcher.exe` as Administrator (right click, Run as administrator). The launcher will:

1. Verify administrator privileges (self elevate if needed)
2. Check VBS / HVCI / Windows Hypervisor state and offer to disable if blocking
3. Load configuration from `javaloader.ini`
4. Detect CPU vendor and select the appropriate hypervisor driver
5. Present DSE bypass method selection (RTCore64, WinIO64 DSE Hook, or Skip)
6. Present driver load mode (configured driver or custom .sys file)
7. Launch the game and wait for it to exit
8. Unload the hypervisor driver and restore DSE

## Vulnerable Drivers

The following vulnerable drivers are required for DSE bypass and must be placed in `javaloader\vulndriver\`:

**RTCore64.sys** from MSI Afterburner (GPU overclocking utility). Provides arbitrary physical memory read/write via IOCTL. Used by the RTCore64 BYOVD bypass method.

**WinIO64.sys** from Yariv Kaplan's WinIo library. Provides physical memory mapping primitives. Used by the DSE Hook bypass method.

These drivers are not included in the repository for legal reasons. Users must obtain them independently.

## Obtaining the Hypervisor Driver Stacks

The `driver_amd` and `driver_intel` directories contain hypervisor drivers that are not publicly distributed. These are components commonly found in the reverse engineering and kernel research community.

You may already know where to find them if you are familiar with the tools and discussions around custom hypervisor development, anti anti-cheat research, or Denuvo token analysis workflows. They typically circulate in the same places where people discuss bypassing virtualization based protections, manipulating game memory at the hypervisor level, or working with protected execution environments.

If you are new to this space, the relevant communities and resources are generally not indexed by conventional search engines. People working in this area tend to share knowledge and components through private channels, invite only groups, and direct collaboration rather than public repositories.

The driver filenames referenced in `javaloader.ini` (SimpleSvm.sys, hyperkd.sys, and their associated DLLs) should match the actual files you place in the respective directories. The launcher does not ship or download them automatically.

## Driver Ecosystem

**AMD Stack (SimpleSvm.sys)**

SimpleSvm.sys is an AMD-V/SVM hypervisor kernel driver that manages VMCB (Virtual Machine Control Block), handles VMRUN/VMEXIT, and provides Nested Page Tables (NPT).

**Intel Stack (hyperkd.sys)**

hyperkd.sys is an Intel VT-x hypervisor kernel driver that manages VMCS (Virtual Machine Control Structure), handles VMLAUNCH/VMRESUME, and provides Extended Page Tables (EPT). Supporting DLLs include hyperhv.dll (userland interface), hyperevade.dll (anti detection and CPUID spoofing), hyperlog.dll (event logging and VMEXIT statistics), and kdserial.dll (kernel debug bridge for WinDbg).

## Security Considerations

This tool requires Administrator privileges and modifies kernel security settings. It uses known vulnerable drivers to gain physical memory access for kernel patching. Use at your own risk. Intended for educational and security research purposes only.

**Privileges Required**

SeLoadDriverPrivilege for SCM driver installation
Administrator for all operations

**Detection Vectors**

Vulnerable driver load (AV/EDR signature detection)
g_CiOptions modification (kernel integrity monitoring)
Physical memory access (PatchGuard on Windows 10+)
Registry modification (DeviceGuard policy tampering)


## License

This software is provided strictly as an educational and security research tool. It is intended solely for the study of Windows kernel internals, hypervisor architecture, driver signature enforcement mechanisms, and operating system security boundaries. The source code and compiled binaries are distributed for academic analysis, penetration testing on systems you own and have explicit authorization to test, and responsible security research only.

This project does not bundle, distribute, or facilitate the acquisition of any third party drivers, game files, or proprietary software components. Any files placed in the `driver_amd`, `driver_intel`, or `javaloader/vulndriver` directories are the sole responsibility of the user.

The author(s) of this project:

Do not endorse, encourage, or condone the use of this software to violate the Terms of Service of any online game, platform, or service.
Do not accept any liability for consequences arising from the use or misuse of this software, including but not limited to account bans, hardware bans, legal action, system damage, or data loss.
Make no guarantees regarding the functionality, safety, or compatibility of this software with any particular operating system, game, or anti-cheat system.
Have no affiliation with any game publisher, anti-cheat vendor, DRM provider, or related entity.

By using this software, you acknowledge that you are solely responsible for ensuring your use complies with all applicable local, state, national, and international laws and regulations. If you are unsure whether your intended use is lawful, do not use this software. The author(s) assume no responsibility for any damage, legal or otherwise, resulting from the use of this project.
