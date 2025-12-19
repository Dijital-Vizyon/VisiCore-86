# VisiCore-86 📟

<div align="center">
  <img src="logo.png" alt="VisiCore-86 Logo" width="400"/>
</div>

**VisiCore-86** is a high-performance, terminal-based spreadsheet engine written in pure C. It combines the nostalgic aesthetic of 1980s DOS productivity software with modern, low-latency calculation logic.

Built for developers who miss the "instant-on" feel of vintage computing, VisiCore-86 is designed to handle large datasets with a zero-bloat philosophy.

## ⚡ Features

* **Extreme Performance:** Written in C11 with custom memory pooling.
* **Retro Aesthetic:** High-contrast Green/Amber "TUI" using `ncurses`.
* **Sparse Matrix Engine:** Only allocates memory for cells containing data.
* **Non-Blocking I/O:** Fluid navigation even during complex formula recalculations.
* **Zero Dependencies:** Requires only a standard C compiler and `ncurses`.
* **Advanced Formulas:** Support for `SUM`, `AVG`, `MIN`, `MAX`, `COUNT` functions with range references.
* **VIM-Style Keybindings:** Full VIM modal editing support (`hjkl` navigation, `y`/`p` copy/paste, `:` command mode).
* **File Operations:** Save/load `.vc86` binary format and export to CSV.
* **Search & Find:** Quick text search with wrap-around navigation.
* **Copy/Paste:** Clipboard support for cell operations.
* **Command Mode:** VIM-style commands (`:w`, `:q`, `:e`, `:export`).

---

## 🏗 Architecture

The project follows a "Data-First" design to ensure the UI thread is never blocked by the calculation engine.

### The Stack

* **Language:** C11
* **Interface:** Ncurses / POSIX Terminal Sequences
* **Formula Engine:** Recursive Descent Parser
* **Storage:** Custom `.vc86` binary format (Flatbuffer-inspired)

---

## 🚀 Getting Started

### Prerequisites

You will need a C compiler (`gcc` or `clang`) and the `ncurses` development library.

```bash
# On Ubuntu/Debian
sudo apt install libncurses5-dev libncursesw5-dev

```

### Build & Run

```bash
git clone https://github.com/Dijital-Vizyon/VisiCore-86.git
cd VisiCore-86
make
./visicore

```

---

## ⌨️ Keybindings

### Standard Mode

| Key | Action |
| --- | --- |
| `Arrow Keys` | Navigate cells |
| `Enter` / `=` | Edit current cell |
| `Ctrl + S` | Save file |
| `Ctrl + O` | Open file |
| `Ctrl + Q` | Quit (with unsaved changes check) |
| `c` | Copy cell |
| `v` | Paste cell |
| `f` | Find/Search |
| `ESC` | Toggle VIM mode |
| `?` | Show help |

### VIM Mode (Press `ESC` to enable)

| Key | Action |
| --- | --- |
| `h` / `j` / `k` / `l` | Left / Down / Up / Right |
| `i` | Insert mode (edit cell) |
| `a` | Append mode (edit and move right) |
| `x` | Delete cell |
| `d` | Delete and copy to clipboard |
| `y` | Yank (copy) cell |
| `p` | Paste cell |
| `:` | Command mode |
| `/` | Search |
| `?` | Help |
| `ESC` | Exit VIM mode |

### Command Mode (Press `:` in VIM mode)

| Command | Action |
| --- | --- |
| `:w [file]` | Save file (optional filename) |
| `:e [file]` | Open/Edit file |
| `:q` | Quit |
| `:wq` | Save and quit |
| `:export file.csv` | Export to CSV |
| `:help` / `:h` | Show help |

### Formula Examples

| Formula | Description |
| --- | --- |
| `=A1+B2` | Basic arithmetic |
| `=A1*B2-C3` | Complex expressions |
| `=SUM(A1:A10)` | Sum range |
| `=AVG(B1:B5)` | Average range |
| `=MIN(C1:C20)` | Minimum value |
| `=MAX(D1:D15)` | Maximum value |
| `=COUNT(A1:A100)` | Count non-empty cells |

---

## 🛠 Project Roadmap

* [x] **Phase 1:** Cell navigation and raw text entry. ✅
* [x] **Phase 2:** Basic arithmetic formula support (`+`, `-`, `*`, `/`). ✅
* [x] **Phase 3:** Functional blocks (`SUM`, `AVG`, `MIN`, `MAX`, `COUNT`). ✅
* [x] **Phase 4:** VIM-style keybindings and command mode. ✅

---

## 📋 Latest Changes

### Version 1.0.0 (Current)

**Major Features Added:**
- ✅ **Advanced Formula Functions:** `SUM()`, `AVG()`, `MIN()`, `MAX()`, `COUNT()` with range support
- ✅ **VIM-Style Keybindings:** Full modal editing with `hjkl` navigation, `y`/`p` copy/paste
- ✅ **File I/O System:** Binary `.vc86` format with save/load and CSV export
- ✅ **Command Mode:** VIM-style commands (`:w`, `:q`, `:e`, `:export`)
- ✅ **Search Functionality:** Text search with wrap-around navigation
- ✅ **Copy/Paste System:** Clipboard support for cell operations
- ✅ **Enhanced UI:** Status bar with filename tracking, modified flag, VIM mode indicator
- ✅ **Help System:** Comprehensive help screen (`?` or `:help`)
- ✅ **Error Handling:** Better user feedback and unsaved changes warnings

**Improvements:**
- Modular architecture with separate I/O, formula, and UI modules
- Range parsing for cell references (e.g., `A1:B5`)
- Improved status messages and user feedback
- Better memory safety and bounds checking

---

## 🔮 Future Improvements

### Short Term
- [ ] **Macro Recording:** Record and replay keyboard macros
- [ ] **Undo/Redo System:** Full undo/redo support for cell operations
- [ ] **Cell Formatting:** Number formatting (currency, percentage, decimal places)
- [ ] **Column/Row Operations:** Insert/delete rows and columns
- [ ] **Multi-file Support:** Tab-based multi-file editing
- [ ] **Syntax Highlighting:** Formula syntax highlighting in edit mode
- [ ] **Auto-complete:** Formula and function name auto-completion

### Medium Term
- [ ] **More Functions:** `IF()`, `VLOOKUP()`, `CONCATENATE()`, `LEN()`, `TEXT()`
- [ ] **Date/Time Functions:** `NOW()`, `DATE()`, `DATEDIF()`
- [ ] **Conditional Formatting:** Color cells based on values
- [ ] **Sorting:** Sort rows by column values
- [ ] **Filtering:** Filter rows based on criteria
- [ ] **Graphs/Charts:** ASCII art charts and graphs
- [ ] **Plugin System:** Extensible plugin architecture

### Long Term
- [ ] **Multi-user Support:** Collaborative editing over network
- [ ] **Scripting Language:** Built-in scripting for automation
- [ ] **Import Formats:** Support for Excel, LibreOffice Calc files
- [ ] **Themes:** Customizable color schemes
- [ ] **Mouse Support:** Mouse click navigation (if terminal supports)
- [ ] **Split View:** Multiple spreadsheet views simultaneously
- [ ] **Formula Debugger:** Step-through formula evaluation
- [ ] **Performance Profiling:** Built-in performance monitoring tools

---

## 📦 File Format

VisiCore-86 uses a custom binary format (`.vc86`) for efficient storage:

- **Magic Number:** `VC86` identifier
- **Version:** Format version for compatibility
- **Sparse Storage:** Only stores non-empty cells
- **Binary Format:** Fast read/write operations

You can also export to CSV format for compatibility with other spreadsheet applications.

---

## 🤝 Contributing

This is an open-source project under the Digital Vision umbrella. Feel free to open an issue or submit a PR.

**Contributions Welcome!** Areas where help is especially appreciated:
- Additional formula functions
- Performance optimizations
- Documentation improvements
- Bug fixes and testing

**Author:** [Mehmet T. AKALIN](https://dv.com.tr/makalin/)

**Company:** [Digital Vision](https://dv.com.tr)

---

## 📄 License

See [LICENSE](LICENSE) file for details.
