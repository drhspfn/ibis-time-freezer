# ibis-time-freezer

**Launch ibisPaint and freeze all time-based animations with automatic DLL injection.**

## 📋 Description

ibis-time-freezer is a Windows utility that launches ibisPaint and instantly freezes all time-based animations. Perfect for artists who want to pause their artwork, take screenshots, or simply stop the UI from moving while they work.

## ✨ Features

- 🚀 **One-click launch** - Starts ibisPaint and injects the hook automatically
- ⏸️ **Time freezing** - All animations, timers, and effects are paused
- 🪝 **MinHook based** - Reliable API hooking with MinHook
- 📦 **Single executable** - No external dependencies
- 🔧 **Easy to modify** - Simple C++ codebase

## 📁 Project Structure

```
ibis-time-freezer/
├── src/
│   ├── dllmain.cpp      # Hook DLL
│   ├── launcher.cpp     # Launcher + injector
│   └── launcher.h       # Declarations
├── CMakeLists.txt
├── LICENSE
└── README.md
```

## 🔧 Building from Source

### Prerequisites

- CMake 3.20+
- MinGW-w64 or Visual Studio 2022
- Git

### Build with MinGW

```bash
git clone https://github.com/drhspfn/ibis-time-freezer.git
cd ibis-time-freezer
mkdir build && cd build
cmake .. -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
mingw32-make -j4
```

### Build with Visual Studio

```bash
mkdir build && cd build
cmake .. -G "Visual Studio 17 2022" -A x64
cmake --build . --config Release
```

### Output

After build, you'll find in `build/bin/`:

- `launcher.exe`
- `speedhook.dll`

## 🚀 Usage

1. **Place both files** in the same folder:
   ```
   bin/
   ├── launcher.exe
   └── speedhook.dll
   ```

2. **Run** `launcher.exe` as Administrator

3. **ibisPaint** launches with time frozen!

## 🧩 How It Works

### 1. Launch Process
Uses `IApplicationActivationManager` to start ibisPaint properly.

### 2. DLL Injection
- Opens the target process
- Allocates memory for the DLL path
- Creates a remote thread that calls `LoadLibraryW`

### 3. Time Freeze
- Hooks `GetTickCount64` API
- Returns a frozen timestamp
- All time-based animations pause

## 📦 Releases

Pre-built binaries available in the [Releases](https://github.com/drhspfn/ibis-time-freezer/releases) section.

## 🛠️ Troubleshooting

| Issue | Solution |
|-------|----------|
| "Access Denied" | Run as Administrator |
| "DLL not found" | Ensure `speedhook.dll` is in the same folder |
| "Process not found" | Wait longer or increase Sleep time |
| Antivirus blocks injection | Add exception for `launcher.exe` |

## 🔍 Technical Details

| Component | Technology |
|-----------|------------|
| Language | C++17 |
| Build System | CMake |
| Hooking | MinHook |
| Platform | Windows 10/11 (64-bit) |

## 📝 License

MIT License

## ⚠️ Disclaimer

For educational and personal use only. Use at your own risk.

---

**Built with ❤️ for ibisPaint artists**
