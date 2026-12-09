/**
 * @file
 * @brief Druckerfenster, Papieransicht und PNG-Export.
 * @ingroup gui
 */
#pragma once
#include <QDialog>
#include <QImage>

class PrinterPaper;
class QScrollArea;
/**
 * @brief Nichtmodaler Papier- und Bedienungsdialog für den HP 82143A.
 * @ingroup gui
 * Die Oberfläche verarbeitet kopierte Rasterzeilen im GUI-Thread. Druckertasten
 * und Moduswechsel werden über Signale an den Rechner vermittelt.
 */
class PrinterWindow : public QDialog
{
	Q_OBJECT
  public:
	/**
	 * @brief Erstellt Papieransicht, Modusschalter, Druckertasten und PNG-Export.
	 */
	explicit PrinterWindow(QWidget *parent = nullptr);
	/**
	 * @brief Hängt eine Zeile an und scrollt zur aktuellen Druckposition.
	 * @param columns Genau 168 Rasterspalten mit sieben sichtbaren Bits.
	 * @note Andere Längen werden ignoriert. Ab 10000 Zeilen werden die ältesten
	 * 1000 entfernt. Aufruf ausschließlich im GUI-Thread.
	 */
	void appendLine(const QByteArray &columns);
	/**
	 * @brief Liefert eine monochrome Kopie des Papiers mit 168 Pixeln Breite.
	 * @return Mindestens eine leere Zeile; jede Druckzeile hat zwölf Pixel Abstand.
	 */
	QImage paperImage() const;
  signals:
	/**
	 * @brief Meldet den Modusschalter: 0 = MAN, 1 = NORM, 2 = TRACE.
	 */
	void sig_mode(unsigned mode);
	/**
	 * @brief Meldet Drücken/Loslassen von PRINT oder Papiervorschub.
	 * @param advance true für Papiervorschub, false für PRINT.
	 * @param pressed Neuer Tastenzustand.
	 */
	void sig_key(bool advance, bool pressed);

  private:
	PrinterPaper *paper_;
	QScrollArea *scroll_;
};
