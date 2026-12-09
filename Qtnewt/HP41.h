/**
 * @file
 * @brief Maschinenaufbau, CPU-Thread und Zustandsdateien.
 * @ingroup gui
 */
/*
 * HP41.h
 *
 *  Created on: 18.10.2014
 *      Author: juergen
 */

#ifndef HP41_H_
#define HP41_H_

#include "register.h"
#include "NewTPhineas.h"
#include "NewTPrinter.h"
#include "HP41TextDisplay.h"
#include "NewTCore.h"

#include <QThread>
#include <QBitmap>
#include <QTimer>
#include <QMap>
#include <QStringList>

#include <fstream>
#include <atomic>
#include <memory>
#include <functional>

class qtio;

namespace NEWT
{
/**
 * @brief Anzahl der Hauptspeicherregister in der integrierten HP-41CX-Maschine.
 */
const unsigned ram_size = 320;

/* HP Key code definition
 * This table maps logical keycodes from the I/O system into the actual
 * keycodes returned by the m_c=key microinstruction.  -1 entries are
 * invalid key codes.
 */
typedef enum {
	HPK_NONE= 0x00,     // Display
	HPK_ESC = 0x01,     // Escape
	HPK_MODUL=0x02,     // Schablone or Module

	HPK_A   = 0x10,  // SUM
	HPK_F   = 0x11,  // X<=>Y
	HPK_2nd = 0x12,  // 2nd
	HPK_N   = 0x13,  // ENTER
	HPK_Q   = 0x14,  // -
	HPK_U   = 0x15,  // +
	HPK_Y   = 0x16,  // *
	HPK_DIV = 0x17,  // /
	HPK_ON  = 0x18,  // ON

	HPK_B   = 0x30,  // 1_X
	HPK_G   = 0x31,  // R-down
	HPK_K   = 0x32,  // XEQ
	//HPK_N   = 0x13,  // ENTER-BAR
	HPK_R   = 0x34,  // 7
	HPK_V   = 0x35,  // 4
	HPK_Z   = 0x36,  // 1
	HPK_SPC = 0x37,  // 0

	HPK_C   = 0x70,  // SQR
	HPK_H   = 0x71,  // SIN
	HPK_L   = 0x72,  // STO
	HPK_O   = 0x73,  // CHS
	HPK_S   = 0x74,  // 8
	HPK_W   = 0x75,  // 5
	HPK_EQU = 0x76,  // 2
	HPK_DOT = 0x77,  // .

	HPK_D   = 0x80,  // LOG
	HPK_I   = 0x81,  // COS
	HPK_M   = 0x82,  // RCL
	HPK_P   = 0x83,  // EEX
	HPK_T   = 0x84,  // 9
	HPK_X   = 0x85,  // 6
	HPK_QUE = 0x86,  // 3
	HPK_RS  = 0x87,  // R/S

	HPK_E   = 0xC0,  // LN
	HPK_J   = 0xC1,  // TAN
	HPK_SST = 0xC2,  // SST
	HPK_BACK= 0xC3,  // <--
	HPK_ALPHA=0xC4,  // ALPHA
	HPK_USER= 0xC6,  // USER
	HPK_PRGM= 0xC5,  // PRGM
 } keycode_t;

/**
 * @brief Vollständige HP-41CX-Maschine mit eigenem CPU-Thread und Qt-Signalen.
 * @ingroup gui
 * Besitzt Anzeige, Phineas-Timer und Drucker; der CPU-Kern referenziert diese
 * Geräte nur. Der Thread speichert beim regulären Beenden den Rechnerzustand.
 * Dateiimporte und Exporte werden an einer CPU-Schlafgrenze synchronisiert.
 */
class HP41:public QThread, public  NewT
{
	Q_OBJECT
	friend NewTPhineas;

public:
	/**
	 * @brief Initialisiert RAM, Firmware, Module und gegebenenfalls den gespeicherten Zustand.
	 * @param parent Besitzer/GUI-Empfänger; nullptr ist für isolierte Maschinen erlaubt.
	 * @throws std::runtime_error Bei fehlender Firmware oder ungültiger Zustandsdatei.
	 * @note Ungültige zusätzliche Module werden gemeldet, ohne den Grundrechner zu blockieren.
	 */
	HP41(qtio* parent);
	/**
	 * @brief Fordert das Ende an, weckt den CPU-Thread und wartet vor der Gerätefreigabe.
	 */
	virtual ~HP41();

	/**
	 * @brief Lädt ein persönliches HEX-System-ROM oder die eingebundene Firmware.
	 * @param file Optionaler persönlicher ROM-Pfad; fehlt die Datei, werden Ressourcen benutzt.
	 * @throws std::runtime_error Bei ungültigen ROM-Zeilen oder während die CPU läuft.
	 */
	void loadRom(const QString&file);
	/**
	 * @brief Lädt Kern, Displays, Timer und RAM aus einer Zustandsdatei.
	 * @param file Zu lesende Datei.
	 * @return true bei vollständiger, gültiger Übernahme.
	 * @note Erfordert einen gestoppten CPU-Thread. Fehler rollen bereits geänderte
	 * Geräte und Register zurück; ausgelassene RAM-Werte werden als null geladen.
	 */
	bool loadRam(const QString& file);
	/**
	 * @brief Speichert einen vollständigen Rechnerzustand atomar mit QSaveFile.
	 * @param file Zieldatei.
	 * @return false bei Schreibfehlern oder einem fremden Zugriff auf die laufende CPU.
	 * @note Bei laufender CPU ist nur ihr eigener Worker-Thread als Aufrufer erlaubt.
	 */
	bool saveRam(const QString& file);
	/**
	 * @brief Importiert eine RAW- oder UTF-8-HPTXT-Datei am Programmende.
	 * @param file Programmdatei mit Endung .raw oder .hptxt.
	 * @return Leer bei Erfolg, andernfalls ein anzeigbarer Fehlertext.
	 * @note Eine laufende CPU muss innerhalb von drei Sekunden eine Schlafgrenze
	 * erreichen. Fehlgeschlagene Importe lassen vorhandene Programme und Daten bestehen.
	 */
	QString loadProgram(const QString &file);
	/**
	 * @brief Speichert alle Hauptspeicherprogramme als RAW oder nummeriertes HPTXT.
	 * @param file Atomar zu schreibende Zieldatei mit passender Endung.
	 * @return Leer bei Erfolg, sonst ein Fehlertext, auch bei leerem Programmspeicher.
	 */
	QString exportPrograms(const QString &file);
	/**
	 * @brief Übermittelt MAN/NORM/TRACE an das synchronisierte Druckermodell.
	 * @param mode 0 = MAN, 1 = NORM, 2 = TRACE.
	 */
	void setPrinterMode(unsigned mode) { printer_->setMode(mode); }
	/**
	 * @brief Setzt eine Druckertaste und weckt die CPU beim Drücken.
	 * @param advance true für Vorschub, false für PRINT.
	 * @param pressed Neuer gedrückter/losgelassener Zustand.
	 */
	void setPrinterKey(bool advance,bool pressed);
	/**
	 * @brief Liefert den beim Start gemerkten Fehler zusätzlicher Module, andernfalls leer.
	 */
	QString moduleLoadError() const { return moduleLoadError_; }
	/** @brief Namen der beim Start erfolgreich geladenen Module einschließlich Timer-ROM. */
	QStringList loadedModuleNames() const { return loadedModuleNames_; }
	/** @brief Globale Labels im aktuellen RAM; liest den Speicher an einer CPU-Schlafgrenze. */
	QStringList loadedProgramLabels();

	/**
	 * @brief Trägt ein extern besessenes Gerät in die Bus-/SELPF-Tabelle ein.
	 * @warning Nur vor dem Start bzw. bei gestopptem CPU-Thread aufrufen.
	 */
	void addDev(address_t addr, NewTPeriphery* dev);
	/**
	 * @brief Legt einen zusammenhängenden RAM-Bereich mit Nullregistern an.
	 * @warning Bereits vorhandene Register im Bereich werden gelöscht.
	 */
	void addRam(address_t addr, address_t size);
	/**
	 * @brief Legt einen ROM-Bereich der angegebenen Bank mit Opcode null an.
	 * @warning Nur bei gestopptem CPU-Thread benutzen.
	 */
	void addRom(bank_t bank, address_t addr, address_t size);
	/**
	 * @brief Historische, nicht implementierte Tastaturdeklaration.
	 * @deprecated Für Eingaben slot_onkey() verwenden.
	 */
	void onkey(keycode_t key);

	/**
	 * @brief Signalisiert der CPU-Bedingungsvariablen ein Aufweckereignis.
	 */
	void poweron();

public slots:
	/**
	 * @brief Übernimmt Tastendruck/-freigabe und spezielle GUI-Steuertasten.
	 * @param key Hardware-Tastencode; HPK_NONE gibt eine gehaltene Taste frei.
	 * @note HPK_ESC fordert reguläres Beenden an; der CPU-Thread speichert danach selbst.
	 */
	void slot_onkey(NEWT::keycode_t key);
	/**
	 * @brief Übernimmt die lokale Hostzeit in die Systemuhr.
	 * @param checked QAction-Zustand; wird von dieser Aktion nicht ausgewertet.
	 */
	void slot_setclock(bool checked);
signals:
	/**
	 * @brief Sendet eine besitzende Kopie von 168 Rasterspalten an den GUI-Thread.
	 */
	void sig_printerLine(QByteArray columns);
	/**
	 * @brief Meldet das reguläre Ende des CPU-Threads nach dem Speicherversuch.
	 */
	void sig_hpquit(void);

protected:
	/**
	 * @brief Führt CPU-Schritte aus, bis Beenden angefordert ist, und sichert den Zustand.
	 */
	void run ();

#if DEBUG && (defined(DISASS) || defined(REGTRACE))
	void	trace(bank_t bank, address_t addr) const
	{
#ifdef REGTRACE
		static ofstream os("newt.txt");
		dumpnut(os);
#endif
#ifdef DISASS
		cout << setw(15) << left << label_.value(addr,"") << right << disassemble(bank, addr) << endl;
#endif
	}
#endif



private:
	QStringList loadedModuleNames_{"TIME"};
	qtio* parent_;
	std::unique_ptr<HP41TextDisplay> hp41txtDipl_;
	std::unique_ptr<HP41TextHalfDisplay> hp41txtDiplhalfnut_;
	std::unique_ptr<NewTPhineas> phineas_;
	std::unique_ptr<NewTPrinter> printer_;
	std::function<void()> idleAction_;
	/**
	 * @brief Führt Speicherarbeit bei gestoppter CPU oder an einer Schlafgrenze aus.
	 * @param work Im CPU-Thread auszuführende Arbeit mit anzeigbarem Fehlertext.
	 * @param wakeCPU false lässt eine reine Speicherabfrage den Prozessor im Schlaf.
	 * @return Arbeitsergebnis oder Fehler nach drei Sekunden ohne geeignete CPU-Pause.
	 * @note Nicht aus dem laufenden CPU-Thread aufrufen: dieser würde auf sich selbst warten.
	 */
	QString performIdleAction(std::function<QString()> work, bool wakeCPU = true);

	// NUN hw interface
	virtual bool op_DISOFF(const opcode& opc); // DISOFF
	virtual bool op_DISTOG(const opcode& opc); // DISTOG
	virtual bool op_C_equ_KEYS(const opcode& opc); // C=KEYS
	virtual bool op_GOKEYS(const opcode& opc); // GOKEYS
	virtual bool op_RSTKB(const opcode& opc); // RSTKB
	virtual bool op_CHKKB(const opcode& opc); // CHKKB
	virtual bool op_POWOFF(const opcode& opc); // POWOFF

	std::atomic<keycode_t> key_;
	std::atomic<bool> keyf_;

	int                 poweron_;
	pthread_cond_t      cond_;
	pthread_mutex_t     mutex_;
	pthread_mutex_t     keymutex_;

	std::atomic<bool> run_;
	int		pow_;

	QString romfile_;
	QString ramfile_;
	QString moduleLoadError_;


	void initLabel_();
	QMap<address_t,const char*> label_;

};

} /* namespace NEWT */

#endif /* HP41_H_ */
