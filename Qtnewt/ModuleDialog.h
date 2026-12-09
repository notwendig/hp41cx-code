/**
 * @file
 * @brief Dialog zur Verwaltung der vier Modulsteckplätze.
 * @ingroup gui
 */
#pragma once
#include "ModuleConfiguration.h"
#include <QDialog>

class QLineEdit;
class QLabel;
class QPushButton;
/**
 * @brief Dialog für Auswahl, Prüfung und Speicherung der vier Modul-Steckplätze.
 * @ingroup gui
 * Dateiänderungen werden zuerst nur geprüft; Speichern übernimmt eine vollständig
 * gültige Konfiguration in QSettings. Aktiv wird sie beim nächsten Programmstart.
 */
class ModuleDialog : public QDialog
{
	Q_OBJECT
public:
	/**
	 * @brief Initialisiert die Eingaben aus der gespeicherten Modulkonfiguration.
	 */
	explicit ModuleDialog(QWidget *parent=nullptr);
private:
	std::array<QLineEdit*,4> files_;
	std::array<QLabel*,4> summaries_;
	QLabel *status_;
	QPushButton *save_;
	/**
	 * @brief Sammelt die getrimmten Dateipfade der vier Eingabefelder.
	 */
	NEWT::ModuleFiles files() const;
	/**
	 * @brief Aktualisiert Vorschau, Fehlerhinweis und Freigabe des Speichern-Knopfs.
	 */
	void refresh();
	/**
	 * @brief Speichert eine gültige Konfiguration; Fehler bleiben im Dialog sichtbar.
	 */
	void save();
};
