# ArxmlViewerPro

English | [简体中文](README.zh-CN.md)

A lightweight, engineer-friendly desktop viewer for **AUTOSAR ARXML** projects.
Open a folder and get a flattened, searchable and navigable view of thousands of
ARXML files — without drowning in raw XML nesting.

![ArxmlViewerPro main window](doc/main_window.png)

---

## Purpose

ArxmlViewerPro is a small Qt tool built for **professional engineers** who need to
read and navigate large AUTOSAR projects quickly. It is not a configurator or a
code generator; its single goal is to make ARXML **easy to read and easy to move
around in**.

---

## Open an AUTOSAR folder

When you open a folder, the tool:

1. Recursively collects every `*.arxml` file in the folder **and all sub-folders**.
2. Parses each file into an in-memory **DOM** (`QDomDocument`).
3. Extracts the key information (tag, `SHORT-NAME`, `UUID`, full path, `VALUE`, …)
   and writes it into a **SQLite index** (`<folder>/.index.db`).
4. Lists all files in the left panel — click one to view its structure on the right.

The DOMs are kept in memory so switching between files is instant (no re-parsing).

---

## Eliminate the complex ARXML organization

ARXML is machine-friendly but mentally exhausting for humans: it is buried in
`<AR-PACKAGES>`, `<ELEMENTS>`, `<CONTAINERS>`, `<PARAMETER-VALUES>`, `<DESC>`,
`<ADMIN-DATA>`, … wrappers, each of which adds a level of nesting.

This tool **flattens** those pure structural wrappers and shows a logical tree
instead:

- Wrapper layers (elements without a `SHORT-NAME`) are collapsed; their children
  are promoted one level up.
- Each node is labelled by its `SHORT-NAME` (or text value), with the **real tag**
  shown in the second column.
- Flattening only affects the display — the underlying DOM still holds the full
  structure, and **Detail Structure** (right-click a node) shows a readable dump
  of it on demand.

The result is a compact, human-readable tree that still matches the AUTOSAR
"path" model (paths are built from `SHORT-NAME`s).

---

## Search & filter

Use the search box at the top:

| Input                | Behaviour                                                        |
|----------------------|------------------------------------------------------------------|
| `file:<pattern>`     | Filter the **left file list** to files whose name matches.      |
| *(any other text)*   | **Content search**: searches the text of every loaded ARXML file |
| *(empty)*            | Reset — show all files again.                                    |

Content search runs across **all loaded parsers** and shows the matches in a
separate **results window** as a list of `file name → path`. Click any result to
jump straight to that file and node in the main window.

---

## Navigate to the path

- **Navigate to Reference** (right-click a `…-REF` node): follows the reference
  path through the SQLite index and jumps to the target file/node — across files.
- **Back / Forward** history: `Alt+Left` / `Alt+Right` move through your
  navigation history.
- Double-click a reference node to toggle between the full path and its
  abbreviated `…/short-name` form.

---

## Right-click menu on a tree node

Right-click any node in the structure tree to get five actions:

| Action | What it does | Enabled when |
|--------|--------------|--------------|
| **Navigate to Reference** | Follow a reference (`…-REF` / path text) through the SQLite index and jump to the target file/node — across files. | The node is a reference (its text contains `/`). |
| **Copy Path** | Copy the node's AUTOSAR path (`/…/short-name`) to the clipboard. | Always. |
| **Copy Content** | Copy the node's full text content (e.g. a `VALUE` or a reference path) to the clipboard. | The node is a leaf that has text. |
| **Detail Structure** | Open a window with a readable dump of the selected node's structure. | Always. |
| **Collect Config** | Collect all configuration parameters (`key/value`) under the selected node (the whole subtree is flattened) and show them as `parameter = value` lines in a window. | Always. |

---

## Other niceties

- Color-coded nodes: named elements, containers, UUID leaves, references, plain
  leaves.
- Hover a **decimal integer** cell to see it in **hexadecimal**.
- Instant file switching (DOMs are cached in memory).

---

## How it works

```
open folder
  └─ collect *.arxml (recursive)
       └─ parse → DOM (QDomDocument), cached per file
            ├─ index → SQLite (.index.db)   ← powering reference navigation
            └─ build → flattened structure tree (on file click)

search box
  ├─ file:<pattern>  → filter file list
  └─ <content>       → searchContent() over all cached DOMs → results window → jump
```

Technology: **C++17**, **Qt 6** (Widgets, Xml, Sql), **CMake**.

---

## Build from source

### Requirements

- CMake ≥ 3.16
- A C++17 compiler
- Qt 6 (modules: `Core`, `Sql`, `Xml`, `Widgets`) with the SQLite driver

### Linux

```bash
# Debian/Ubuntu example
sudo apt install qt6-base-dev libqt6sql6-sqlite cmake build-essential

./build.sh          # cmake -B build -S . && cmake --build build
./run.sh            # runs ./build/ArxmlViewerPro
```

### Windows

Build with MSYS2 (MinGW64) and the Qt6 packages (`qt6-base`, `cmake`, `ninja`) —
see `.github/workflows/build.yml` for the exact steps. Release artifacts
(Linux AppImage, Windows zip) are produced by the GitHub Actions workflow on `v*`
tags.

---

## Project layout

```
src/
  main.cpp
  arxmlparser.{h,cpp}     # DOM parsing, path lookup, readable dump, content search
  arxmldatabase.{h,cpp}   # SQLite index (elements, indexed_files)
  arxmlutils.{h,cpp}      # recursive *.arxml collection
  ui/
    mainwindow.{h,cpp,ui} # UI: file list, structure tree, search, navigation
    arxmlcolors.h         # node colors
    style.qss             # stylesheet
```

---

## Roadmap / To-do

- [ ] **Store more configuration values in the DB** — index additional parameters
      so searching/filtering can run on the database instead of the DOM.
- [ ] **Change configuration values** — edit `VALUE`s in place and save the ARXML.
- [ ] Incremental indexing (skip unchanged files by `mtime`).
- [ ] Grouped / paged content-search results for very large result sets.

---

## License

TBD.
