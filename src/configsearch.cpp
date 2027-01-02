#include "configsearch.h"
#include "arxmlparser.h"

#include <QHash>
#include <QSet>
#include <QRegularExpression>

QString applyTransform(const QString &s, const KeywordTransform &t)
{
    switch (t.kind) {
    case KeywordTransform::Kind::None:         return s;
    case KeywordTransform::Kind::LastSegment:  return s.section('/', -1);
    case KeywordTransform::Kind::FirstSegment: return s.section('/', 0, 0);
    case KeywordTransform::Kind::SegmentRange: return s.section('/', t.from, t.to);
    case KeywordTransform::Kind::AfterToken: {
        const qsizetype i = s.indexOf(t.arg);
        return i < 0 ? s : s.mid(i + t.arg.size());
    }
    case KeywordTransform::Kind::BeforeToken: {
        const qsizetype i = s.indexOf(t.arg);
        return i < 0 ? s : s.left(i);
    }
    case KeywordTransform::Kind::Regex: {
        const QRegularExpression re(t.arg);
        const auto m = re.match(s);
        return m.hasMatch() ? m.captured(t.group) : QString();
    }
    }
    return s;
}

QString fieldOf(const ConfigRecord &r, FieldSource f)
{
    switch (f) {
    case FieldSource::Tag:   return r.tag;
    case FieldSource::Key:   return r.key;
    case FieldSource::Value: return r.value;
    }
    return {};
}

namespace {

QList<ConfigRecord> runStep(const QList<ConfigRecord> &cur,
                            const SearchStep &st,
                            int stepIdx,
                            const ParserFinder &findParser)
{
    QList<ConfigRecord> out;
    QSet<QString> seen;

    auto collectAt = [&](ArxmlParser *p, const QString &path, const QString &via) {
        QList<ConfigRecord> recs;
        const QStringList kv = p->collectKeyValueByPathWithFilter(
            path, st.tagFilter, st.keyFilter, st.valFilter);
        for (int i = 0; i + 2 < kv.size(); i += 3) {
            ConfigRecord rec;
            rec.filePath   = p->filePath();
            rec.path       = path;
            rec.tag        = kv[i];
            rec.key        = kv[i + 1];
            rec.value      = kv[i + 2];
            rec.viaKeyword = via;
            rec.step       = stepIdx;
            recs.append(rec);
        }
        return recs;
    };

    for (const ConfigRecord &r : cur) {
        ArxmlParser *p = findParser(st.fileKeyword);
        if (!p)
            continue;

        // Path 决定取上一记录的哪个字段：Value / Key / Path / 字面文本
        QString v;
        if (st.pathSpec == "Value")      v = r.value.trimmed();
        else if (st.pathSpec == "Key")   v = r.key.trimmed();
        else if (st.pathSpec == "Path")  v = r.path.trimmed();
        else                             v = st.pathSpec.trimmed();

        QList<ConfigRecord> recs;

        if (st.mode == StepMode::Search) {
            // Search：v 当关键字 → searchContent 产出 path（给下一步用）
            if (v.isEmpty())
                continue;
            for (const QString &hit : p->searchContent(v)) {
                ConfigRecord rec;
                rec.filePath   = p->filePath();
                rec.path       = hit;
                rec.viaKeyword = v;
                rec.step       = stepIdx;
                recs.append(rec);
            }
        } else {
            // Config：v 当路径（可经 transform 裁剪）→ 在该 path 下 collect
            const QString path = applyTransform(v, st.transform).trimmed();
            if (path.isEmpty())
                continue;
            recs = collectAt(p, path, path);
        }

        for (const ConfigRecord &rec : recs) {
            const QString sig = rec.filePath + '\n' + rec.path + '\n' + rec.tag
                              + '\n' + rec.key + '\n' + rec.value;
            if (seen.contains(sig))
                continue;
            seen.insert(sig);
            out.append(rec);
        }
    }
    return out;
}

} // namespace

QList<ConfigRecord> runChain(QList<ConfigRecord> seed,
                             const QList<SearchStep> &steps,
                             const ParserFinder &findParser)
{
    QList<ConfigRecord> all = seed;
    QList<ConfigRecord> cur = seed;

    for (int s = 0; s < steps.size() && !cur.isEmpty(); ++s) {
        if (!steps[s].enabled)
            continue;
        const QList<ConfigRecord> next = runStep(cur, steps[s], s + 1, findParser);
        all += next;
        cur = next;
    }
    return all;
}
