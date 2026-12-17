#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QSet>
#include <QStringList>
#include <QTest>

#ifndef ANT_WIDGETS_DIR
#error "ANT_WIDGETS_DIR must be defined by tests/CMakeLists.txt"
#endif

#ifndef ANT_TESTS_DIR
#error "ANT_TESTS_DIR must be defined by tests/CMakeLists.txt"
#endif

class TestAntCoverageInventory : public QObject
{
    Q_OBJECT

private slots:
    void publicWidgetHeadersAreInCoverageTests();
    void publicWidgetHeadersAreInBehaviorReliabilityTests();
    void qtCasingWidgetHeadersUseCanonicalNames();
    void qtCasingAliasesDoNotKeepLegacyTypeNames();
    void smokeEntryCountMatchesDocumentation();
};

namespace
{
QString readTextFile(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        return {};
    }
    return QString::fromUtf8(file.readAll());
}

QSet<QString> publicWidgetHeaders()
{
    const QSet<QString> aliasHeaders = {
        QStringLiteral("AntCalendarWidget"),
        QStringLiteral("AntComboBox"),
        QStringLiteral("AntDateEdit"),
        QStringLiteral("AntDoubleSpinBox"),
        QStringLiteral("AntLabel"),
        QStringLiteral("AntLineEdit"),
        QStringLiteral("AntListView"),
        QStringLiteral("AntListWidget"),
        QStringLiteral("AntMainWindow"),
        QStringLiteral("AntProgressBar"),
        QStringLiteral("AntPushButton"),
        QStringLiteral("AntRadioButton"),
        QStringLiteral("AntSpinBox"),
        QStringLiteral("AntTabWidget"),
        QStringLiteral("AntTableView"),
        QStringLiteral("AntTableWidget"),
        QStringLiteral("AntTimeEdit"),
        QStringLiteral("AntTreeView"),
        QStringLiteral("AntTreeWidget"),
    };
    QSet<QString> headers;
    const QDir widgetsDir(QStringLiteral(ANT_WIDGETS_DIR));
    const QFileInfoList files = widgetsDir.entryInfoList({QStringLiteral("Ant*.h")}, QDir::Files, QDir::Name);
    for (const QFileInfo& file : files)
    {
        const QString baseName = file.completeBaseName();
        if (file.fileName().endsWith(QStringLiteral("_p.h")) || baseName == QStringLiteral("AntSelectPopup")
            || aliasHeaders.contains(baseName))
        {
            continue;
        }
        headers.insert(baseName);
    }
    return headers;
}

QSet<QString> includedWidgetHeaders(const QString& fileName)
{
    const QString text = readTextFile(QStringLiteral(ANT_TESTS_DIR) + QLatin1Char('/') + fileName);
    QSet<QString> headers;

    QRegularExpression includePattern(QStringLiteral("[#]include\\s+\"widgets/(Ant[^\"]+)\\.h\""));
    QRegularExpressionMatchIterator it = includePattern.globalMatch(text);
    while (it.hasNext())
    {
        headers.insert(it.next().captured(1));
    }
    return headers;
}
} // namespace

void TestAntCoverageInventory::publicWidgetHeadersAreInCoverageTests()
{
    const QSet<QString> publicHeaders = publicWidgetHeaders();
    QVERIFY(!publicHeaders.isEmpty());

    // 权威控件清单（WidgetInventory.h）是公开控件头的单一来源：它必须
    // include 所有公开控件头。表驱动测试（MetaProperties/ThemeLifecycle/
    // ObjectTree/RenderSmoke/Accessibility）都从它派生控件集合，因此只需
    // 守护 WidgetInventory.h 一处即可防止清单漂移。
    const QSet<QString> inventoryHeaders = includedWidgetHeaders(QStringLiteral("WidgetInventory.h"));

    const QStringList missingInventory = (publicHeaders - inventoryHeaders).values();
    QCOMPARE(missingInventory, QStringList());

    // 表驱动测试必须引入权威清单，否则它们会各自维护一份已漂移的副本。
    const QSet<QString> coverageFiles = {
        QStringLiteral("TestAntObjectTree.cpp"),
        QStringLiteral("TestAntMetaProperties.cpp"),
        QStringLiteral("TestAntThemeLifecycle.cpp"),
        QStringLiteral("TestAntRenderSmoke.cpp"),
        QStringLiteral("TestAntAccessibility.cpp"),
    };
    for (const QString& fileName : coverageFiles)
    {
        const QString text = readTextFile(QStringLiteral(ANT_TESTS_DIR) + QLatin1Char('/') + fileName);
        QVERIFY2(text.contains(QStringLiteral("#include \"WidgetInventory.h\"")),
                 qPrintable(QStringLiteral("%1 must include the shared WidgetInventory.h").arg(fileName)));
    }
}

void TestAntCoverageInventory::publicWidgetHeadersAreInBehaviorReliabilityTests()
{
    const QSet<QString> publicHeaders = publicWidgetHeaders();
    QVERIFY(!publicHeaders.isEmpty());

    const QSet<QString> broadCoverageFiles = {
        QStringLiteral("TestAntCoverageInventory.cpp"),
        QStringLiteral("TestAntMetaProperties.cpp"),
        QStringLiteral("TestAntObjectTree.cpp"),
        QStringLiteral("TestAntRenderSmoke.cpp"),
        QStringLiteral("TestAntThemeLifecycle.cpp"),
        QStringLiteral("TestAntAccessibility.cpp"),
    };

    QSet<QString> behaviorHeaders;
    const QDir testsDir(QStringLiteral(ANT_TESTS_DIR));
    const QFileInfoList files = testsDir.entryInfoList({QStringLiteral("TestAnt*.cpp")}, QDir::Files, QDir::Name);
    for (const QFileInfo& file : files)
    {
        if (broadCoverageFiles.contains(file.fileName()))
        {
            continue;
        }
        behaviorHeaders.unite(includedWidgetHeaders(file.fileName()));
    }

    QStringList missingBehaviorCoverage = (publicHeaders - behaviorHeaders).values();
    missingBehaviorCoverage.sort();
    QCOMPARE(missingBehaviorCoverage, QStringList());
}

void TestAntCoverageInventory::qtCasingWidgetHeadersUseCanonicalNames()
{
    const QDir widgetsDir(QStringLiteral(ANT_WIDGETS_DIR));
    const QStringList headerNames = widgetsDir.entryList({QStringLiteral("Ant*.h")}, QDir::Files, QDir::Name);

    QVERIFY(headerNames.contains(QStringLiteral("AntCheckBox.h")));
    QVERIFY(headerNames.contains(QStringLiteral("AntToolTip.h")));
    QVERIFY(!headerNames.contains(QStringLiteral("AntCheckbox.h")));
    QVERIFY(!headerNames.contains(QStringLiteral("AntTooltip.h")));
}

void TestAntCoverageInventory::qtCasingAliasesDoNotKeepLegacyTypeNames()
{
    const QDir widgetsDir(QStringLiteral(ANT_WIDGETS_DIR));
    const QDir stylesDir(widgetsDir.absoluteFilePath(QStringLiteral("../styles")));
    const QHash<QString, QStringList> legacyNamesByHeader = {
        {widgetsDir.absoluteFilePath(QStringLiteral("AntCheckBox.h")), {QStringLiteral("AntCheckbox")}},
        {widgetsDir.absoluteFilePath(QStringLiteral("AntToolTip.h")), {QStringLiteral("AntTooltip")}},
        {stylesDir.absoluteFilePath(QStringLiteral("AntCheckBoxStyle.h")), {QStringLiteral("AntCheckboxStyle")}},
        {stylesDir.absoluteFilePath(QStringLiteral("AntToolTipStyle.h")), {QStringLiteral("AntTooltipStyle")}},
    };

    for (auto it = legacyNamesByHeader.cbegin(); it != legacyNamesByHeader.cend(); ++it)
    {
        const QString text = readTextFile(it.key());
        QVERIFY2(!text.isEmpty(), qPrintable(QStringLiteral("Could not read %1").arg(it.key())));
        for (const QString& legacyName : it.value())
        {
            QVERIFY2(!text.contains(legacyName),
                     qPrintable(QStringLiteral("%1 must not keep legacy type alias %2").arg(it.key(), legacyName)));
        }
    }
}

void TestAntCoverageInventory::smokeEntryCountMatchesDocumentation()
{
    // Count the entries in the CMake smoke list.
    const QString cmakeText = readTextFile(QStringLiteral(ANT_TESTS_DIR) + QLatin1Char('/') + QStringLiteral("CMakeLists.txt"));
    QVERIFY2(!cmakeText.isEmpty(), "Could not read tests/CMakeLists.txt");

    const QRegularExpression listPattern(QStringLiteral("set\\(ANT_WIDGET_SMOKE_TESTS([\\s\\S]*?)^\\s*\\)"),
                                        QRegularExpression::MultilineOption);
    const QRegularExpressionMatch listMatch = listPattern.match(cmakeText);
    QVERIFY2(listMatch.hasMatch(), "ANT_WIDGET_SMOKE_TESTS block not found in tests/CMakeLists.txt");

    QStringList entries;
    const QRegularExpression entryPattern(QStringLiteral("^[ \t]*\"(Ant[^\"]+)\\|"),
                                         QRegularExpression::MultilineOption);
    QRegularExpressionMatchIterator entryIt = entryPattern.globalMatch(listMatch.captured(1));
    while (entryIt.hasNext())
    {
        entries.append(entryIt.next().captured(1));
    }
    QVERIFY2(!entries.isEmpty(), "No smoke entries parsed from tests/CMakeLists.txt");

    // The documentation must declare the same count so numbers cannot drift.
    const QDir projectRoot(QDir(QStringLiteral(ANT_WIDGETS_DIR)).absoluteFilePath(QStringLiteral("../..")));
    const QString docText = readTextFile(projectRoot.absoluteFilePath(QStringLiteral("docs/reliability-coverage.md")));
    QVERIFY2(!docText.isEmpty(), "Could not read docs/reliability-coverage.md");

    const QRegularExpression docPattern(QStringLiteral("generates `([0-9]+)` `WidgetSmoke\\.<Type>` entries"));
    const QRegularExpressionMatch docMatch = docPattern.match(docText);
    QVERIFY2(docMatch.hasMatch(), "docs/reliability-coverage.md does not declare the smoke entry count");
    QCOMPARE(docMatch.captured(1).toInt(), entries.size());
}

QTEST_MAIN(TestAntCoverageInventory)
#include "TestAntCoverageInventory.moc"
