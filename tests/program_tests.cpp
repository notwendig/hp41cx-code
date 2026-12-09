/**
 * @file
 * @brief Regressionstests und Testhilfen: program tests.
 * @ingroup tests
 */
#include "ProgramText.h"
#include <QtTest/QtTest>

class ProgramTests : public QObject
{
	Q_OBJECT
  private slots:
	void commentsAndLineNumbers()
	{
		QString text = QString::fromUtf8("\xEF\xBB\xBF") +
					   "; Kommentar\n# Kommentar\n// Kommentar\nREM Kommentar\n"
					   "001 LBL \"SUM\" ; Label\n002 2 // Zahl\n003 ENTER # Stack\n004 3\n005 +\n006 END\n";
		QCOMPARE(compileProgramText(text), QByteArray::fromHex("c000f40053554d12831340c0000d"));
		QCOMPARE(compileProgramText("LBL \"C\"\n\"A;B//C#D\" ; Kommentar\nX#0?\nEND"),
				 QByteArray::fromHex("c000f20043f8413b422f2f43234463c0000d"));
	}
	void listingRoundTrip_data()
	{
		QTest::addColumn<QString>("text");
		QTest::newRow("arithmetic") << "LBL \"SUM\"\n2\nENTER\n3\n+\nEND";
		QTest::newRow("numbers") << "LBL \"N\"\n-12.5E-03\n1\n2\n+\nEND";
		QTest::newRow("branches")
			<< "LBL \"LOOP\"\nLBL 00\nRCL 01\nSTO 20\nISG IND X\nGTO 00\nXEQ a\nGTO IND 05\nXEQ IND X\nEND";
		QTest::newRow("alpha") << "LBL \"S\"\n\"HELLO\"\nAPPEND \"\\x01 \\\"\\\\\"\nPRA\nEND";
		QTest::newRow("xrom") << "LBL \"P\"\nPRX\nTIME\nALENG\nXROM 01,63\nEND";
		QTest::newRow("suffixes") << "LBL \"F\"\nSF 01\nCF IND 02\nFS?C 01\nX<> Y\nFIX 04\nTONE 05\nEND";
		QTest::newRow("multiple") << "LBL \"A\"\n2\nEND\nLBL \"B\"\n3\nEND";
	}
	void alignedCommentsAndLegacyLabels()
	{
		QString text = "    LBL'Fac      ALPHA global label\n"
					   "    STO 00       Store input\n"
					   "    1            Enter 1, lifting the stack\n"
					   "                                                                     X=1\n"
					   "    LBL 00       Local label\n"
					   "    RCL 00       Recall input\n"
					   "                                                                 Y=interim factorial\n"
					   "    *            Multiply\n"
					   "    DSE 00       Decrement and skip\n"
					   "    GTO 00       Repeat\n"
					   "    END          End program\n";
		QCOMPARE(compileProgramText(text), QByteArray::fromHex("c000f40046414330110120429700b100c0000d"));
		QCOMPARE(compileProgramText("001  LBL \"A\"\n002  1\n003  END\n"), QByteArray::fromHex("c000f2004111c0000d"));
		QCOMPARE(compileProgramText("001  LBL   \"A\"\n002  STO   00\n003  END\n"),
				 QByteArray::fromHex("c000f2004130c0000d"));
	}
	void listingRoundTrip()
	{
		QFETCH(QString, text);
		auto bytes = compileProgramText(text);
		QString listing = decompileProgramText(bytes);
		QCOMPARE(compileProgramText(listing), bytes);
	}
	void invalidTextReportsLine()
	{
		for(const QString &line :
			{"UNKNOWN", "STO 999", "LBL \"unterminated", "\"1234567890123456\"", "XROM 32,00", "RAW GG"})
		{
			try
			{
				compileProgramText("LBL \"T\"\n" + line + "\nEND");
				QFAIL("Invalid listing accepted");
			}
			catch(const std::runtime_error &error)
			{
				QVERIFY(QString::fromUtf8(error.what()).startsWith("Zeile 2:"));
			}
		}
		QVERIFY_EXCEPTION_THROWN(compileProgramText("; only a comment"), std::runtime_error);
		QVERIFY_EXCEPTION_THROWN(decompileProgramText(QByteArray::fromHex("c000f800")), std::runtime_error);
	}
	void unicodeMnemonics()
	{
		QCOMPARE(compileProgramText(QString::fromUtf8("LBL \"U\"\nENTER↑\nX↑2\nX≠0?\nR↓\n√X\n×\n÷\nEND")),
				 QByteArray::fromHex("c000f2005583516375524243c0000d"));
	}
};
QTEST_GUILESS_MAIN(ProgramTests)
#include "program_tests.moc"
