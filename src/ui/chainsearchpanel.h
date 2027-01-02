#ifndef CHAINSEARCHPANEL_H
#define CHAINSEARCHPANEL_H

#include <QWidget>
#include <QList>
#include <QPair>
#include <QString>
#include <functional>
#include "../configsearch.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QTextBrowser;

class ChainSearchPanel : public QWidget
{
    Q_OBJECT
public:
    ChainSearchPanel(ParserFinder findParser,
                 std::function<void(const QString &file, const QString &path)> navigate,
                 QWidget *parent = nullptr);

    void setSeed(const QString &file, const QString &path);

private slots:
    void onRun();
    void onResultClicked(int row, int col);
    void onNewSearch();
    void onSaveSearch();
    void onSearchSelected(int idx);

private:
    bool parseStepsText(QList<SearchStep> &out, QString &error) const;
    static QStringList splitFilters(const QString &text);
    void readDefsFromFile();
    void refreshCombo(const QString &selectName);
    void applyDefBody(const QString &body);
    void loadSearchDefs();
    bool saveSearchDefs();
    void syncSeedFieldToText(const QString &key, QLineEdit *edit);
    void syncSeedFieldsFromText();
    QString composeDefBody();
    bool saveCurrentDef(const QString &name);

    ParserFinder m_findParser;
    std::function<void(const QString &, const QString &)> m_navigate;

    QLineEdit      *m_seedFile = nullptr;
    QLineEdit      *m_seedPath = nullptr;
    QLineEdit      *m_seedTagF = nullptr;
    QLineEdit      *m_seedKeyF = nullptr;
    QLineEdit      *m_seedValF = nullptr;

    QComboBox      *m_searchCombo = nullptr;
    QPlainTextEdit *m_stepsText   = nullptr;
    QTextBrowser   *m_results     = nullptr;
    QLabel         *m_status      = nullptr;

    QString m_currentDef;                    // name of the definition currently loaded
    bool    m_dirty = false;                 // editors changed since last load/save
    QList<QPair<QString, QString>> m_defs;   // name -> body (seed filters + steps)
    QList<ConfigRecord> m_records;
};

#endif // CHAINSEARCHPANEL_H
