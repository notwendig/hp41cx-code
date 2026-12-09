/**
 * @file
 * @brief Serielle LCD-Register und Qt-Anzeigesignale.
 * @ingroup gui
 */
/*
 * HP41TextDisplay.cpp
 *
 *  Created on: 19.10.2014
 *      Author: juergen
 */

#include "HP41TextDisplay.h"
#include <iostream>
#include <sstream>
#include <iomanip>

namespace NEWT
{

HP41TextDisplay::HP41TextDisplay(address_t  start, address_t size)
:NewTPeriphery(start, size)
,status_(true)
,lcd_ann(0)
{
}

HP41TextDisplay::~HP41TextDisplay()
{
}

ostream& operator << (ostream& os, const HP41TextDisplay& lcd)
{

	os << *(const NewTPeriphery*) &lcd << endl
	   << "st " << dec << lcd.status_ << endl
	   << "ra  " << lcd.lcd_a << endl
	   << "rb  " << lcd.lcd_b << endl
	   << "rc  " << lcd.lcd_c << endl
	   << "an  " << hex << showbase << lcd.lcd_ann << endl
	   << "END" << endl;
	return os;
}

istream& operator >> (istream& is, HP41TextDisplay& lcd)
{
	is >> *static_cast<NewTPeriphery*>(&lcd);
	if(!is) return is;
	bool status = lcd.status_;
	Register a(lcd.lcd_a), b(lcd.lcd_b), c(lcd.lcd_c);
	unsigned annunciators = lcd.lcd_ann;
	string line;
	while(getline(is, line))
	{
		istringstream row(line);
		string name;
		if(!(row >> name)) continue;
		if(name == "END")
		{
			if(annunciators > 0xFFF) break;
			for(unsigned i = 0; i < HP41TextDisplay::DSIZE; ++i)
				if(c.get(i) > 1) { is.setstate(ios::failbit); return is; }
			lcd.status_ = status; lcd.lcd_a = a; lcd.lcd_b = b; lcd.lcd_c = c;
			lcd.lcd_ann = annunciators;
			return is;
		}
		if(name == "st") row >> status;
		else if(name == "ra") row >> a;
		else if(name == "rb") row >> b;
		else if(name == "rc") row >> c;
		else if(name == "an") row >> hex >> annunciators;
		else break;
		if(!row) break;
	}
	is.setstate(ios::failbit);
	return is;
}


void HP41TextDisplay::off()
{
	status_ = false;
	show();
}

void HP41TextDisplay::toggle()
{
	status_ = !status_;
	show();
}


void HP41TextDisplay::lcd_rot(Register &reg, dir_t dir)
{
	int i, t = reg.get(dir);

	if (dir == LEFT)
	{
		for (i = LEFT; i > 0; i--)
			reg.set(i, reg.get(i - 1));
		reg.set(RIGHT, t);
	}
	else
	{
		for (i = 0; i < LEFT; i++)
			reg.set(i, reg.get(i + 1));
		reg.set(LEFT, t);
	}
}

Register HP41TextDisplay::lcd_rd(regid_t reg, int chars, dir_t dir)
{
	int i, j;
	j = 0;
	Register ret;

	for (i = 0; i < chars; i++)
	{
		if (reg & A)
		{
			ret.set(j++, lcd_a.get(dir));
			lcd_rot(lcd_a, dir);
		}
		if (reg & B)
		{
			ret.set(j++, lcd_b.get(dir));
			lcd_rot(lcd_b, dir);
		}
		if (reg & C)
		{
			ret.set(j++, lcd_c.get(dir));
			lcd_rot(lcd_c, dir);
		}
	}
	show();
	return ret;
}

const Register& HP41TextDisplay::get(address_t addr)
{
//	std::cerr << "LCD get" << std::endl;
	static Register ret;

	switch (addr& 0x1f)
	{
	case 0x0:
		ret = lcd_rd(A, 12, LEFT);
		break;
	case 0x1:
		ret = lcd_rd(B, 12, LEFT);
		break;
	case 0x2:
		ret = lcd_rd(C, 12, LEFT);
		break;
	case 0x3:
		ret = lcd_rd(AB, 6, LEFT);
		break;
	case 0x4:
		ret = lcd_rd(ABC, 4, LEFT);
		break;
	case 0x5:
		ret = lcd_rd_ann();
		break;
	case 0x6:
		ret = lcd_rd(C, 1, LEFT);
		break;
	case 0x7:
		ret = lcd_rd(A, 1, RIGHT);
		break;
	case 0x8:
		ret = lcd_rd(B, 1, RIGHT);
		break;
	case 0x9:
		ret = lcd_rd(C, 1, RIGHT);
		break;
	case 0xa:
		ret = lcd_rd(A, 1, LEFT);
		break;
	case 0xb:
		ret = lcd_rd(B, 1, LEFT);
		break;
	case 0xc:
		ret = lcd_rd(AB, 1, RIGHT);
		break;
	case 0xd:
		ret = lcd_rd(AB, 1, LEFT);
		break;
	case 0xe:
		ret = lcd_rd(ABC, 1, RIGHT);
		break;
	case 0xf:
		ret = lcd_rd(ABC, 1, LEFT);
		break;
	case 0x10:
		ret = lcd_rd_ann();
		break;
	}
	return ret;
}

void HP41TextDisplay::lcd_wr(regid_t reg, int chars, dir_t dir, const Register& inp)
{
	int i, j;
	j = 0;
	for (i = 0; i < chars; i++)
	{
		if (reg & A)
		{
			lcd_rot(lcd_a, (dir_t)(LEFT - dir));
			lcd_a.set(dir, inp.get(j++));
		}
		if (reg & B)
		{
			lcd_rot(lcd_b, (dir_t)(LEFT - dir));
			lcd_b.set(dir, inp.get(j++));
		}
		if (reg & C)
		{
			lcd_rot(lcd_c, (dir_t)(LEFT - dir));
			lcd_c.set(dir, inp.get(j++) & 1);
		}
	}
}

void HP41TextDisplay::set(address_t addr, const Register& reg)
{
//	std::cerr << "LCD set" << reg << std::endl;
	switch (addr & 0x1F)
	{
	case 0x0:
		lcd_wr(A, 12, LEFT, reg);
		break;
	case 0x1:
		lcd_wr(B, 12, LEFT, reg);
		break;
	case 0x2:
		lcd_wr(C, 12, LEFT, reg);
		break;
	case 0x3:
		lcd_wr(AB, 6, LEFT, reg);
		break;
	case 0x4:
		lcd_wr(ABC, 4, LEFT, reg);
		break;
	case 0x5:
		lcd_wr(AB, 6, RIGHT, reg);
		break;
	case 0x6:
		lcd_wr(ABC, 4, RIGHT, reg);
		break;
	case 0x7:
		lcd_wr(A, 1, LEFT, reg);
		break;
	case 0x8:
		lcd_wr(B, 1, LEFT, reg);
		break;
	case 0x9:
		lcd_wr(C, 1, LEFT, reg);
		break;
	case 0xa:
		lcd_wr(A, 1, RIGHT, reg);
		break;
	case 0xb:
		lcd_wr(B, 1, RIGHT, reg);
		break;
	case 0xc:
		lcd_wr(C, 1, RIGHT, reg);
		break;
	case 0xd:
		lcd_wr(AB, 1, RIGHT, reg);
		break;
	case 0xe:
		lcd_wr(ABC, 1, LEFT, reg);
		break;
	case 0xf:
		lcd_wr(ABC, 1, RIGHT, reg);
		break;
	case 0x10:
		lcd_wr_ann(reg);
		break;

	}
	show();
}

void HP41TextDisplay::lcd_wr_ann(const Register &reg)
{
	lcd_ann = (reg.get(2) << 8) |
			(reg.get(1) << 4) |
			reg.get(0);
}

Register HP41TextDisplay::lcd_rd_ann(void)
{
	Register ret;
	ret.set(2, lcd_ann >> 8);
	ret.set(1, (lcd_ann >> 4) & 0x0f);
	ret.set(0, lcd_ann & 0x0f);
	return ret;
}

char* HP41TextDisplay::display_to_buf(char *buf)
{
	int i;
	int row;
	char *s = buf;

	if (status_)
	{
		for (i = DSIZE - 1; i >= 0; i--)
		{
			row = (lcd_b.get(i) & 3) | (lcd_c.get(i) << 2);
			if (row_map_[row] == -1)
				*s++ = ' ';
			else
				*s++ = row_map_[row] + lcd_a.get(i);
			*s++ = punct_map_[lcd_b.get(i) >> 2];
		}
	}
	*s++ = '\0';
	return buf;
}

char *HP41TextDisplay::append_ann(char *s, int b, const char *s2)
{
	while (*s2)
	{
		*s++ = b ? *s2 : ' ';
		s2++;
	}
	return s;
}

char *HP41TextDisplay::ann_to_buf(char *buf)
{
	 char *s = buf;
	*s=0;
	if (status_)
	{
		s = append_ann(s, lcd_ann & ann_BAT, "BAT ");
		s = append_ann(s, lcd_ann & ann_USER, "USER ");
		s = append_ann(s, lcd_ann & ann_G, "G");
		s = append_ann(s, lcd_ann & ann_RAD, "RAD ");
		s = append_ann(s, lcd_ann & ann_SHIFT, "SHIFT ");
		s = append_ann(s, lcd_ann & ann_0, "0");
		s = append_ann(s, lcd_ann & ann_1, "1");
		s = append_ann(s, lcd_ann & ann_2, "2");
		s = append_ann(s, lcd_ann & ann_3, "3");
		s = append_ann(s, lcd_ann & ann_4, "4");
		s = append_ann(s, lcd_ann & ann_PRGM, " PRGM");
		s = append_ann(s, lcd_ann & ann_ALPHA, " ALPHA");
	}
	*s++ = '\0';
	return buf;
}

void HP41TextDisplay::show(void)
{
//	char buf[80];


//	std::cout << "LCD " << (status_ ? "on" : "off")
//			  << " [" << display_to_buf(buf) << "], ";
//	std::cout << "ann"
//			  << " [" << ann_to_buf(buf) << ']'
//			  << ", a=" << lcd_a
//			  << ", b=" << lcd_b
//			  << ", c=" << lcd_c
//			  << ", x=" << lcd_ann
//			  << std::endl;

	display_to_buf();
	emit sig_display(buffer_);
	emit sig_mode(ann_to_buf());
}

int HP41TextDisplay::row_map_[8] = { 0x40, 0x50, 0x20, 0x30, 0x60, -1, -1, -1 };

int HP41TextDisplay::punct_map_[4] = { ' ', '.', ':', ',' };

HP41TextDisplay::ann_t HP41TextDisplay::ann_to_buf(void) const
{
	return (ann_t) (status() ? lcd_ann : 0);
}

const unsigned short* HP41TextDisplay::display_to_buf(void) const
{
	unsigned short *buf = buffer_.data();
	int i, b;
	int row;
	unsigned tmp;

	if (status_)
	{
		for (b=0, i = (signed)DSIZE - 1; i >= 0; i--, b++)
		{
			row = (lcd_b.get(i) & 3) | (lcd_c.get(i) << 2); // 0-7
			tmp =  (row << 4) + lcd_a.get(i);

			 buf[b] = tmp + ((lcd_b.get(i) >> 2) << 8);
		}
	}
	else
		for (i = 0; i < (signed)DSIZE; i++)
			buf[i] = 0x20;
	return buf;
}

} /* namespace NEWT */
