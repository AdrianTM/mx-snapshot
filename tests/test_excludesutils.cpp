/**********************************************************************
 * test_excludesutils.cpp
 **********************************************************************
 * Copyright (C) 2026 MX Authors
 *
 * This is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 **********************************************************************/
#include <QtTest/QtTest>

#include "excludesutils.h"

class TestExcludesUtils : public QObject
{
    Q_OBJECT

    static bool writeFile(const QString &path, const QByteArray &data, qint64 modified = 1000000000)
    {
        QFile file(path);
        return file.open(QIODevice::WriteOnly) && file.write(data) == data.size() && file.flush()
            && file.setFileTime(QDateTime::fromSecsSinceEpoch(modified), QFileDevice::FileModificationTime);
    }

    static QByteArray readFile(const QString &path)
    {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

private slots:
    void promptRequiresNewerAndDifferentDefaults()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QString custom = temp.filePath("custom excludes");
        const QString source = temp.filePath("default excludes");
        QString diff;
        QVERIFY(writeFile(custom, "/home/user/private\n", 1000000000));
        QVERIFY(writeFile(source, "/var/cache\n", 1000000000));
        QVERIFY(!ExcludesUtils::isSourceExcludesNewer(custom, source, diff));
        QVERIFY(writeFile(source, "/home/user/private\n", 1000000100));
        QVERIFY(!ExcludesUtils::isSourceExcludesNewer(custom, source, diff));
        QVERIFY(writeFile(source, "/var/cache\n", 1000000100));
        QVERIFY(ExcludesUtils::isSourceExcludesNewer(custom, source, diff));
        QVERIFY(diff.contains("\n-/home/user/private\n"));
        QVERIFY(diff.contains("\n+/var/cache\n"));

        QVERIFY(ExcludesUtils::touchExcludesTimestamp(custom));
        QVERIFY(!ExcludesUtils::isSourceExcludesNewer(custom, source, diff));
        QCOMPARE(readFile(custom), QByteArray("/home/user/private\n"));
    }

    void resetBacksUpCustomRulesBeforeReplacingThem()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QString custom = temp.filePath("user/excludes");
        const QString source = temp.filePath("defaults");
        const QByteArray original("/home/user/private\n");
        QVERIFY(writeFile(source, original));
        QVERIFY(ExcludesUtils::resetCustomExcludes(custom, source));
        QCOMPARE(readFile(custom), original);

        QVERIFY(!ExcludesUtils::resetCustomExcludes(custom, temp.filePath("missing")));
        QCOMPARE(readFile(custom), original);
        QDir directory(temp.filePath("user"));
        QVERIFY(directory.entryList({"excludes.*"}, QDir::Files).isEmpty());

        const QByteArray replacement = QByteArray("/var/cache\n").repeated(7000) + "/last-rule\n";
        QVERIFY(writeFile(source, replacement));
        QVERIFY(ExcludesUtils::resetCustomExcludes(custom, source));
        QCOMPARE(readFile(custom), replacement);
        const auto backups = directory.entryList({"excludes.*"}, QDir::Files);
        QCOMPARE(backups.size(), 1);
        QCOMPARE(readFile(directory.filePath(backups.first())), original);
    }
};

QTEST_GUILESS_MAIN(TestExcludesUtils)
#include "test_excludesutils.moc"
