# VisiCore-86 📟

**VisiCore-86** is a high-performance, terminal-based spreadsheet engine written in pure C. It combines the nostalgic aesthetic of 1980s DOS productivity software with modern, low-latency calculation logic.

Built for developers who miss the "instant-on" feel of vintage computing, VisiCore-86 is designed to handle large datasets with a zero-bloat philosophy.

## ⚡ Features

* **Extreme Performance:** Written in C11 with custom memory pooling.
* **Retro Aesthetic:** High-contrast Green/Amber "TUI" using `ncurses`.
* **Sparse Matrix Engine:** Only allocates memory for cells containing data.
* **Non-Blocking I/O:** Fluid navigation even during complex formula recalculations.
* **Zero Dependencies:** Requires only a standard C compiler and `ncurses`.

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

| Key | Action |
| --- | --- |
| `Arrows` | Navigate cells |
| `Enter` | Edit current cell |
| `=` | Start formula entry |
| `Ctrl + S` | Save to .vc86 |
| `Ctrl + Q` | Quit |

---

## 🛠 Project Roadmap

* [ ] **Phase 1:** Cell navigation and raw text entry.
* [ ] **Phase 2:** Basic arithmetic formula support (`+`, `-`, `*`, `/`).
* [ ] **Phase 3:** Functional blocks (`SUM`, `AVG`).
* [ ] **Phase 4:** VIM-style keybindings and macro support.

## 🤝 Contributing

This is an open-source project under the Digital Vision umbrella. Feel free to open an issue or submit a PR.

**Author:** [Mehmet T. AKALIN](https://dv.com.tr/makalin/)

**Company:** [Digital Vision](https://dv.com.tr)
