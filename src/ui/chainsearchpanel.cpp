#include "chainsearchpanel.h"
#include "../arxmlparser.h"

#include <QComboBox>
#include <QCoreApplication>
#include <QFile>
#include <QInputDialog>
#include <QSignalBlocker>

#include <QFileInfo>
#include <QFont>
#include <QGridLayout>
#include <QHash>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMap>
#include <QMessageBox>
#include <QPair>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSplitter>
#include <QTextBrowser>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

ChainSearchPanel::ChainSearchPanel(ParserFinder findParser,
                           std::function<void(const QString &, const QString &)> navigate,
                           QWidget *parent)
    : QWidget(parent)
    , m_findParser(std::move(findParser))
    , m_navigate(std::move(navigate))
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(6, 6, 6, 6);
    root->setSpacing(4);

    // ---- Seed ----
    m_seedFile = new QLineEdit(this); m_seedFile->setPlaceholderText("e.g. icsp_mepa_cnf");
    m_seedPath = new QLineEdit(this); m_seedPath->setPlaceholderText("e.g. /Continental_08/.../CanTransmit");
    m_seedTagF = new QLineEdit(this); m_seedTagF->setPlaceholderText("tag filter (; separated)");
    m_seedKeyF = new QLineEdit(this); m_seedKeyF->setPlaceholderText("key filter (; separated)");
    m_seedValF = new QLineEdit(this); m_seedValF->setPlaceholderText("value filter (; separated)");

    auto *seedGrid = new QGridLayout();
    seedGrid->addWidget(new QLabel("Seed File:", this), 0, 0);
    seedGrid->addWidget(m_seedFile, 0, 1);
    seedGrid->addWidget(new QLabel("Seed Path:", this), 0, 2);
    seedGrid->addWidget(m_seedPath, 0, 3);
    seedGrid->addWidget(new QLabel("Tag F:", this), 1, 0);
    seedGrid->addWidget(m_seedTagF, 1, 1);
    seedGrid->addWidget(new QLabel("Key F:", this), 1, 2);
    seedGrid->addWidget(m_seedKeyF, 1, 3);
    seedGrid->addWidget(new QLabel("Val F:", this), 1, 4);
    seedGrid->addWidget(m_seedValF, 1, 5);
    seedGrid->setColumnStretch(1, 1);
    seedGrid->setColumnStretch(3, 1);
    seedGrid->setColumnStretch(5, 1);
    root->addLayout(seedGrid);

    // ---- Steps(text) + Results in a vertical splitter ----
    auto *splitter = new QSplitter(Qt::Vertical, this);

    auto *stepsBox = new QWidget(splitter);
    auto *stepsLay = new QVBoxLayout(stepsBox);
    stepsLay->setContentsMargins(0, 0, 0, 0);
    stepsLay->setSpacing(4);
    auto *searchRow = new QHBoxLayout();
    searchRow->addWidget(new QLabel("Search:", stepsBox));
    m_searchCombo = new QComboBox(stepsBox);
    searchRow->addWidget(m_searchCombo, 1);
    auto *saveBtn = new QPushButton("Save", stepsBox);
    saveBtn->setToolTip("Save to " + QCoreApplication::applicationDirPath() + "/advancedSearch.txt");
    searchRow->addWidget(saveBtn);
    auto *newSearchBtn = new QPushButton("New Search", stepsBox);
    searchRow->addWidget(newSearchBtn);
    stepsLay->addLayout(searchRow);
    connect(m_searchCombo, &QComboBox::currentIndexChanged, this, &ChainSearchPanel::onSearchSelected);
    connect(saveBtn, &QPushButton::clicked, this, &ChainSearchPanel::onSaveSearch);
    connect(newSearchBtn, &QPushButton::clicked, this, &ChainSearchPanel::onNewSearch);

    stepsLay->addWidget(new QLabel(
        "Steps (one line each): file=<kw> mode=config|search path=value|key|path|<literal> [kf=..] [vf=..] [transform=None|LastSegment|FirstSegment]\n"
        "Seed filters (editable here too): seedTagFilter=.. seedKeyFilter=.. seedValFilter=..",
        stepsBox));

    m_stepsText = new QPlainTextEdit(stepsBox);
    m_stepsText->setPlaceholderText(
        "# one step per line, '#' starts a comment\n"
        "file=Mepa mode=search path=value\n"
        "file=... mode=config path=path kf=foo,bar vf=abc transform=LastSegment");
    {
        QFont mono("monospace");
        mono.setStyleHint(QFont::Monospace);
        m_stepsText->setFont(mono);
    }
    stepsLay->addWidget(m_stepsText, 1);

    // 手工编辑内容 → 标记“未保存”；seed 过滤框改动同步写回 Steps 正文里的 seed*Filter= 行
    connect(m_stepsText, &QPlainTextEdit::textChanged, this, [this]() { m_dirty = true; });
    connect(m_seedTagF, &QLineEdit::textEdited, this, [this]() { syncSeedFieldToText("seedTagFilter", m_seedTagF); m_dirty = true; });
    connect(m_seedKeyF, &QLineEdit::textEdited, this, [this]() { syncSeedFieldToText("seedKeyFilter", m_seedKeyF); m_dirty = true; });
    connect(m_seedValF, &QLineEdit::textEdited, this, [this]() { syncSeedFieldToText("seedValFilter", m_seedValF); m_dirty = true; });

    auto *btnRow = new QHBoxLayout();
    m_status = new QLabel(stepsBox);
    m_status->setStyleSheet("color: gray;");
    auto *runBtn = new QPushButton("Run", stepsBox);
    btnRow->addWidget(m_status);
    btnRow->addStretch();
    btnRow->addWidget(runBtn);
    stepsLay->addLayout(btnRow);
    splitter->addWidget(stepsBox);

    connect(runBtn, &QPushButton::clicked, this, &ChainSearchPanel::onRun);

    auto *resBox = new QWidget(splitter);
    auto *resLay = new QVBoxLayout(resBox);
    resLay->setContentsMargins(0, 0, 0, 0);
    resLay->setSpacing(4);
    resLay->addWidget(new QLabel("Results (click a file/path to navigate):", resBox));
    m_results = new QTextBrowser(resBox);
    m_results->setOpenLinks(false);
    connect(m_results, &QTextBrowser::anchorClicked, this, [this](const QUrl &u) {
        if (u.scheme() != QLatin1String("nav")) return;
        bool ok = false;
        const int idx = u.path().toInt(&ok);
        if (ok) onResultClicked(idx, 0);
    });
    resLay->addWidget(m_results, 1);
    splitter->addWidget(resBox);

    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 2);
    root->addWidget(splitter, 1);

    loadSearchDefs();
}

void ChainSearchPanel::setSeed(const QString &file, const QString &path)
{
    if (m_seedFile) m_seedFile->setText(file);
    if (m_seedPath) m_seedPath->setText(path);
}

QStringList ChainSearchPanel::splitFilters(const QString &text)
{
    QStringList out;
    const QStringList parts = text.split(';', Qt::SkipEmptyParts);
    for (const QString &p : parts) {
        const QString t = p.trimmed();
        if (!t.isEmpty())
            out.append(t);
    }
    return out;
}

static QStringList parseCsv(const QString &s)
{
    QStringList out;
    for (const QString &p : s.split(',', Qt::SkipEmptyParts)) {
        const QString t = p.trimmed();
        if (!t.isEmpty()) out.append(t);
    }
    return out;
}

bool ChainSearchPanel::parseStepsText(QList<SearchStep> &out, QString &error) const
{
    out.clear();
    if (!m_stepsText) return true;
    const QStringList lines = m_stepsText->toPlainText().split('\n');

    for (int ln = 0; ln < lines.size(); ++ln) {
        QString line = lines[ln];
        const int hash = line.indexOf('#');
        if (hash >= 0) line = line.left(hash);
        line = line.trimmed();
        if (line.isEmpty()) continue;

        // seed 过滤行（seedTagFilter=/seedKeyFilter=/seedValFilter=）不是 step：
        // 它们由 Tag F / Key F / Val F 输入框同步处理，这里整行跳过
        const QString lowerLine = line.toLower();
        if (lowerLine.startsWith("seedtagfilter=") || lowerLine.startsWith("seedkeyfilter=")
            || lowerLine.startsWith("seedvalfilter="))
            continue;

        SearchStep st;
        st.enabled = true;
        st.mode = StepMode::Config;
        st.pathSpec = "Value";
        bool hasFile = false;

        const QStringList toks = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        for (const QString &tok : toks) {
            const int eq = tok.indexOf('=');
            if (eq < 0) {
                error = QString("line %1: expected key=value, got '%2'").arg(ln + 1).arg(tok);
                return false;
            }
            const QString k = tok.left(eq).trimmed().toLower();
            const QString v = tok.mid(eq + 1).trimmed();
            if (k == "file") {
                st.fileKeyword = v;
                hasFile = !v.isEmpty();
            } else if (k == "mode") {
                const QString lv = v.toLower();
                if (lv == "search") st.mode = StepMode::Search;
                else if (lv == "config") st.mode = StepMode::Config;
                else { error = QString("line %1: bad mode '%2' (config/search)").arg(ln + 1).arg(v); return false; }
            } else if (k == "path") {
                const QString lv = v.toLower();
                if (lv == "value")     st.pathSpec = "Value";
                else if (lv == "key")  st.pathSpec = "Key";
                else if (lv == "path") st.pathSpec = "Path";
                else                    st.pathSpec = v;   // 字面路径
            } else if (k == "kf") {
                st.keyFilter = parseCsv(v);
            } else if (k == "vf") {
                st.valFilter = parseCsv(v);
            } else if (k == "transform") {
                const QString lv = v.toLower();
                if (lv == "none") st.transform.kind = KeywordTransform::Kind::None;
                else if (lv == "lastsegment") st.transform.kind = KeywordTransform::Kind::LastSegment;
                else if (lv == "firstsegment") st.transform.kind = KeywordTransform::Kind::FirstSegment;
                else { error = QString("line %1: bad transform '%2' (None/LastSegment/FirstSegment)").arg(ln + 1).arg(v); return false; }
            } else if (k == "seedtagfilter" || k == "seedkeyfilter" || k == "seedvalfilter") {
                // seed 过滤行：由 Tag F / Key F / Val F 输入框同步处理，steps 解析忽略
            } else {
                error = QString("line %1: unknown token '%2'").arg(ln + 1).arg(k);
                return false;
            }
        }
        if (!hasFile) {
            error = QString("line %1: missing file=").arg(ln + 1);
            return false;
        }
        out.append(st);
    }
    return true;
}

void ChainSearchPanel::onRun()
{
    if (!m_findParser) return;

    const QString seedFile = m_seedFile->text().trimmed();
    const QString seedPath = m_seedPath->text().trimmed();
    if (seedFile.isEmpty() || seedPath.isEmpty()) {
        QMessageBox::warning(this, "Chain Search", "Seed file / path required.");
        return;
    }
    ArxmlParser *sp = m_findParser(seedFile);
    if (!sp) {
        QMessageBox::warning(this, "Chain Search", "Seed file not found:\n" + seedFile);
        return;
    }

    QList<SearchStep> steps;
    QString err;
    if (!parseStepsText(steps, err)) {
        QMessageBox::warning(this, "Chain Search", "Steps config error:\n" + err);
        return;
    }

    syncSeedFieldsFromText();	// Steps 正文为准：刷新 Tag F / Key F / Val F

    const QStringList tagF = splitFilters(m_seedTagF->text());
    const QStringList keyF = splitFilters(m_seedKeyF->text());
    const QStringList valF = splitFilters(m_seedValF->text());

    QList<ConfigRecord> seed;
    const QStringList kv = sp->collectKeyValueByPathWithFilter(seedPath, tagF, keyF, valF);
    for (int i = 0; i + 2 < kv.size(); i += 3) {
        ConfigRecord rec;
        rec.filePath = sp->filePath();
        rec.path     = seedPath;
        rec.tag      = kv[i];
        rec.key      = kv[i + 1];
        rec.value    = kv[i + 2];
        rec.step     = 0;
        seed.append(rec);
    }

    const QList<ConfigRecord> results = runChain(seed, steps, m_findParser);
    m_records = results;

    // 文本输出：按 step 分组；每个 (文件+path) 每组只显示一次，下面列 key=value
    struct Group { QString filePath, path; int idx = 0; QList<QPair<QString, QString>> kvs; };
    QMap<int, QList<Group>> outByStep;
    QMap<int, QHash<QString, int>> outGroupIdx;

    for (int i = 0; i < results.size(); ++i) {
        const ConfigRecord &rec = results[i];
        const QString gk = rec.filePath + '\n' + rec.path;
        QList<Group> &lst = outByStep[rec.step];
        QHash<QString, int> &gm = outGroupIdx[rec.step];
        int gi;
        if (gm.contains(gk)) {
            gi = gm.value(gk);
        } else {
            gi = lst.size();
            gm.insert(gk, gi);
            Group g; g.filePath = rec.filePath; g.path = rec.path; g.idx = i;
            lst.append(g);
        }
        if (!rec.key.isEmpty() || !rec.value.isEmpty())
            lst[gi].kvs.append({ rec.key.section('/', -1), rec.value });
    }

    QString html;
    for (auto it = outByStep.constBegin(); it != outByStep.constEnd(); ++it) {
        html += QString("<p style='margin:0 0 8px 0'><b>Step %1</b><br>").arg(it.key());
        for (const Group &g : it.value()) {
            const QString fname = QFileInfo(g.filePath).fileName().toHtmlEscaped();
            const QString href  = QStringLiteral("nav:%1").arg(g.idx);
            html += QString("<a href='%1'>%2</a> -> %3<br>")
                        .arg(href, fname, g.path.toHtmlEscaped());
            for (const auto &kv2 : g.kvs) {
                html += QString("&nbsp;&nbsp;&nbsp;&nbsp;%1 = %2<br>")
                            .arg(kv2.first.toHtmlEscaped(), kv2.second.toHtmlEscaped());
            }
        }
        html += "</p>";
    }
    if (html.isEmpty())
        html = "(no result)";
    m_results->setHtml(html);
}

void ChainSearchPanel::onResultClicked(int row, int col)
{
    Q_UNUSED(col);
    if (row < 0 || row >= m_records.size())
        return;
    if (m_navigate)
        m_navigate(m_records[row].filePath, m_records[row].path);
}

// ===== advancedSearch.txt (运行目录 = exe 所在目录) =====
void ChainSearchPanel::readDefsFromFile()
{
    m_defs.clear();
    const QString path = QCoreApplication::applicationDirPath() + "/advancedSearch.txt";

    QFile f(path);
    if (f.open(QIODevice::ReadOnly)) {
        const QString all = QString::fromUtf8(f.readAll());
        f.close();

        QString curName, curBody;
        auto flush = [&]() {
            if (!curName.isEmpty())
                m_defs.append({ curName, curBody.trimmed() });
            curName.clear();
            curBody.clear();
        };
        for (const QString &raw : all.split('\n')) {
            const QString line = raw.trimmed();
            if (!line.isEmpty() && !line.startsWith('#') && line.endsWith(':') && !line.contains('=')) {
                flush();
                curName = line.left(line.size() - 1).trimmed();
            } else if (!curName.isEmpty()) {
                curBody += raw + "\n";
            }
        }
        flush();
    } else {
        QFile cf(path);
        if (cf.open(QIODevice::WriteOnly))
            cf.close();
    }
}

void ChainSearchPanel::refreshCombo(const QString &selectName)
{
    if (!m_searchCombo)
        return;
    const QSignalBlocker b(m_searchCombo);
    m_searchCombo->clear();
    for (const auto &d : m_defs)
        m_searchCombo->addItem(d.first);
    int idx = selectName.isEmpty() ? -1 : m_searchCombo->findText(selectName);
    if (idx < 0 && !m_defs.isEmpty())
        idx = 0;
    m_searchCombo->setCurrentIndex(idx);
}

void ChainSearchPanel::applyDefBody(const QString &body)
{
    if (m_seedTagF) m_seedTagF->clear();
    if (m_seedKeyF) m_seedKeyF->clear();
    if (m_seedValF) m_seedValF->clear();

    // seed*Filter= 行也留在正文里（可见、可直接编辑），同时回填到 Tag F / Key F / Val F
    for (const QString &raw : body.split('\n')) {
        const QString line = raw.trimmed();
        const int eq = line.indexOf('=');
        if (eq > 0 && !line.startsWith('#')) {
            const QString k = line.left(eq).trimmed().toLower();
            const QString v = line.mid(eq + 1).trimmed();
            if (k == "seedkeyfilter")      { if (m_seedKeyF) m_seedKeyF->setText(v); }
            else if (k == "seedvalfilter") { if (m_seedValF) m_seedValF->setText(v); }
            else if (k == "seedtagfilter") { if (m_seedTagF) m_seedTagF->setText(v); }
        }
    }
    if (m_stepsText)
        m_stepsText->setPlainText(body.trimmed());   // 整段正文原样显示（含 seed 过滤行）

    m_dirty = false;                 // 刚载入，不算未保存修改
}

void ChainSearchPanel::loadSearchDefs()
{
    readDefsFromFile();
    refreshCombo(QString());
    if (!m_defs.isEmpty()) {
        applyDefBody(m_defs.first().second);
        m_currentDef = m_defs.first().first;
    }
}

bool ChainSearchPanel::saveSearchDefs()
{
    const QString path = QCoreApplication::applicationDirPath() + "/advancedSearch.txt";
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, "Chain Search", "Cannot write:\n" + path);
        return false;
    }
    QString out;
    for (const auto &d : m_defs) {
        out += d.first + ":\n";
        out += d.second.trimmed() + "\n\n";
    }
    f.write(out.toUtf8());
    f.close();
    return true;
}

// Tag F / Key F / Val F → 同步 Steps 正文里的 seedXxxFilter= 行
void ChainSearchPanel::syncSeedFieldToText(const QString &key, QLineEdit *edit)
{
    if (!m_stepsText || !edit)
        return;

    const QString value = edit->text().trimmed();
    QStringList lines = m_stepsText->toPlainText().split('\n');

    int found = -1;
    for (int i = 0; i < lines.size(); ++i) {
        const QString t = lines[i].trimmed();
        const int eq = t.indexOf('=');
        if (eq > 0 && t.left(eq).trimmed().compare(key, Qt::CaseInsensitive) == 0) {
            found = i;
            break;
        }
    }

    if (found >= 0) {
        if (value.isEmpty())
            lines.removeAt(found);
        else
            lines[found] = QString("%1=%2").arg(key, value);
    } else if (!value.isEmpty()) {
        lines.prepend(QString("%1=%2").arg(key, value));
    } else {
        return;                       // 正文里没有、输入框也是空 → 无需改动
    }
    m_stepsText->setPlainText(lines.join('\n').trimmed());
}

// Steps 正文里的 seedXxxFilter= 行 → 刷新 Tag F / Key F / Val F（正文为准）
void ChainSearchPanel::syncSeedFieldsFromText()
{
    if (!m_stepsText)
        return;

    QString tag, key, val;
    for (const QString &raw : m_stepsText->toPlainText().split('\n')) {
        const QString t = raw.trimmed();
        if (t.startsWith('#'))
            continue;
        const int eq = t.indexOf('=');
        if (eq <= 0)
            continue;
        const QString k = t.left(eq).trimmed().toLower();
        const QString v = t.mid(eq + 1).trimmed();
        if (k == "seedtagfilter")      tag = v;
        else if (k == "seedkeyfilter") key = v;
        else if (k == "seedvalfilter") val = v;
    }
    if (m_seedTagF) m_seedTagF->setText(tag);
    if (m_seedKeyF) m_seedKeyF->setText(key);
    if (m_seedValF) m_seedValF->setText(val);
}

// 当前编辑器内容就是定义正文（seed 过滤行也在里面）；保存前同步一下输入框显示
QString ChainSearchPanel::composeDefBody()
{
    syncSeedFieldsFromText();
    return m_stepsText ? m_stepsText->toPlainText().trimmed() : QString();
}

// 覆盖保存到指定名字的定义
bool ChainSearchPanel::saveCurrentDef(const QString &name)
{
    if (name.isEmpty())
        return false;

    const QString body = composeDefBody();
    if (body.isEmpty()) {
        QMessageBox::warning(this, "Chain Search", "Steps content is empty.");
        return false;
    }

    readDefsFromFile();            // 先同步磁盘，避免覆盖外部改动

    bool found = false;
    for (auto &d : m_defs) {
        if (d.first == name) { d.second = body; found = true; break; }
    }
    if (!found)
        m_defs.append({ name, body });

    if (!saveSearchDefs())
        return false;

    refreshCombo(name);
    m_currentDef = name;
    m_dirty = false;

    if (m_status) {
        m_status->setText(QString("Saved: %1").arg(name));
        QTimer::singleShot(2500, this, [this]() { if (m_status) m_status->clear(); });
    }
    return true;
}

void ChainSearchPanel::onSaveSearch()
{
    const QString name = m_searchCombo ? m_searchCombo->currentText().trimmed() : QString();
    if (name.isEmpty()) {          // 还没选中任何定义 → 等价于新建
        onNewSearch();
        return;
    }
    saveCurrentDef(name);
}

void ChainSearchPanel::onSearchSelected(int idx)
{
    if (idx < 0)
        return;
    const QString name = m_searchCombo ? m_searchCombo->itemText(idx) : QString();

    // 有未保存修改时先询问：保存 / 丢弃 / 取消
    if (m_dirty && !m_currentDef.isEmpty()) {
        QMessageBox mb(this);
        mb.setIcon(QMessageBox::Question);
        mb.setWindowTitle("Chain Search");
        mb.setText(QString("'%1' has unsaved changes.\nSave before switching to '%2'?")
                       .arg(m_currentDef, name));
        QPushButton *saveBtn = mb.addButton("Save", QMessageBox::AcceptRole);
        mb.addButton("Discard", QMessageBox::DestructiveRole);
        QPushButton *cancelBtn = mb.addButton(QMessageBox::Cancel);
        mb.setDefaultButton(saveBtn);
        mb.exec();

        if (mb.clickedButton() == cancelBtn) {
            const QSignalBlocker b(m_searchCombo);   // 取消切换：把下拉框选回原定义
            const int back = m_searchCombo->findText(m_currentDef);
            if (back >= 0)
                m_searchCombo->setCurrentIndex(back);
            return;
        }
        if (mb.clickedButton() == saveBtn)
            saveCurrentDef(m_currentDef);
        // Discard → 直接丢弃，继续切换
    }

    // 每次选择都重新读 advancedSearch.txt，反映外面改过的内容
    readDefsFromFile();
    refreshCombo(name);

    const QString sel = m_searchCombo ? m_searchCombo->currentText() : name;
    for (const auto &d : m_defs) {
        if (d.first == sel) {
            applyDefBody(d.second);
            m_currentDef = sel;
            break;
        }
    }
}

void ChainSearchPanel::onNewSearch()
{
    bool ok = false;
    const QString name = QInputDialog::getText(this, "New Search", "Name:",
                                               QLineEdit::Normal, QString(), &ok).trimmed();
    if (!ok || name.isEmpty())
        return;

    saveCurrentDef(name);          // 同名则覆盖
}
