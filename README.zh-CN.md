# ArxmlViewerPro

[English](README.md) | 简体中文

一个轻量、面向工程师的 **AUTOSAR ARXML** 桌面查看器。
打开一个文件夹，即可获得成千上万个 ARXML 文件**扁平化、可搜索、可跳转**的视图
——不再淹没在原始 XML 的层层嵌套里。

![ArxmlViewerPro 主界面](doc/main_window.png)

---

## 目的

ArxmlViewerPro 是一个小巧的 Qt 工具，面向需要**快速阅读和浏览大型 AUTOSAR 项目**
的专业工程师。它不是配置器，也不是代码生成器；唯一目标是让 ARXML
**易读、易导航**。

---

## 打开 AUTOSAR 文件夹

打开一个文件夹时，工具会：

1. 递归收集该文件夹**及其所有子目录**中的 `*.arxml` 文件。
2. 将每个文件解析为内存中的 **DOM**（`QDomDocument`）。
3. 提取关键信息（tag、`SHORT-NAME`、`UUID`、完整路径、`VALUE` 等），写入
   **SQLite 索引**（`<folder>/.index.db`）。
4. 在左侧面板列出所有文件——点击某个文件即可在右侧查看其结构。

DOM 常驻内存，因此切换文件是即时的（不会重新解析）。

---

## 消除复杂的 ARXML 组织

ARXML 对机器友好，但对人脑来说是负担：它被埋在
`<AR-PACKAGES>`、`<ELEMENTS>`、`<CONTAINERS>`、`<PARAMETER-VALUES>`、`<DESC>`、
`<ADMIN-DATA>` …… 等包装层里，每层都增加一级嵌套。

本工具把这些纯结构包装层**扁平化**，展示逻辑树：

- 包装层（没有 `SHORT-NAME` 的元素）被折叠，其子节点上浮一级；
- 每个节点用 `SHORT-NAME`（或文本值）作标签，**真实标签**显示在第二列；
- 扁平化只影响显示——底层 DOM 仍保留完整结构，随时可右键
  **Detail Structure** 查看可读 dump。

结果是一棵紧凑、可读的树，且仍然符合 AUTOSAR 的“路径”模型（路径由
`SHORT-NAME` 拼接而成）。

---

## 搜索与过滤

使用顶部搜索框：

| 输入                 | 行为                                                     |
|----------------------|----------------------------------------------------------|
| `file:<pattern>`     | 过滤**左侧文件列表**，显示文件名匹配的文件。             |
| *(其它任意文本)*     | **内容搜索**：搜索所有已加载 ARXML 文件的文本。           |
| *(空)*               | 复位——重新显示所有文件。                                 |

内容搜索在**全部已加载的 parser** 上运行，匹配结果在独立的**结果窗口**里以
`文件名 → 路径` 列表展示。点击任意结果即可跳到对应文件和节点。

---

## 跳转到路径

- **Navigate to Reference**（右键 `…-REF` 节点）：沿引用路径查询 SQLite 索引，
  **跨文件**跳到目标文件/节点。
- **Back / Forward** 历史：`Alt+Left` / `Alt+Right` 在导航历史中前进/后退。
- 双击引用节点可在**完整路径**与缩略的 `…/short-name` 形式之间切换。

---

## 树节点右键菜单

右键结构树中的任意节点，有五个操作：

| 操作 | 作用 | 何时可用 |
|------|------|----------|
| **Navigate to Reference** | 沿引用（`…-REF` / 路径文本）查 SQLite 索引，跨文件跳到目标文件/节点。 | 节点是引用（文本含 `/`）。 |
| **Copy Path** | 复制节点的 AUTOSAR 路径（`/…/short-name`）到剪贴板。 | 始终。 |
| **Copy Content** | 复制节点的完整文本内容（如 `VALUE` 或引用路径）到剪贴板。 | 有文本的叶子节点。 |
| **Detail Structure** | 弹出窗口，显示所选节点结构的可读 dump。 | 始终。 |
| **Collect Config** | 收集所选节点下所有配置参数（`key/value`，会扁平化整棵子树），以 `参数 = 值` 列表在窗口中显示。 | 始终。 |

---

## 其它便利

- 节点着色：命名元素、容器、UUID 叶子、引用、普通叶子。
- 鼠标悬停在**十进制整数**单元格上时显示**十六进制**。
- 文件切换即时（DOM 缓存在内存）。

---

## 工作原理

```
open folder
  └─ 递归收集 *.arxml
       └─ 解析 → DOM（QDomDocument），按文件缓存
            ├─ 建索引 → SQLite（.index.db）   ← 支撑引用跳转
            └─ 建树 → 扁平化结构树（点击文件时）

search box
  ├─ file:<pattern>  → 过滤文件列表
  └─ <content>       → 对全部已缓存 DOM 调 searchContent() → 结果窗口 → 跳转
```

技术栈：**C++17**、**Qt 6**（Widgets、Xml、Sql）、**CMake**。

---

## 从源码构建

### 依赖

- CMake ≥ 3.16
- C++17 编译器
- Qt 6（模块：`Core`、`Sql`、`Xml`、`Widgets`）及 SQLite 驱动

### Linux

```bash
# 以 Debian/Ubuntu 为例
sudo apt install qt6-base-dev libqt6sql6-sqlite cmake build-essential

./build.sh          # cmake -B build -S . && cmake --build build
./run.sh            # 运行 ./build/ArxmlViewerPro
```

### Windows

用 MSYS2（MinGW64）+ Qt6 包（`qt6-base`、`cmake`、`ninja`）构建——具体步骤见
`.github/workflows/build.yml`。发布产物（Linux AppImage、Windows zip）由 GitHub
Actions 在推送 `v*` tag 时生成。

---

## 项目结构

```
src/
  main.cpp
  arxmlparser.{h,cpp}     # DOM 解析、路径查找、可读 dump、内容搜索
  arxmldatabase.{h,cpp}   # SQLite 索引（elements、indexed_files）
  arxmlutils.{h,cpp}      # 递归收集 *.arxml
  ui/
    mainwindow.{h,cpp,ui} # UI：文件列表、结构树、搜索、导航
    arxmlcolors.h         # 节点配色
    style.qss             # 样式表
```

---

## 路线图 / 待办

- [ ] **将更多配置值存入 DB** —— 索引更多参数，让搜索/过滤走数据库而非 DOM。
- [ ] **修改配置值** —— 就地编辑 `VALUE` 并保存 ARXML。
- [ ] 增量索引（按 `mtime` 跳过未改动的文件）。
- [ ] 内容搜索结果分组 / 分页（应对超大结果集）。

---

## 许可证

待定。
