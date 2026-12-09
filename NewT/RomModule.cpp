/**
 * @file
 * @brief ROM-Modulformate und Platzierung auf vier Steckplätzen.
 * @ingroup core
 */
#include "RomModule.h"
#include <algorithm>
#include <cctype>
#include <functional>
#include <map>
#include <sstream>
#include <stdexcept>
#include <tuple>

namespace NEWT {
namespace {
[[noreturn]] void invalid(const std::string &message) { throw std::runtime_error(message); }

/**
 * @brief Liest ein nullterminiertes Textfeld innerhalb eines geprüften MOD-Blocks.
 * @pre offset und length liegen vollständig innerhalb von data.
 * @throws std::runtime_error Wenn die Terminierung im Feld fehlt.
 */
std::string field(const std::vector<uint8_t> &data, size_t offset, size_t length)
{
	auto begin=data.begin()+offset, end=begin+length;
	auto zero=std::find(begin,end,0);
	if(zero==end) invalid("MOD-Textfeld ist nicht abgeschlossen");
	return std::string(begin,zero);
}

/**
 * @brief Dekodiert genau 4096 10-Bit-Wörter in eine Modulseite.
 * @param page Zielseite.
 * @param input Mindestens 5120 gepackte bzw. 8192 ungepackte Bytes.
 * @param packed true für den MOD1-Bitstrom, sonst Big-Endian-16-Bit-Wörter.
 * @throws std::runtime_error Bei ungepackten Werten außerhalb des 10-Bit-Bereichs.
 */
void unpack(ModulePage &page,const uint8_t *input,bool packed)
{
	if(packed)
	{
		// MOD1 is a little-endian bit stream of 4096 ten-bit words.
		for(unsigned word=0;word<4096;++word)
		{
			unsigned bit=word*10, byte=bit/8, shift=bit%8;
			page.words[word]=((unsigned(input[byte])|(unsigned(input[byte+1])<<8))>>shift)&0x3FF;
		}
	}
	else
		for(unsigned word=0;word<4096;++word)
		{
			unsigned value=(unsigned(input[word*2])<<8)|input[word*2+1];
			if(value>0x3FF) invalid("ROM enthaelt Werte ausserhalb von 10 Bit");
			page.words[word]=value;
		}
}

/**
 * @brief Prüft MOD-Kopf, Seitendeskriptoren und Hardwareanforderungen.
 * Die Dateigröße muss exakt zur Seitenzahl passen; erst danach werden Felder
 * und ROM-Daten über berechnete Offsets gelesen.
 */
RomModule parseMod(const std::vector<uint8_t> &data)
{
	constexpr size_t header=729;
	if(data.size()<header) invalid("MOD-Dateikopf ist unvollstaendig");
	const std::string format=field(data,0,5);
	if(format!="MOD1" && format!="MOD2") invalid("Unbekanntes MOD-Format");
	const size_t pageSize=format=="MOD1"?5188:8260;
	const unsigned count=data[696];
	if(!count || count>32 || data.size()!=header+count*pageSize)
		invalid("MOD-Dateigroesse oder Seitenanzahl ist ungueltig");
	if(data[690]>7 || data[691]>10 || data[692]>4 || data[693]>3 || data[694]>1 || data[695]>1)
		invalid("Ungueltige MOD-Metadaten");
	if(data[691] || data[692] || data[693])
		invalid("Das Modul benoetigt zusaetzliche Hardware oder Speicher; unterstuetzt werden ROM-Module");
	RomModule result;
	result.format=format; result.title=field(data,5,50); result.version=field(data,55,10);
	field(data,65,20); result.author=field(data,85,50); result.copyright=field(data,135,100);
	result.license=field(data,235,200); field(data,435,255);
	for(unsigned index=0;index<count;++index)
	{
		size_t offset=header+index*pageSize;
		ModulePage page; page.name=field(data,offset,20); field(data,offset+20,9);
		page.position=data[offset+29]; page.pageGroup=data[offset+30];
		page.bank=data[offset+31]; page.bankGroup=data[offset+32];
		const unsigned position=page.position;
		if((position>15 && position!=0x1F && position!=0x2F && position!=0x3F &&
			position!=0x4F && position!=0x5F && position!=0x6F) || page.pageGroup>8 ||
			page.bank<1 || page.bank>4 || page.bankGroup>8 || data[offset+33]>1 ||
			data[offset+34]>1 || data[offset+35]>1 ||
			(page.pageGroup && position<=0x1F) || (!page.pageGroup && position>0x1F))
			invalid("Ungueltige MOD-Seitenbeschreibung");
		if(data[offset+33]) invalid("Beschreibbare Modul-ROMs werden nicht unterstuetzt");
		if(position<8) invalid("System-ROMs auf den Seiten 0 bis 7 koennen nicht als Steckmodul geladen werden");
		unpack(page,&data[offset+36],format=="MOD1");
		result.pages.push_back(std::move(page));
	}
	return result;
}

/**
 * @brief Liest vier hexadezimale Spalten: Bank, Seite, Offset und Befehlswort.
 * Doppelte Adressen und gemischte relative/feste Seiten sind ungültig;
 * Kommentare ab # und leere Zeilen werden übersprungen.
 */
RomModule parseHex(const std::vector<uint8_t> &data)
{
	RomModule result; result.format="HEX";
	std::istringstream input(std::string(data.begin(),data.end()));
	std::map<std::pair<unsigned,unsigned>,ModulePage> pages;
	std::map<std::tuple<unsigned,unsigned,unsigned>,bool> seen;
	std::string line; unsigned lineNumber=0;
	while(std::getline(input,line))
	{
		++lineNumber;
		line=line.substr(0,line.find('#'));
		if(line.find_first_not_of(" \t\r")==std::string::npos) continue;
		std::istringstream row(line); unsigned bank,page,offset,word;
		if(!(row>>std::hex>>bank>>page>>offset>>word) || bank>3 || page>15 || offset>4095 || word>1023)
			invalid("Ungueltige HEX-Zeile "+std::to_string(lineNumber)+"; erwartet: bank page offset opcode");
		std::string extra;
		if(row>>extra) invalid("Zusaetzliche Daten in HEX-Zeile "+std::to_string(lineNumber));
		if(!seen.emplace(std::make_tuple(page,bank,offset),true).second)
			invalid("Doppelte Adresse in HEX-Datei");
		auto &image=pages[{page,bank}]; image.position=page; image.bank=bank+1; image.words[offset]=word;
	}
	if(pages.empty() || pages.size()>32) invalid("HEX-Datei ist leer oder enthaelt zu viele Seiten");
	bool relative=pages.rbegin()->first.first<=7;
	if(!relative && pages.begin()->first.first<8) invalid("HEX mischt relative und feste System-/Modulseiten");
	for(auto &[address,page] : pages)
	{
		page.bankGroup=1+(relative?address.first:address.first-8)/2;
		if(relative) page.position=0x100+address.first;
		result.pages.push_back(std::move(page));
	}
	return result;
}
}

RomModule RomModule::parse(const std::vector<uint8_t> &data,const std::string &extension)
{
	if(data.empty() || data.size()>4*1024*1024) invalid("Moduldatei ist leer oder groesser als 4 MiB");
	std::string suffix=extension;
	std::transform(suffix.begin(),suffix.end(),suffix.begin(),[](unsigned char c){return std::tolower(c);});
	if(suffix==".mod" || suffix=="mod") return parseMod(data);
	if(suffix==".hex" || suffix=="hex") return parseHex(data);
	if(suffix!=".rom" && suffix!="rom" && suffix!=".41r" && suffix!="41r")
		invalid("Unterstuetzt werden MOD-, ROM- und HEX-Dateien");
	RomModule result;
	bool packed=false;
	bool unpacked=data.size()%8192==0 && data.size()/8192<=8;
	if(unpacked)
		for(size_t byte=0;byte<data.size();byte+=2)
			if(data[byte]>3) { unpacked=false; break; }
	if(!unpacked)
	{
		if(data.size()%5120 || data.size()/5120>8) invalid("ROM-Groesse muss ein Vielfaches von 8192 oder 5120 Bytes sein");
		packed=true;
	}
	const size_t size=packed?5120:8192;
	result.format=packed?"ROM (gepackt)":"ROM";
	for(unsigned i=0;i<data.size()/size;++i)
	{
		ModulePage page; page.position=0x100+i;
		unpack(page,data.data()+size*i,packed); result.pages.push_back(std::move(page));
	}
	return result;
}

std::vector<PlacedModulePage> placeModule(const RomModule &module,unsigned firstPort,unsigned lastPort)
{
	if(firstPort<1 || lastPort>4 || firstPort>lastPort || module.pages.empty() || module.pages.size()>32)
		invalid("Ungueltiger Modul-Steckplatz oder Seitenanzahl");
	const unsigned first=8+2*(firstPort-1), last=9+2*(lastPort-1);
	struct Record {unsigned index,offset;};
	struct Unit {int fixed=-1; bool even=false; unsigned family=0; std::vector<Record> records;};
	std::vector<Unit> units; std::map<unsigned,size_t> groups;
	for(unsigned i=0;i<module.pages.size();++i)
	{
		const auto &page=module.pages[i];
		if(page.bank<1 || page.bank>4 || page.bankGroup>8 || page.pageGroup>8)
			invalid("Ungueltige Modulbank oder Seitengruppe");
		bool relative=page.position>=0x100 && page.position<=0x107;
		if(!relative && (page.position<8 || (page.position>15 && page.position!=0x1F &&
			page.position!=0x2F && page.position!=0x3F && page.position!=0x4F &&
			page.position!=0x5F && page.position!=0x6F))) invalid("Ungueltige Modulposition");
		if(!relative && ((page.pageGroup && page.position<=0x1F) ||
			(!page.pageGroup && page.position>0x1F))) invalid("Ungueltige Modul-Seitengruppe");
		if(relative)
		{
			Unit unit; unit.fixed=int(first+page.position-0x100); unit.records.push_back({i,0}); units.push_back(unit);
		}
		else if(!page.pageGroup)
		{
			Unit unit; if(page.position<=15) unit.fixed=int(page.position);
			unit.records.push_back({i,0}); units.push_back(unit);
		}
		else
		{
			auto [group,created]=groups.emplace(page.pageGroup,units.size());
			if(created) units.push_back(Unit());
			auto &unit=units[group->second];
			unsigned family=page.position<=0x3F?1:page.position<=0x5F?2:3;
			if(unit.family && unit.family!=family) invalid("MOD-Seitengruppe mischt unvereinbare Positionen");
			unit.family=family; unit.even=family==2;
			unsigned offset=family==3?unit.records.size():(page.position==0x3F || page.position==0x5F?1:0);
			unit.records.push_back({i,offset});
		}
	}
	std::stable_sort(units.begin(),units.end(),[](const Unit &a,const Unit &b){
		if((a.fixed>=0)!=(b.fixed>=0)) return a.fixed>=0;
		return a.records.size()>b.records.size();
	});
	std::array<std::array<bool,4>,16> used{};
	std::array<int,16> bankGroups; bankGroups.fill(-1);
	std::vector<unsigned> addresses(module.pages.size()); unsigned attempts=0;
	std::function<bool(size_t)> solve=[&](size_t index) {
		if(++attempts>100000) return false;
		if(index==units.size())
		{
			for(unsigned page=first;page<=last;++page)
				if(std::any_of(used[page].begin(),used[page].end(),[](bool v){return v;}) && !used[page][0]) return false;
			return true;
		}
		const auto &unit=units[index];
		for(unsigned base=first;base<=last;++base)
		{
			if(unit.fixed>=0 && base!=unsigned(unit.fixed)) continue;
			if(unit.even && (base&1)) continue;
			auto oldUsed=used; auto oldGroups=bankGroups; bool fits=true;
			for(const auto &record : unit.records)
			{
				unsigned address=base+record.offset; const auto &page=module.pages[record.index];
				if(address>last || used[address][page.bank-1] ||
					(bankGroups[address]>=0 && unsigned(bankGroups[address])!=page.bankGroup)) { fits=false; break; }
				used[address][page.bank-1]=true; bankGroups[address]=page.bankGroup; addresses[record.index]=address;
			}
			if(fits && solve(index+1)) return true;
			used=oldUsed; bankGroups=oldGroups;
		}
		return false;
	};
	if(!solve(0)) invalid("Das Modul passt nicht in die gewaehlten freien Steckplaetze oder besitzt keine Basisbank");
	std::vector<PlacedModulePage> result;
	for(unsigned i=0;i<module.pages.size();++i)
	{
		const auto &page=module.pages[i];
		result.push_back({addresses[i],page.bank-1,page.bankGroup?firstPort*16+page.bankGroup:0,page.words});
	}
	return result;
}
}
