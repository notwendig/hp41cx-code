/**
 * @file
 * @brief Regressionstests und Testhilfen: io tests.
 * @ingroup tests
 */
#include "NewTPrinter.h"
#include "RawProgram.h"
#include <QtTest/QtTest>
using namespace NEWT;

class IoTests : public QObject
{
	Q_OBJECT
	static std::map<address_t, Register> memory()
	{
		std::map<address_t, Register> result;
		for(unsigned i = 0; i < 16; ++i)
			result[i] = 0;
		for(unsigned i = 0xC0; i < 0x200; ++i)
			result[i] = 0;
		result[0xD] = 0x19C19B;
		result[0x19B] = 0xC00020;
		result[0x19C] = 0x1234;
		return result;
	}
  private slots:
	void rawImportPreservesDataAndPrograms()
	{
		auto ram = memory();
		std::vector<uint8_t> bytes = {0xC0, 0, 0xF2, 0, 'A', 0x12, 0x83, 0x13, 0x40, 0xC0, 0, 0x0D};
		importRawProgram(ram, bytes);
		QCOMPARE(regvalue_t(ram.at(0x19C)), 0x1234ULL);
		QVERIFY(ram.at(0xD).get(0, 2) < 0x19B);
		auto exported = exportRawPrograms(ram);
		QVERIFY(std::search(exported.begin(), exported.end(), bytes.begin(), bytes.end()) != exported.end());
		bytes[4] = 'B';
		importRawProgram(ram, bytes);
		exported = exportRawPrograms(ram);
		QVERIFY(std::find(exported.begin(), exported.end(), 'A') != exported.end());
		QVERIFY(std::find(exported.begin(), exported.end(), 'B') != exported.end());
	}
	void rejectedRawDoesNotChangeMemory()
	{
		for(const auto &bytes : std::vector<std::vector<uint8_t>>{
				{}, {0xC0}, {0xC0, 0, 0xF4, 'A'}, {0x12}, {0xC0, 0, 0x0D, 0x12}, std::vector<uint8_t>(4097, 0)})
		{
			auto ram = memory(), before = ram;
			QVERIFY_EXCEPTION_THROWN(importRawProgram(ram, bytes), std::runtime_error);
			QVERIFY(ram == before);
		}
		auto ram = memory();
		ram[0xD].set(0, 2, 0xC0);
		ram[0xC0] = 0xC00020;
		auto before = ram;
		QVERIFY_EXCEPTION_THROWN(importRawProgram(ram, {0x12, 0xC0, 0, 0x0D}), std::runtime_error);
		QVERIFY(ram == before);
	}
	void appendClosesAnExistingUnterminatedProgram()
	{
		auto ram = memory();
		// LBL "A", 1, .END. (as entered at the keyboard, without an explicit END).
		const uint8_t first[] = {0xC0, 0, 0xF2, 0, 'A', 0x11};
		int start = 0x19B * 7 + 6;
		for(unsigned i = 0; i < sizeof first; ++i)
		{
			int address = start - int(i);
			ram.at(address / 7).set((address % 7) * 2, (address % 7) * 2 + 1, first[i]);
		}
		ram[0x19A] = 0xC80120;
		ram[0xD].set(0, 2, 0x19A);
		importRawProgram(ram, {0xC0, 0, 0xF2, 0, 'B', 0x12, 0xC0, 0, 0x0D});
		auto bytes = exportRawPrograms(ram);
		const std::vector<uint8_t> end = {0xC0, 0, 0x0D};
		unsigned ends = 0;
		for(auto i = bytes.begin(); (i = std::search(i, bytes.end(), end.begin(), end.end())) != bytes.end(); i += 3)
			++ends;
		QCOMPARE(ends, 2U);
	}
	void printerNpicAndText()
	{
		NewTPrinter printer;
		bool end = false;
		Register value;
		QVERIFY(printer.ropc(end, 0x083, value));
		QVERIFY(end);
		QVERIFY(printer.ropc(end, 0x043, value));
		QVERIFY(!printer.ropc(end, 0x003, value));
		printer.ropc(end, 0x03A, value);
		QVERIFY(!end);
		QCOMPARE(regvalue_t(value), 0x3000000000000ULL);
		std::vector<NewTPrinter::Line> lines;
		printer.setOutput([&](const auto &line) { lines.push_back(line); });
		value = 'A';
		printer.ropc(end, 7, value);
		printer.ropc(end, 0x03A, value);
		QVERIFY(!(value.get(10, 13) & 0x100));
		value = 0xE0;
		printer.ropc(end, 7, value);
		QCOMPARE(lines.size(), size_t(1));
		const uint8_t expected[] = {0, 0x7E, 0x11, 0x11, 0x11, 0x7E, 0};
		for(unsigned i = 0; i < 7; ++i)
			QCOMPARE(lines[0][i], expected[i]);
		printer.ropc(end, 0x03A, value);
		QVERIFY(value.get(10, 13) & 0x100);
		printer.setMode(2);
		printer.setKey(false, true);
		printer.ropc(end, 0x03A, value);
		QVERIFY(value.get(10, 13) & 0x8000);
		QVERIFY(value.get(10, 13) & 0x2000);
		printer.setKey(false, false);
		printer.setKey(true, true);
		printer.ropc(end, 0x03A, value);
		QVERIFY(value.get(10, 13) & 0x1000);
		QVERIFY(!(value.get(10, 13) & 0x2000));
	}
	void printerGraphicsAndRightAlignment()
	{
		NewTPrinter printer;
		bool end;
		Register value;
		std::vector<NewTPrinter::Line> lines;
		printer.setOutput([&](const auto &line) { lines.push_back(line); });
		value=0xD2; printer.ropc(end,7,value);
		printer.ropc(end,0x03A,value); QVERIFY(!(value.get(10,13)&0x100));
		for(unsigned byte : {0x55U, 0x2AU, 0xE8U})
		{
			value = byte;
			printer.ropc(end, 7, value);
		}
		QCOMPARE(lines.size(), size_t(1));
		QCOMPARE(lines[0][166], uint8_t(0x55));
		QCOMPARE(lines[0][167], uint8_t(0x2A));
		for(unsigned i = 0; i < 166; ++i)
			QCOMPARE(lines[0][i], uint8_t(0));
	}
};
QTEST_GUILESS_MAIN(IoTests)
#include "io_tests.moc"
