#ifndef CONFIGSEARCH_H
#define CONFIGSEARCH_H

#include <QString>
#include <QStringList>
#include <QList>
#include <functional>

class ArxmlParser;

// 关键字取自记录的哪个字段
enum class FieldSource { Tag, Key, Value };

// 关键字裁剪/变换
struct KeywordTransform {
    enum class Kind {
        None,
        LastSegment,
        FirstSegment,
        SegmentRange,
        AfterToken,
        BeforeToken,
        Regex
    };
    Kind    kind  = Kind::None;
    QString arg;
    int     from  = 0;
    int     to    = -1;
    int     group = 1;
};

// 步骤类型：Config=收集配置；Search=只 searchContent 产出 path（给下一步当路径）
enum class StepMode { Config, Search };

// 一步搜索配置
struct SearchStep {
    bool             enabled     = true;
    StepMode         mode        = StepMode::Config;
    QString          fileKeyword;
    QString          pathSpec = "Value";          // 选择用上一步匹配记录的字段：Value / Key / Path
    KeywordTransform transform;                   // 仅 Config 模式对路径做裁剪
    QStringList      tagFilter;
    QStringList      keyFilter;
    QStringList      valFilter;
};

// 一条配置记录（带出处）
struct ConfigRecord {
    QString filePath;
    QString path;
    QString tag;
    QString key;
    QString value;
    QString viaKeyword;   // 触发该记录的搜索关键字
    int     step = 0;
};

// 由 MainWindow 注入：按文件关键字找 parser
using ParserFinder = std::function<ArxmlParser*(const QString &fileKeyword)>;

QString applyTransform(const QString &s, const KeywordTransform &t);
QString fieldOf(const ConfigRecord &r, FieldSource f);

// 跑整条链，返回 seed + 每步产出（Step 0 为 seed）
QList<ConfigRecord> runChain(QList<ConfigRecord> seed,
                             const QList<SearchStep> &steps,
                             const ParserFinder &findParser);

#endif // CONFIGSEARCH_H
