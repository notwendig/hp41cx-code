/**
 * @file
 * @brief Dialog zur Verwaltung der vier Modulsteckplätze.
 * @ingroup gui
 */
#include "ModuleDialog.h"
#include "Overlay.h"
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QVBoxLayout>
#include <stdexcept>

ModuleDialog::ModuleDialog(QWidget *parent) : QDialog(parent)
{
	setWindowTitle("HP-41CX – Module verwalten"); setObjectName("moduleDialog"); resize(790,370);
	auto *layout=new QVBoxLayout(this);
	auto *intro=new QLabel("Eigene ROM-Module den vier Steckplätzen zuordnen. Größere Module belegen auch folgende leere Steckplätze.",this);
	intro->setWordWrap(true); layout->addWidget(intro);
	auto *grid=new QGridLayout; layout->addLayout(grid);
	QSettings settings; auto initial=NEWT::readModuleConfiguration(settings);
	for(unsigned slot=0;slot<4;++slot)
	{
		unsigned row=slot*2;
		grid->addWidget(new QLabel(QString("Steckplatz %1").arg(slot+1),this),row,0);
		files_[slot]=new QLineEdit(initial[slot],this);
		files_[slot]->setObjectName(QString("moduleFile%1").arg(slot+1));
		files_[slot]->setPlaceholderText("Kein Modul"); grid->addWidget(files_[slot],row,1);
		auto *choose=new QPushButton("Auswählen…",this); choose->setObjectName(QString("moduleChoose%1").arg(slot+1));
		grid->addWidget(choose,row,2);
		auto *remove=new QPushButton("Entfernen",this); remove->setObjectName(QString("moduleRemove%1").arg(slot+1));
		grid->addWidget(remove,row,3);
		summaries_[slot]=new QLabel(this); summaries_[slot]->setWordWrap(true);
		summaries_[slot]->setTextFormat(Qt::PlainText);
		summaries_[slot]->setObjectName(QString("moduleSummary%1").arg(slot+1));
		grid->addWidget(summaries_[slot],row+1,1,1,3);
		connect(choose,&QPushButton::clicked,this,[this,slot] {
			QString file=QFileDialog::getOpenFileName(this,"HP-41-Modul auswählen",
				files_[slot]->text().isEmpty() ? calculatorConfigDirectory()+"/modules" : files_[slot]->text(),
				"HP-41-Module (*.mod *.MOD *.rom *.ROM *.41r *.41R *.hex *.HEX)");
			if(!file.isEmpty()) files_[slot]->setText(file);
		});
		connect(remove,&QPushButton::clicked,files_[slot],&QLineEdit::clear);
		connect(files_[slot],&QLineEdit::textChanged,this,[this]{ refresh(); });
	}
	status_=new QLabel(this); status_->setObjectName("moduleStatus"); status_->setWordWrap(true);
	status_->setTextFormat(Qt::PlainText); layout->addWidget(status_);
	auto *note=new QLabel("Änderungen werden beim nächsten Programmstart geladen. Die Moduldateien müssen an ihrem Speicherort bleiben. System-ROMs und Module mit zusätzlicher Hardware oder beschreibbarem ROM werden nicht unterstützt.",this);
	note->setWordWrap(true); layout->addWidget(note);
	auto *buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel,this);
	save_=buttons->button(QDialogButtonBox::Save); save_->setText("Speichern"); save_->setObjectName("moduleSave");
	buttons->button(QDialogButtonBox::Cancel)->setText("Abbrechen");
	connect(buttons,&QDialogButtonBox::accepted,this,[this]{ save(); });
	connect(buttons,&QDialogButtonBox::rejected,this,&QDialog::reject); layout->addWidget(buttons);
	refresh();
}

NEWT::ModuleFiles ModuleDialog::files() const
{
	NEWT::ModuleFiles result;
	for(unsigned slot=0;slot<4;++slot) result[slot]=files_[slot]->text().trimmed();
	return result;
}

void ModuleDialog::refresh()
{
	try
	{
		auto prepared=NEWT::prepareModules(files());
		for(unsigned slot=0;slot<4;++slot)
		{
			const auto &summary=prepared.summaries[slot];
			summaries_[slot]->setText(summary.file.isEmpty()?"Leer":summary.title+" · "+summary.format+" · "+summary.pages);
			summaries_[slot]->setToolTip("<qt><pre>"+summary.details.toHtmlEscaped()+"</pre></qt>");
		}
		status_->setText("Konfiguration gültig."); save_->setEnabled(true);
	}
	catch(const std::exception &error)
	{
		for(unsigned slot=0;slot<4;++slot) summaries_[slot]->setText(files_[slot]->text().isEmpty()?"Leer":"Noch nicht geladen");
		status_->setText(QString::fromUtf8(error.what())); save_->setEnabled(false);
	}
}

void ModuleDialog::save()
{
	try { QSettings settings; NEWT::saveModuleConfiguration(settings,files()); accept(); }
	catch(const std::exception &error) { status_->setText(QString::fromUtf8(error.what())); }
}
