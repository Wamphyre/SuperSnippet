# SuperSnippet

A portable, lightweight Windows utility for managing code snippets and clipboard history with global hotkeys and instant paste functionality.

![License](https://img.shields.io/badge/license-MIT-blue.svg) ![Platform](https://img.shields.io/badge/platform-Windows-0078D6.svg) [![Ko-fi](https://img.shields.io/badge/Support%20me-Ko--fi-FF5E5B?logo=ko-fi&logoColor=white)](https://ko-fi.com/wamphyre94078)

---

## ✨ Features

- **📋 Snippet Management**: Create, edit, search, and organize your code snippets
- **📜 Clipboard History**: Automatically saves clipboard history (last 50 entries)
- **⌨️ Global Hotkeys**: Access snippets and clipboard from anywhere with keyboard shortcuts
- **⚡ Instant Paste**: Select an item and it gets pasted automatically into the active application
- **🔍 Fast Search**: Filter snippets and clipboard entries in real-time
- **🎨 Modern UI**: Clean, dark-themed interface built with Dear ImGui
- **💾 Portable**: Single executable with local SQLite database (no installation required)
- **🔒 Offline**: Works completely offline, no internet connection needed
- **🖱️ Draggable Window**: Drag from the header to reposition the overlay

---

## 🚀 Getting Started

### Prerequisites

- Windows 10/11
- Visual Studio 2019/2022 with C++ Desktop Development workload
- CMake 3.14+

### Building from Source

1. Clone the repository:
   ```powershell
   git clone https://github.com/yourusername/SuperSnippet.git
   cd SuperSnippet
   ```

2. Run the build script from Developer PowerShell for VS:
   ```powershell
   .\build.ps1
   ```

3. Find the executable at:
   ```
   build\bin\Release\SuperSnippet.exe
   ```

### Usage

1. Run `SuperSnippet.exe` - it will minimize to the system tray
2. The database (`supersnippet.db`) is created automatically in the same folder as the executable
3. Use global hotkeys to access the application from anywhere

---

## ⌨️ Keyboard Shortcuts

### Global Hotkeys (work from any application)

| Shortcut | Action |
|----------|--------|
| `Ctrl + Alt + 1` | Open Snippets Panel |
| `Ctrl + Alt + H` | Open Clipboard History |

### When Overlay is Open

| Shortcut | Action |
|----------|--------|
| `↑ / ↓` | Navigate through results |
| `Enter` | Paste selected item to active application |
| `Tab` | Create new snippet (Snippets mode only) |
| `E` | Edit selected snippet (when search is empty) |
| `Delete` | Delete selected item |
| `Esc` | Close overlay / Cancel editing |
| `Ctrl + Enter` | Save snippet (in Create/Edit mode) |
| `Double-click` | Paste selected item |

---

## 🖱️ System Tray Menu

Right-click the tray icon for options:

- **Open Snippets** - Open the snippets panel
- **Open Clipboard History** - Open clipboard history panel  
- **Hotkey Settings...** - View current keyboard shortcuts
- **Exit SuperSnippet** - Close the application

Left-click the tray icon to toggle the snippets panel.

---

## 🎯 Action Buttons

When viewing snippets or clipboard history, use the action bar at the bottom:

| Button | Action | Keyboard |
|--------|--------|----------|
| **Paste** | Copy to clipboard and paste to active app | `Enter` |
| **Edit** | Edit the selected snippet | `E` |
| **Delete** | Remove the selected item | `Delete` |
| **+ New** | Create a new snippet | `Tab` |

---

## 📁 Project Structure

```
SuperSnippet/
├── src/
│   ├── main.cpp              # Application entry point & window management
│   ├── core/
│   │   ├── HotKeyManager.*   # Global hotkey registration
│   │   └── ClipboardMgr.*    # Clipboard monitoring
│   ├── db/
│   │   └── Database.*        # SQLite database operations
│   ├── ui/
│   │   ├── Overlay.*         # Main UI rendering (ImGui)
│   │   └── Styles.*          # Visual styling
│   └── utils/
│       └── Keyboard.*        # Input simulation (Ctrl+V)
├── CMakeLists.txt            # Build configuration
├── build.ps1                 # Build script
├── icon.ico                  # Application icon
└── SuperSnippet.rc           # Windows resource file
```

---

## 🛠️ Technical Details

### Dependencies (Automatically Fetched)

- **[Dear ImGui](https://github.com/ocornut/imgui)** - Immediate mode GUI library
- **[SQLite3](https://www.sqlite.org/)** - Embedded database engine
- **DirectX 11** - Hardware-accelerated rendering
- **Win32 API** - Native Windows integration

### Database

The application uses SQLite with two tables:

- `snippets` - Stores user-created snippets (id, title, content, type, created_at)
- `clipboard_history` - Stores clipboard entries (id, content, copied_at)

The database file (`supersnippet.db`) is stored in the same directory as the executable for portability.

### Window Dragging

The overlay window can be dragged by clicking and holding anywhere in the top 35 pixels (header area). This is implemented using native Win32 `WM_NCHITTEST` for smooth, vibration-free movement.

---

## 📄 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

---

## 📸 Screenshots

### Snippets Mode
Manage and search your code snippets with instant preview.

![Snippets Mode](screenshots/snippet-mode.png)

### Clipboard History
Access your clipboard history with quick search.

![Clipboard Mode](screenshots/clipboard-mode.png)

### Create/Edit Snippets
Easy snippet creation with title and content fields.

![Snippet Creation](screenshots/snippet-creation-mode.png)

---

Made with ❤️ for productivity enthusiasts
