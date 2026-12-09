/**
 * @file
 * @brief Serielle LCD-Register und Qt-Anzeigesignale.
 * @ingroup gui
 */
/*
 * HP41TextDisplay.h
 *
 *  Created on: 19.10.2014
 *      Author: juergen
 */

#ifndef HP41TEXTDISPLAY_H_
#define HP41TEXTDISPLAY_H_

#include <NewTPeriphery.h>
#include <QObject>
#include <array>

extern "C" void displaychanged(void);

namespace NEWT
{
/**
 * @brief Besitzender Schnappschuss der zwölf LCD-Zeichen mit Interpunktionsbits.
 * @ingroup devices
 * Der Werttyp kann über wartende Qt-Signalverbindungen zwischen Threads kopiert werden.
 */
using DisplayBuffer = std::array<unsigned short, 12>;


/**
 * @brief Registerbasiertes alphanumerisches HP-41-LCD mit zwölf Zeichenpositionen.
 * @ingroup devices
 * Die Register A, B und C werden von der Firmware seriell gelesen und geschrieben.
 * Nach Schreibzugriffen werden Anzeige und Indikatoren als Qt-Signale ausgegeben.
 * @warning Das Modell wird im CPU-Thread bedient und besitzt keinen eigenen Mutex.
 */
class HP41TextDisplay: public QObject, public NewTPeriphery
{
	Q_OBJECT
public:
	/**
	 * @brief Initialisiert die Register und Geräteadresse der LCD-Peripherie.
	 */
	HP41TextDisplay(address_t  start, address_t size);
	/**
	 * @brief Zerstört das LCD-Gerät.
	 */
	virtual ~HP41TextDisplay();
	/**
	 * @brief Schaltet die sichtbare Anzeige aus und veröffentlicht den neuen Zustand.
	 */
	void off();
	/**
	 * @brief Wechselt den Ein-/Aus-Zustand und veröffentlicht die Anzeige.
	 */
	void toggle();
	/**
	 * @brief Sendet einen kopierten Zeichenpuffer und die Indikator-Bitmaske.
	 */
	void show(void);
	bool status(void) const { return status_;}

	/**
	 * @brief Führt einen LCD-Lesebefehl aus; die unteren fünf Adressbits wählen das Register.
	 * @return Geräteinterne Ergebnisreferenz; ein Folgezugriff kann sie überschreiben.
	 */
	virtual const Register& get(address_t addr);
	/**
	 * @brief Führt einen seriellen Register- oder Indikator-Schreibbefehl aus.
	 */
	virtual void      set(address_t addr, const Register& reg);
	/**
	 * @brief Anzahl der alphanumerischen LCD-Positionen.
	 */
	static const unsigned DSIZE = 12;
	/**
	 * @brief Bitmasken der im LCD gespeicherten Modus-Indikatoren.
	 */
	typedef enum {
			ann_NONE = 0,
			ann_BAT  = 0x800,
			ann_USER  = 0x400,
			ann_G = 0x200,
			ann_RAD  = 0x100,
			ann_SHIFT  = 0x080,
			ann_0 = 0x040,
			ann_1 = 0x020,
			ann_2 = 0x010,
			ann_3 = 0x008,
			ann_4 = 0x004,
			ann_PRGM = 0x002,
			ann_ALPHA = 0x001
		} ann_t;

	 /**
	  * @brief Indizes der rechten und linken Position im Register-Ringpuffer.
	  */
	 typedef enum {
			 RIGHT, LEFT = (DSIZE - 1)
		 } dir_t;

	 /**
	  * @brief Auswahlmasken der seriell anzusprechenden LCD-Register.
	  */
	 typedef enum {
			 A = 1, B = 2, C = 4, AB = A | B, ABC = A | B | C
		 } regid_t;

	/**
	 * @brief Wandelt die LCD-Register in den geräteeigenen Zeichenpuffer um.
	 * @return Zwölf Positionen; beim nächsten Konvertieren wird der Puffer überschrieben.
	 * @note Für Threadwechsel stets den vollständigen DisplayBuffer kopieren.
	 */
	const unsigned short* display_to_buf(void) const;
	/**
	 * @brief Liefert die gespeicherte Indikator-Bitmaske.
	 */
	ann_t ann_to_buf() const;

	/**
	 * @brief Speichert LCD-Register, Indikatoren und Ein-/Aus-Zustand.
	 */
	friend ostream& operator << (ostream& os, const HP41TextDisplay& lcd);
	/**
	 * @brief Prüft und lädt einen LCD-Zustand bis zum END-Marker.
	 */
	friend istream& operator >> (istream& is,       HP41TextDisplay& lcd);


signals:
	/**
	 * @brief Sendet eine besitzende Kopie der Zeichen und Interpunktionsbits.
	 */
	void    sig_display(NEWT::DisplayBuffer bin);
	/**
	 * @brief Sendet den aktuellen Zustand aller Modus-Indikatoren.
	 */
	void    sig_mode(NEWT::HP41TextDisplay::ann_t ann);

protected:
	/**
	 * @brief Schreibt die textuelle Diagnoseansicht in einen vom Aufrufer gestellten Puffer.
	 */
	char *display_to_buf(char*buff);

	/**
	 * @brief Schreibt die textuelle Diagnoseansicht der Indikatoren in buf.
	 */
	char *ann_to_buf(char *buf);
	/**
	 * @brief Hängt den Namen s2 an s an, wenn das zugehörige Indikatorbit b gesetzt ist.
	 */
	char *append_ann(char *s, int b, const char *s2);

	/**
	 * @brief Rotiert ein LCD-Register um eine Ziffer in der gewählten Richtung.
	 */
	void lcd_rot(Register &, dir_t dir);
	/**
	 * @brief Liest chars Zeichen seriell aus den ausgewählten Registerringen.
	 */
	Register lcd_rd(regid_t reg, int chars, dir_t dir);
	/**
	 * @brief Schiebt chars Zeichen aus inp in die ausgewählten LCD-Registerringe.
	 */
	void lcd_wr(regid_t reg, int chars, dir_t dir, const Register& inp);
	/**
	 * @brief Gibt die Indikatorbits in den unteren drei Registerziffern zurück.
	 */
	Register lcd_rd_ann(void);
	/**
	 * @brief Übernimmt die unteren drei Registerziffern als Indikator-Bitmaske.
	 */
	void lcd_wr_ann(const Register& reg);

	static int row_map_[8];
	static int punct_map_[4];
protected:
	bool status_;
	Register lcd_a;
	Register lcd_b;
	Register lcd_c;
	address_t lcd_ann;
private:
	mutable DisplayBuffer buffer_{};
};

/**
 * @brief Kompatibilitäts-Platzhalter für die Halfnut-Anzeige.
 * @ingroup devices
 * Die Geräteidentität wird für Zustandsdateien gelesen und geschrieben.
 * Anzeigezugriffe und Ein-/Aus-Befehle sind derzeit ohne Funktion; status() ist false.
 */
class HP41TextHalfDisplay: public QObject, public NewTPeriphery
{
	Q_OBJECT
public:
	HP41TextHalfDisplay(address_t  start, address_t size)
		:NewTPeriphery(start, size){};
	virtual ~HP41TextHalfDisplay(){};
	void off(){};
	void toggle(){};
	void show(void){};
	/**
	 * @brief Liefert true bei eingeschaltetem LCD, unabhängig vom Zeicheninhalt.
	 */
	bool status(void) const { return false;}

	virtual const Register& get(address_t addr){static Register n; return n;}
	virtual void      set(address_t addr, const Register& reg){};

	friend istream& operator >> (istream& is, HP41TextHalfDisplay& lcd)
	{
		is >> *(NewTPeriphery*) &lcd;
		std::string end;
		if(!std::getline(is,end) || end != "END") is.setstate(std::ios::failbit);
		return is;
	}
	friend ostream& operator << (ostream& os, const HP41TextHalfDisplay& lcd)
	{

		os << *(const NewTPeriphery*) &lcd << endl
		   << "END" << endl;
		return os;
	}

protected:
private:
};


} /* namespace NEWT */

Q_DECLARE_METATYPE(NEWT::DisplayBuffer)

#endif /* HP41TEXTDISPLAY_H_ */
