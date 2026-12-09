/**
 * @file
 * @brief Regressionstests und Testhilfen: module fixtures.
 * @ingroup tests
 */
#pragma once
#include "RomModule.h"
#include <algorithm>
#include <cstring>

namespace ModuleFixtures {
inline std::vector<uint8_t> rom(unsigned count=1)
{
	std::vector<uint8_t> data(count*8192);
	for(unsigned page=0;page<count;++page) for(unsigned word=0;word<4096;++word)
	{
		unsigned value=(word*37+page*19)&1023;
		data[page*8192+word*2]=value>>8; data[page*8192+word*2+1]=value&255;
	}
	return data;
}
inline std::vector<uint8_t> packed(const std::array<uint16_t,4096> &words)
{
	std::vector<uint8_t> data(5120);
	for(unsigned i=0;i<4096;++i) for(unsigned bit=0;bit<10;++bit)
		if(words[i] & (1<<bit)) data[(i*10+bit)/8] |= 1<<((i*10+bit)%8);
	return data;
}
inline std::vector<uint8_t> mod(bool v2,const std::vector<NEWT::ModulePage> &pages)
{
	const unsigned pageSize=v2?8260:5188;
	std::vector<uint8_t> data(729+pages.size()*pageSize);
	auto text=[&](unsigned offset,const char *value) { std::copy(value,value+std::strlen(value),data.begin()+offset); };
	text(0,v2?"MOD2":"MOD1"); text(5,"Synthetic test module"); text(55,"T1"); text(85,"Tests");
	text(135,"Synthetic data"); text(235,"Test fixture"); data[690]=2; data[694]=1; data[696]=pages.size();
	for(unsigned i=0;i<pages.size();++i)
	{
		unsigned offset=729+i*pageSize; const auto &page=pages[i];
		text(offset,"TEST"); text(offset+20,"T001");
		data[offset+29]=page.position; data[offset+30]=page.pageGroup;
		data[offset+31]=page.bank; data[offset+32]=page.bankGroup; data[offset+35]=1;
		if(v2)
			for(unsigned word=0;word<4096;++word)
			{ data[offset+36+word*2]=page.words[word]>>8; data[offset+37+word*2]=page.words[word]&255; }
		else
		{
			auto image=packed(page.words); std::copy(image.begin(),image.end(),data.begin()+offset+36);
		}
	}
	return data;
}
}
