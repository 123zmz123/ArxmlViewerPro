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

右键结构树中的任意节点，有六个操作：

| 操作 | 作用 | 何时可用 |
|------|------|----------|
| **Navigate to Reference** | 沿引用（`…-REF` / 路径文本）查 SQLite 索引，跨文件跳到目标文件/节点。 | 节点是引用（文本含 `/`）。 |
| **Copy Path** | 复制节点的 AUTOSAR 路径（`/…/short-name`）到剪贴板。 | 始终。 |
| **Copy Content** | 复制节点的完整文本内容（如 `VALUE` 或引用路径）到剪贴板。 | 有文本的叶子节点。 |
| **Detail Structure** | 弹出窗口，显示所选节点结构的可读 dump。 | 始终。 |
| **Collect Config** | 收集所选节点下所有配置参数（`key/value`，会扁平化整棵子树），以 `参数 = 值` 列表在窗口中显示。 | 始终。 |
| **ChainSearch (use as seed)** | 把该节点填进 Chain Search 面板的 **Seed File** / **Seed Path** 并打开面板。 | 始终。 |

---

## Chain Search（Insight 链式搜索）

Chain Search 沿 ARXML 引用跨文件追一条“链”：从**种子节点**出发，每一步从上一
步产出的记录里取出 `value` / `key` / `path`，要么做一次内容搜索，要么在某个路径下
收集配置参数。整条链用一个小文本 DSL 描述，命名的链可以存在 exe 同目录的
`advancedSearch.txt` 里复用。

### 打开方式

- 标题栏 **Insight ▾ → Chain Search** 切换右侧的 **Chain Search** 停靠面板；
- 右键结构树节点 → **ChainSearch (use as seed)**：自动填入 **Seed File** /
  **Seed Path** 并打开面板。

### Seed（种子）

| 字段 | 含义 |
|------|------|
| **Seed File** | ARXML 文件路径的子串——取第一个匹配的已加载文件（如 `icsp_mepa_cnf`）。 |
| **Seed Path** | 起始节点的 AUTOSAR 路径（如 `/Continental_08/.../CanTransmit`）。 |
| **Tag F** | 可选的 tag 过滤，`;` 分隔；收集种子参数时生效。 |
| **Key F** | 可选的 key 过滤，`;` 分隔。 |
| **Val F** | 可选的 value 过滤，`;` 分隔。 |

点 **Run** 时先收集 **Seed Path** 下的所有 `key/value` 参数，作为 **Step 0**
记录（`tag`、`key`、`value`）。

### Steps（一行一步）

```
file=<kw> mode=config|search path=value|key|path|<literal> [kf=a,b] [vf=a,b] [transform=None|LastSegment|FirstSegment]
```

| 词法 | 含义 |
|------|------|
| `file=` | **必填**。文件关键字——取第一个路径包含它的已加载文件作为本步目标。 |
| `mode=` | `config`（默认）：把取到的值当**路径**，在其下收集 `key/value` 参数（受 `kf`/`vf` 过滤）。`search`：把取到的值当**内容搜索关键字**，跑 `searchContent()`，产出匹配的**路径**（作为下一步输入）。 |
| `path=` | 从上一阶段每条记录里取什么：`value`（默认）、`key`、`path`；都不是则当**字面字符串**。 |
| `kf=` | 逗号分隔的 key 过滤（只保留匹配的参数）。 |
| `vf=` | 逗号分隔的 value 过滤。 |
| `transform=` | 仅 `config` 模式：把取到的字符串裁剪后再当路径——`None`（默认）、`LastSegment`（最后一个 `/` 之后）、`FirstSegment`（第一个 `/` 之前）。 |

- `#` 起注释；空行忽略；
- 语法错误（缺 `file=`、未知 token、`mode` / `transform` 非法）会弹窗并给出**行号**。

每一步吃上一步的记录（每步内部去重）；某一步没有产出时，链自动结束。

### 结果

结果按 step 分组（`Step 0` = 种子，`Step 1…N` = 各步）。每个 `文件 -> 路径`
分组里，匹配的参数以缩进的 `key = value` 形式列在下面。点击**文件名**链接可跳到
主窗口对应文件/节点。Steps 与 Results 之间是可拖动的竖向分割条。

### advancedSearch.txt（命名搜索）

`advancedSearch.txt` 从 **exe 所在目录**读取（`QCoreApplication::applicationDirPath()`；
不存在时自动建空文件）。**Search** 下拉框列出其中的定义；选中某个会**重新读盘**并
把该定义的正文载入 Steps 编辑器。

```
pdur_down_search:
seedKeyFilter=PduRDestPduRef
file=canif_canif_ecuc mode=search path=value
file=canif_canif_ecuc mode=config path=path kf=CanIfTxPduBufferRef
file=canif_canif_ecuc mode=config path=value kf=CanIfBufferHthRef
file=canif_canif_ecuc mode=config path=value kf=CanIfHthIdSymRef
file=can_can_ecuc mode=config path=value
```

- 以 `:` 结尾（且不含 `=`）的行是一个新定义的名字，后面的行是它的正文（直到下一个
  `name:`）；
- 可选的 `seedTagFilter=` / `seedKeyFilter=` / `seedValFilter=` 行**保留在 Steps 正文里**
  （可见、可直接编辑），同时镜像到 **Tag F / Key F / Val F** 输入框；改任意一边都会同步，
  Run / Save 以正文为准读这些过滤；
- **Save** 按钮：把当前选中的定义（Steps 正文，含其中的 `seed*Filter=` 行）写回
  `advancedSearch.txt`，Run 按钮旁会短暂显示 `Saved: <name>`；
- **New Search** 按钮：输入名字，把当前编辑器内容存成一条新定义（同名则覆盖）并刷新
  下拉框；
- 改了 Steps / 过滤框后直接切换下拉框，会弹 **Save / Discard / Cancel** 询问
  （选 Cancel 则保持原定义选中）。

上面例子（`pdur_down_search`）：种子节点的 `PduRDestPduRef` 值是一个引用路径 →
第 1 步在 CanIf ECUC 文件里搜这个值拿到实际路径 → 后续步骤用 `path` / `value` 顺着
`CanIfTxPduBufferRef`、`CanIfBufferHthRef`、`CanIfHthIdSymRef` 往下追 → 最后一步在
CAN ECUC 文件里收集参数。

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

chain search (Insight)
  种子节点 → 在 Seed Path 下收集配置 → Step 0 记录
  每步：file= + mode= + path=（value/key/path）→ searchContent | 收集配置
  命名链：advancedSearch.txt（exe 同目录）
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
  configsearch.{h,cpp}    # 链式搜索引擎：步骤、过滤、变换
  resources.qrc           # 图标 + 样式表资源
  ui/
    mainwindow.{h,cpp,ui}       # UI：文件列表、结构树、搜索、导航
    chainsearchpanel.{h,cpp}    # Chain Search 停靠面板（Insight）
    arxmlcolors.h               # 节点配色
    icon2.png                   # 应用图标
    style.qss                   # 样式表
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
