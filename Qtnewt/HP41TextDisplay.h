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
using DisplayBuffer = std::array<unsigned short, 12>;


class HP41TextDisplay: public QObject, public NewTPeriphery
{
	Q_OBJECT
public:
	HP41TextDisplay(address_t  start, address_t size);
	virtual ~HP41TextDisplay();
	void off();
	void toggle();
	void show(void);
	bool status(void) const { return status_;}

	virtual const Register& get(address_t addr);
	virtual void      set(address_t addr, const Register& reg);
	static const unsigned DSIZE = 12;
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

	 typedef enum {
			 RIGHT, LEFT = (DSIZE - 1)
		 } dir_t;

	 typedef enum {
			 A = 1, B = 2, C = 4, AB = A | B, ABC = A | B | C
		 } regid_t;

	const unsigned short* display_to_buf(void) const;
	ann_t ann_to_buf() const;

	friend ostream& operator << (ostream& os, const HP41TextDisplay& lcd);
	friend istream& operator >> (istream& is,       HP41TextDisplay& lcd);


signals:
	void    sig_display(NEWT::DisplayBuffer bin);
	void    sig_mode(NEWT::HP41TextDisplay::ann_t ann);

protected:
	char *display_to_buf(char*buff);

	char *ann_to_buf(char *buf);
	char *append_ann(char *s, int b, const char *s2);

	void lcd_rot(Register &, dir_t dir);
	Register lcd_rd(regid_t reg, int chars, dir_t dir);
	void lcd_wr(regid_t reg, int chars, dir_t dir, const Register& inp);
	Register lcd_rd_ann(void);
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
