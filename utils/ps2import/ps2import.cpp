// ps2import: makes a game folder for re3 from a disc image of the PS2 version of
// Grand Theft Auto III. No files of the PC version are needed.
//
//	ps2import DISC.iso NEW_FOLDER [GAMEFILES]
//
// GAMEFILES is re3's own gamefiles folder (default: the one of the source tree).
// Nothing is downloaded and the disc image is only read.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef DISC_IMAGE	// the packages for handhelds: reads .chd files, too (PortMaster-Ports, disc/image.h)
#include DISC_IMAGE
#else
typedef std::ifstream DiscFile;
#endif

namespace fs = std::filesystem;
typedef std::vector<uint8_t> Bytes;
typedef std::vector<int16_t> Pcm;

static const char *missionNames[] = {
#include "missions.inc"
};
static const int NUM_MISSIONS = sizeof(missionNames)/sizeof(missionNames[0]);

static const struct { const char *model; int ps2, pc; } modelFlags[] = {
#include "flags.inc"
};

[[noreturn]] static void fail(const std::string &s) { throw std::runtime_error(s); }

static std::string
lower(std::string s)
{
	for(char &c : s) if(c >= 'A' && c <= 'Z') c += 'a'-'A';
	return s;
}

static uint32_t
rd32(const Bytes &b, size_t p)
{
	if(p > b.size() || b.size()-p < 4) fail("a file ends too early");
	return b[p] | b[p+1]<<8 | b[p+2]<<16 | (uint32_t)b[p+3]<<24;
}

static void
put32(Bytes &b, uint32_t v)
{
	for(int i = 0; i < 4; i++) b.push_back(v>>i*8);
}

static void set32(Bytes &b, size_t p, uint32_t v) { rd32(b, p); for(int i = 0; i < 4; i++) b[p+i] = v>>i*8; }
static float rdf(const Bytes &b, size_t p) { uint32_t v = rd32(b, p); float f; memcpy(&f, &v, 4); return f; }
static void setf(Bytes &b, size_t p, float f) { uint32_t v; memcpy(&v, &f, 4); set32(b, p, v); }
static std::string
str(const Bytes &b, size_t p, size_t n)
{
	std::string s;
	for(size_t i = 0; i < n && p+i < b.size() && b[p+i]; i++) s += (char)b[p+i];
	return s;
}

static Bytes
readFile(const fs::path &p)
{
	std::ifstream f(p, std::ios::binary);
	if(!f) fail("can't open " + p.string());
	return Bytes(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}

static void
writeFile(const fs::path &p, const void *data, size_t size)
{
	fs::create_directories(p.parent_path());
	std::ofstream f(p, std::ios::binary);
	f.write((const char*)data, size);
	f.close();
	if(!f) fail("can't write " + p.string() + " (disk full?)");
}
static void writeFile(const fs::path &p, const Bytes &b) { writeFile(p, b.data(), b.size()); }

/*
 * The disc image (ISO 9660)
 */

struct Disc
{
	struct Entry { uint64_t pos; uint32_t size; };
	DiscFile f;
	std::map<std::string, Entry> files;	// lower case, with /

	Bytes
	read(uint64_t pos, uint32_t size)
	{
		Bytes b(size);
		f.clear();
		f.seekg(pos);
		f.read((char*)b.data(), size);
		if((uint64_t)f.gcount() != size) fail("the disc image is incomplete");
		return b;
	}
	void
	walk(uint32_t sector, uint32_t size, const std::string &path, int depth)
	{
		if(depth > 8 || size > 16<<20) fail("this isn't a valid disc image");
		Bytes d = read((uint64_t)sector*2048, size);
		for(size_t p = 0; p < d.size();){
			size_t len = d[p];
			if(len == 0){	// entries don't cross sectors
				p = (p/2048 + 1)*2048;
				continue;
			}
			if(len < 34 || p+len > d.size() || 33u+d[p+32] > len) fail("this isn't a valid disc image");
			std::string n((char*)&d[p+33], d[p+32]);
			uint32_t s = rd32(d, p+2), l = rd32(d, p+10);
			bool dir = d[p+25] & 2;
			p += len;
			if(n == std::string(1, '\0') || n == "\1") continue;
			n = lower(n.substr(0, n.find(';')));
			// names become paths below: only plain ones
			if(n.empty() || n == "." || n == ".." || n.find_first_of("/\\:") != std::string::npos || n.find('\0') != std::string::npos)
				fail("a file on the disc has an invalid name");
			if(dir) walk(s, l, path+n+"/", depth+1);
			else files[path+n] = { (uint64_t)s*2048, l };
		}
	}
	Disc(const fs::path &p) : f(p, std::ios::binary)
	{
		if(!f) fail("can't open " + p.string());
		Bytes d = read(16*2048, 2048);
		if(memcmp(&d[1], "CD001", 5) != 0) fail("this isn't a disc image with 2048 byte sectors (.iso)");
		walk(rd32(d, 156+2), rd32(d, 156+10), "", 0);
	}
	bool has(const std::string &n) { return files.count(n) != 0; }
	Bytes
	get(const std::string &n)
	{
		if(!has(n)) fail("the disc has no " + n);
		return read(files[n].pos, files[n].size);
	}
	void
	extract(const std::string &n, const fs::path &to)
	{
		Entry e = files.at(n);
		fs::create_directories(to.parent_path());
		std::ofstream o(to, std::ios::binary);
		for(uint32_t p = 0; p < e.size;){
			uint32_t l = std::min(e.size-p, 8u<<20);
			Bytes b = read(e.pos+p, l);
			o.write((char*)b.data(), l);
			p += l;
		}
		o.close();
		if(!o) fail("can't write " + to.string() + " (disk full?)");
	}
};

/*
 * Sounds. The PS2 version has 61 banks of ADPCM, the PC version one big file of PCM.
 * The order in it is that of the banks, except for the pager and the mission speech,
 * which is in files of its own.
 */

struct Sound { Pcm pcm; uint32_t rate = 22050; int loop = -1; };

struct Bank
{
	Bytes sdt, raw;
	int count() const { return sdt.size()/12; }
	Sound
	get(int i, bool padded) const
	{
		static const int coef[5][2] = { { 0, 0 }, { 60, 0 }, { 115, -52 }, { 98, -55 }, { 122, -60 } };
		Sound s;
		uint32_t pos = rd32(sdt, i*12), size = rd32(sdt, i*12+4);
		s.rate = rd32(sdt, i*12+8);
		if(size != 0 && (pos > raw.size() || size > raw.size()-pos)) fail("a sound bank is damaged");
		int a = 0, b = 0;
		// the first block is always empty
		for(uint32_t p = pos+16; p+16 <= pos+size; p += 16){
			int shift = raw[p]&15, filter = std::min(raw[p]>>4, 4);
			if(raw[p+1] == 7) break;	// end mark, no sound
			if(raw[p+1] == 6) s.loop = s.pcm.size();
			for(int j = 4; j < 32; j++){
				int n = raw[p+j/2]>>(j&1)*4 & 15;
				if(n > 7) n -= 16;
				int v = (n*4096>>shift) + ((a*coef[filter][0] + b*coef[filter][1] + 32)>>6);
				v = std::max(-32768, std::min(32767, v));
				b = a;
				a = v;
				s.pcm.push_back(v);
			}
		}
		if(padded){	// to whole sectors
			size_t n = s.pcm.size();
			while(n > 0 && abs(s.pcm[n-1]) <= 8) n--;
			s.pcm.resize(n);
		}
		if(s.pcm.empty()) s.pcm.resize(28);
		if(s.rate == 0) s.rate = 22050;
		return s;
	}
};

static const int NUM_BANKS = 61;
static const int FIRST_MISSION = 3033, NUM_SOUNDS = FIRST_MISSION+NUM_MISSIONS;	// of the PS2 version
static const int NUM_SAMPLES = 3032;	// of the PC version
static const int PAGER = 653, PAGER_PC = 458, CAT = 594;
static const size_t PED_BLOCKSIZE = 79000;	// the game's buffer for a voice, see sampman.h

// These have a lower rate than on the PC. The game plays many sounds at a fixed speed
// which is made for the rates there, so they are converted: first, last, rate
static const int faster[][3] = {
	{ 20, 20, 16000 }, { 24, 24, 22050 }, { 65, 65, 40000 }, { 98, 100, 6000 }, { 121, 121, 6000 },
	{ 159, 166, 6000 }, { 188, 188, 11007 }, { 189, 279, 11025 }, { 283, 283, 27200 }, { 304, 304, 6000 },
	{ 308, 308, 6000 }, { 338, 339, 32000 }, { 372, 377, 32000 }, { 386, 387, 32000 }, { 390, 404, 6000 },
	{ 406, 407, 6000 }, { 410, 410, 11031 }, { 411, 413, 6000 }, { 416, 419, 6000 }, { 423, 425, 6000 },
	{ 432, 441, 6000 }, { 443, 446, 6000 }, { 456, 456, 40000 }, { 565, 593, 11025 }
};
// These go on until they are stopped, but aren't marked so on the disc
static const int endless[] = { 405, 407, 410, 438 };

static void
resample(Sound &s, uint32_t rate)
{
	if(rate <= s.rate) return;
	Pcm to((uint64_t)s.pcm.size()*rate/s.rate);
	for(size_t i = 0; i < to.size(); i++){
		uint64_t p = (uint64_t)i*s.rate;
		size_t j = p/rate;
		int a = s.pcm[j], b = j+1 < s.pcm.size() ? s.pcm[j+1] : s.loop >= 0 ? s.pcm[s.loop] : a;
		to[i] = a + (int)((int64_t)(b-a)*(int64_t)(p%rate)/rate);
	}
	if(s.loop > 0) s.loop = (uint64_t)s.loop*rate/s.rate;
	s.pcm = to;
	s.rate = rate;
}

static void
wav(const fs::path &p, const Sound &s)
{
	Bytes b;
	uint32_t n = s.pcm.size()*2;
	auto tag = [&](const char *t) { b.insert(b.end(), t, t+4); };
	tag("RIFF"); put32(b, 36+n); tag("WAVE"); tag("fmt "); put32(b, 16); put32(b, 1 | 1<<16);
	put32(b, s.rate); put32(b, s.rate*2); put32(b, 2 | 16<<16); tag("data"); put32(b, n);
	for(int16_t v : s.pcm){ b.push_back(v); b.push_back((uint16_t)v>>8); }
	writeFile(p, b);
}

static void
convertSounds(Disc &disc, const fs::path &out)
{
	std::vector<Bank> banks(NUM_BANKS);
	std::vector<std::pair<int,int>> order;	// bank, number
	for(int i = 0; i < NUM_BANKS; i++){
		std::string n = "audio/set" + std::to_string(i/10) + "/sfx" + std::to_string(i);
		banks[i].sdt = disc.get(n+".sdt");
		banks[i].raw = disc.get(n+".raw");
		for(int j = 0; j < banks[i].count(); j++) order.push_back({ i, j });
	}
	if(banks[0].count() != 345 || banks[60].count() != 2675 || (int)order.size() != NUM_SOUNDS)
		fail("the sounds are arranged differently on this disc, only the American version (SLUS-20062) is known");
	auto sound = [&](int i) { return banks[order[i].first].get(order[i].second, order[i].first == 60); };

	std::vector<int> pc;	// the disc's number of every sound of the PC version
	for(int i = 0; i < FIRST_MISSION; i++){
		if((int)pc.size() == PAGER_PC) pc.push_back(PAGER);
		if(i != PAGER && i != CAT) pc.push_back(i);
	}
	if((int)pc.size() != NUM_SAMPLES) fail("the sounds are arranged differently on this disc");

	Bytes sdt;
	fs::create_directories(out/"audio");
	std::ofstream raw(out/"audio/sfx.raw", std::ios::binary);
	uint32_t pos = 0;
	for(int i : pc){
		Sound s = sound(i);
		for(int e : endless) if(i == e && s.loop < 0) s.loop = 0;
		for(auto &f : faster) if(i >= f[0] && i <= f[1]) resample(s, f[2]);
		if(order[i].first == 60 && s.pcm.size() > PED_BLOCKSIZE/2) fail("a voice is too long");
		Bytes b;
		b.reserve(s.pcm.size()*2);
		for(int16_t v : s.pcm){ b.push_back(v); b.push_back((uint16_t)v>>8); }
		raw.write((char*)b.data(), b.size());
		put32(sdt, pos);
		put32(sdt, b.size());
		put32(sdt, s.rate);
		put32(sdt, s.loop > 0 ? s.loop*2 : 0);
		put32(sdt, s.loop >= 0 ? b.size()-2 : (uint32_t)-1);
		pos += b.size();
	}
	raw.close();
	if(!raw) fail("can't write the sounds (disk full?)");
	writeFile(out/"audio/sfx.sdt", sdt);

	wav(out/"audio/cat1.wav", sound(CAT));
	for(int i = 0; i < NUM_MISSIONS; i++)
		wav(out/"audio"/(std::string(missionNames[i])+".wav"), sound(FIRST_MISSION+i));
}

/*
 * Animations. The PC version has walking and running sideways and backwards for its
 * mouse controls. Make them from the ones that go forwards.
 */

struct Anim { std::string name; Bytes data; };	// data: the DGAN chunk
struct AnimFile
{
	Bytes head;
	std::vector<Anim> anims;

	static size_t pad(size_t n) { return (n+3)&~(size_t)3; }
	AnimFile(const Bytes &b)
	{
		if(str(b, 0, 4) != "ANPK") fail("unknown animation file");
		size_t p = 16+pad(rd32(b, 12));
		int n = rd32(b, 16);
		if(p > b.size()) fail("damaged animation file");
		head.assign(b.begin(), b.begin()+p);
		for(int i = 0; i < n; i++){
			if(str(b, p, 4) != "NAME") fail("damaged animation file");
			Anim a;
			uint32_t l = rd32(b, p+4);
			a.name = str(b, p+8, l);
			p += 8+pad(l);
			l = rd32(b, p+4);
			if(str(b, p, 4) != "DGAN" || l > b.size()-p-8) fail("damaged animation file");
			a.data.assign(b.begin()+p, b.begin()+p+8+l);
			p += 8+l;
			anims.push_back(a);
		}
	}
	Bytes
	save() const
	{
		Bytes b = head;
		set32(b, 16, anims.size());
		for(const Anim &a : anims){
			b.insert(b.end(), { 'N', 'A', 'M', 'E' });
			put32(b, a.name.size()+1);
			size_t p = b.size();
			b.insert(b.end(), a.name.begin(), a.name.end());
			b.resize(p+pad(a.name.size()+1));
			b.insert(b.end(), a.data.begin(), a.data.end());
		}
		set32(b, 4, b.size()-8);
		return b;
	}
	const Anim*
	find(const std::string &n) const
	{
		for(const Anim &a : anims) if(lower(a.name) == n) return &a;
		return nullptr;
	}
};

enum Way { SAME, LEFT, RIGHT, BACK };

static Bytes
turnAnim(const Bytes &src, Way way, float slower)
{
	Bytes d = src;
	size_t p = 8+8+AnimFile::pad(rd32(d, 12));	// first CPAN
	int nodes = rd32(d, 16);
	bool moved = false;
	auto each = [&](std::function<void(size_t, int, int, bool)> f){
		size_t q = p;
		for(int i = 0; i < nodes; i++){
			if(str(d, q, 4) != "CPAN") fail("damaged animation");
			size_t next = q+8+rd32(d, q+4), a = q+8;
			int frames = rd32(d, a+36);
			size_t k = a+8+AnimFile::pad(rd32(d, a+4));
			if(frames > 0 && k+8 < next){
				std::string t = str(d, k, 4);
				int size = t == "KRTS" ? 44 : t == "KRT0" ? 32 : t == "KR00" ? 20 : 0;
				if(size == 0 || k+8+(size_t)size*frames > d.size()) fail("damaged animation");
				f(k+8, size, frames, size > 20);
			}
			q = next;
		}
	};
	each([&](size_t k, int size, int frames, bool translation){
		if(way == BACK){
			Bytes o(d.begin()+k, d.begin()+k+size*frames);
			float end = rdf(o, size*(frames-1)+size-4);
			for(int i = 0; i < frames; i++){
				memcpy(&d[k+i*size], &o[(frames-1-i)*size], size);
				setf(d, k+i*size+size-4, end - rdf(o, (frames-1-i)*size+size-4));
			}
		}
		if(slower != 1.0f)
			for(int i = 0; i < frames; i++) setf(d, k+i*size+size-4, rdf(d, k+i*size+size-4)*slower);
		if(!translation || moved) return;
		moved = true;	// the first one is the root, which carries the movement
		float y0 = rdf(d, k+20);
		float yn = rdf(d, k+size*(frames-1)+20);
		if(frames > 1 && fabsf(yn-y0) > 0.05f)
			for(int i = 0; i < frames; i++){
				size_t v = k+i*size+16;
				float x = rdf(d, v), y = rdf(d, v+4);
				if(way == BACK) setf(d, v+4, y-y0);	// starts where the others do
				else if(way == LEFT){ setf(d, v, x-(y-y0)); setf(d, v+4, y0); }
				else if(way == RIGHT){ setf(d, v, x+(y-y0)); setf(d, v+4, y0); }
			}
	});
	return d;
}

static int
addAnims(AnimFile &f, const AnimFile &from, const std::vector<std::vector<std::string>> &list)
{
	int n = 0;
	for(auto &l : list){
		if(f.find(l[0])) continue;
		const Anim *a = nullptr;
		for(size_t i = 1; i < l.size() && !a; i++) if((a = f.find(l[i])) == nullptr) a = from.find(l[i]);
		if(!a) fail("the disc lacks the animation " + l[1]);
		auto ends = [&](const char *e) { return l[0].size() > strlen(e) && l[0].compare(l[0].size()-strlen(e), std::string::npos, e) == 0; };
		Way way = ends("_left") ? LEFT : ends("_right") ? RIGHT : ends("_back") ? BACK : SAME;
		// as fast as on the PC: running sideways is slower than forwards, walking faster
		bool run = l[0].compare(0, 4, "run_") == 0, walk = l[0].compare(0, 5, "walk_") == 0 && l[1] != "walk_start";
		Bytes d = way == SAME ? a->data : turnAnim(a->data, way, run ? 1.43f : walk ? 0.8f : 1.0f);
		f.anims.push_back({ l[0], d });
		n++;
	}
	return n;
}

static void
makeAnims(const fs::path &out)
{
	AnimFile ped(readFile(out/"anim/ped.ifp"));
	std::vector<std::vector<std::string>> list;
	for(const char *way : { "_left", "_right", "_back" }){
		std::string w = way;
		list.push_back({ "walk_player"+w, "walk_player" });
		list.push_back({ way[1] == 'b' ? "run_player_back" : "run"+w, "run_player" });
		list.push_back({ "walk_start"+w, "walk_start" });
		list.push_back({ "walk_rocket"+w, "walk_rocket" });
		list.push_back({ "run_rocket"+w, "run_rocket" });
		list.push_back({ "walkst_rocket"+w, "walk_start_rocket" });
	}
	int n = addAnims(ped, ped, list);
	// the game wants these too, but never plays them
	std::vector<std::vector<std::string>> unused;
	for(const char *weapon : { "punch", "bat", "uzi", "pump", "ak", "m16", "rocket" })
		unused.push_back({ std::string("fps_")+weapon, "idle_stance" });
	addAnims(ped, ped, unused);
	writeFile(out/"anim/ped.ifp", ped.save());
	printf("  %d movements made that only the PC version has\n", n);
}

/*
 * Textures that only the PC version has
 */

struct Txd
{
	Bytes b;
	struct Tex { std::string name; size_t pos, size; };
	std::vector<Tex> tex;
	size_t end;	// behind the last texture

	Txd(const Bytes &data) : b(data)
	{
		if(rd32(b, 0) != 0x16) fail("unknown texture file");
		size_t p = 12, e = std::min(b.size(), (size_t)12+rd32(b, 4));
		end = 12+12+rd32(b, 16);
		while(p+12 <= e){
			uint32_t t = rd32(b, p), s = rd32(b, p+4);
			if(s > e-p-12) break;
			if(t == 0x15){
				bool ps2 = str(b, p+24, 4) == "PS2";
				size_t name = ps2 ? p+24+8+12 : p+24+8;
				tex.push_back({ lower(str(b, name, 32)), p, 12+(size_t)s });
				end = p+12+s;
			}
			p += 12+s;
		}
	}
	bool has(const std::string &n) { return std::any_of(tex.begin(), tex.end(), [&](const Tex &t) { return t.name == n; }); }
	void
	add(const std::string &n, const Bytes &chunk)
	{
		b.insert(b.begin()+end, chunk.begin(), chunk.end());
		tex.push_back({ n, end, chunk.size() });
		end += chunk.size();
		set32(b, 4, rd32(b, 4)+chunk.size());
		size_t cnt = 24;	// 16 bit
		int v = (b[cnt] | b[cnt+1]<<8)+1;
		b[cnt] = v; b[cnt+1] = v>>8;
	}
	// the one texture of a file with one
	void
	rename(const std::string &n)
	{
		if(tex.size() != 1 || n.size() > 31) fail("unknown texture file");
		size_t name = tex[0].pos+24+(str(b, tex[0].pos+24, 4) == "PS2" ? 20 : 8);
		// strings of the PS2 version may be shorter than 32 bytes
		size_t room = str(b, tex[0].pos+24, 4) == "PS2" ? rd32(b, name-8) : 32;
		if(room <= n.size()) fail("unknown texture file");
		std::fill(b.begin()+name, b.begin()+name+room, 0);
		std::copy(n.begin(), n.end(), b.begin()+name);
	}
};

static void
makeTextures(const fs::path &out, const fs::path &gamefiles)
{
	// re3 has its own textures of the menu and the mouse, and some that aren't on the disc
	for(const char *n : { "models/generic.txd", "models/particle.txd" }){
		Txd t(readFile(out/n)), own(readFile(gamefiles/n));
		for(auto &o : own.tex)
			if(!t.has(o.name)) t.add(o.name, Bytes(own.b.begin()+o.pos, own.b.begin()+o.pos+o.size));
		writeFile(out/n, t.b);
	}
	// the picture while loading
	for(const char *n : { "mainsc1", "mainsc2" }){
		Txd t(readFile(out/"txd/loadsc0.txd"));
		t.rename(n);
		writeFile(out/"txd"/(std::string(n)+".txd"), t.b);
	}
}

/*
 * The small font of the PS2 version has the buttons of its controller and other signs
 * where the texts of the PC version have characters
 */

struct Glyph { uint8_t a[40][32]; };	// alpha, 0-128

struct Font	// a 512x512 texture of the PS2 with 16 colours
{
	Bytes &b;
	size_t px, pal;

	Font(Bytes &b, size_t chunk, size_t size) : b(b)
	{
		size_t p = chunk+12, end = chunk+size;
		px = 0;
		p += 12+rd32(b, p+4);	// PS2, filter
		p += 12+rd32(b, p+4);	// name
		p += 12+rd32(b, p+4);	// mask
		p += 12;
		if(p+76+12+131152+144 > end || rd32(b, p+12) != 512 || rd32(b, p+16) != 512 || rd32(b, p+20) != 4) return;
		p += 12+rd32(b, p+4);
		if(rd32(b, p+4) != 131152+144) return;
		px = p+12+80;
		pal = p+12+131152+80;
	}
	size_t nibble(int x, int y) { return y*512 + x; }
	int
	get(int x, int y)
	{
		size_t n = nibble(x, y);
		return b[pal + 4*(b[px+n/2]>>(n&1)*4 & 15) + 3];
	}
	void
	set(int x, int y, int a)
	{
		size_t n = nibble(x, y);
		int best = 0;
		for(int i = 1; i < 16; i++)
			if(abs(b[pal+4*i+3]-a) < abs(b[pal+4*best+3]-a)) best = i;
		uint8_t &c = b[px+n/2];
		c = n&1 ? (c&15) | best<<4 : (c&0xf0) | best;
	}
	Glyph
	read(char c)
	{
		Glyph g;
		for(int y = 0; y < 40; y++) for(int x = 0; x < 32; x++) g.a[y][x] = get((c-32)%16*32+x, (c-32)/16*40+y);
		return g;
	}
	void
	write(char c, const Glyph &g)
	{
		for(int y = 0; y < 40; y++) for(int x = 0; x < 32; x++) set((c-32)%16*32+x, (c-32)/16*40+y, g.a[y][x]);
	}
};

static Glyph
moved(const Glyph &g, int dx, int dy)
{
	Glyph r = {};
	for(int y = 0; y < 40; y++) for(int x = 0; x < 32; x++)
		if(y-dy >= 0 && y-dy < 40 && x-dx >= 0 && x-dx < 32) r.a[y][x] = g.a[y-dy][x-dx];
	return r;
}

static Glyph
both(Glyph a, const Glyph &b)
{
	for(int y = 0; y < 40; y++) for(int x = 0; x < 32; x++) a.a[y][x] = std::max(a.a[y][x], b.a[y][x]);
	return a;
}

static Glyph
mirrored(const Glyph &g)
{
	int l = 32, h = -1;
	for(int y = 0; y < 40; y++) for(int x = 0; x < 32; x++) if(g.a[y][x] > 16){ l = std::min(l, x); h = std::max(h, x); }
	Glyph r = {};
	for(int y = 0; y < 40; y++) for(int x = l; x <= h; x++) r.a[y][x] = g.a[y][l+h-x];
	return r;
}

static Glyph
upsideDown(const Glyph &g)
{
	int t = 40, u = -1;
	for(int y = 0; y < 40; y++) for(int x = 0; x < 32; x++) if(g.a[y][x] > 16){ t = std::min(t, y); u = std::max(u, y); }
	Glyph r = {};
	for(int y = t; y <= u; y++) for(int x = 0; x < 32; x++) r.a[y][x] = g.a[t+u-y][x];
	return r;
}

struct Line { float x0, y0, x1, y1; };
static Glyph
lines(const std::vector<Line> &list, float thick)
{
	Glyph g = {};
	for(int y = 0; y < 40; y++) for(int x = 0; x < 32; x++)
		for(const Line &l : list){
			float dx = l.x1-l.x0, dy = l.y1-l.y0, px = x+.5f-l.x0, py = y+.5f-l.y0;
			float t = std::max(0.0f, std::min(1.0f, (px*dx+py*dy)/(dx*dx+dy*dy)));
			float d = hypotf(px-t*dx, py-t*dy);
			g.a[y][x] = std::max<int>(g.a[y][x], 128*std::max(0.0f, std::min(1.0f, thick/2+.5f-d)));
		}
	return g;
}

static void
arrangeFont(const fs::path &out)
{
	Txd txd(readFile(out/"models/fonts.txd"));
	for(auto &t : txd.tex){
		if(t.name != "font2") continue;
		Font f(txd.b, t.pos, t.size);
		if(f.px == 0) break;
		Glyph minus = f.read('-'), comma = f.read(','), dots = f.read(':'), close = f.read(']');
		f.write('/', mirrored(f.read('\\')));
		f.write('[', mirrored(upsideDown(close)));
		f.write('=', both(moved(minus, 0, -4), moved(minus, 0, 4)));
		int top = 40, split = 0;	// the upper dot, with a comma below it
		for(int y = 0; y < 40; y++) for(int x = 0; x < 32; x++) if(dots.a[y][x] > 16) top = std::min(top, y);
		for(split = top; split < 40; split++){
			bool empty = true;
			for(int x = 0; x < 32; x++) empty &= dots.a[split][x] <= 16;
			if(empty) break;
		}
		for(int y = split; y < 40; y++) for(int x = 0; x < 32; x++) dots.a[y][x] = 0;
		f.write(';', both(dots, comma));
		f.write('#', lines({ { 11, 8, 6, 27 }, { 18, 8, 13, 27 }, { 5, 14, 21, 14 }, { 3, 21, 19, 21 } }, 3));
		f.write('*', lines({ { 11, 7, 9, 17 }, { 5.5f, 9.5f, 14.5f, 14.5f }, { 5, 14.5f, 15, 9.5f } }, 2.5f));
		writeFile(out/"models/fonts.txd", txd.b);
		return;
	}
	printf("  Note: unknown font, some characters will look wrong\n");
}

/*
 * The PC version loads a list of common things before that of the city
 */

static void
splitLists(const fs::path &out)
{
	Bytes b = readFile(out/"data/gta3.dat");
	std::string common, city, line;
	for(size_t i = 0; i <= b.size(); i++){
		if(i < b.size() && b[i] != '\n'){
			line += (char)b[i];
			continue;
		}
		std::string l = lower(line);
		bool c = l.compare(0, 10, "texdiction") == 0 || l.compare(0, 9, "modelfile") == 0 ||
			l.find("default.ide") != std::string::npos || l.find("vehicles.col") != std::string::npos ||
			l.find("weapons.col") != std::string::npos;
		if(i < b.size() || !line.empty()) (c ? common : city) += line + "\n";
		line.clear();
	}
	writeFile(out/"data/default.dat", common.data(), common.size());
	writeFile(out/"data/gta3.dat", city.data(), city.size());
}

/*
 * The game draws like the PC version, which needs some models marked differently
 */

static void
correctFlags(const fs::path &out)
{
	Bytes b = readFile(out/"data/maps/gta3.ide");
	std::string text, line, section;
	size_t n = 0;
	for(size_t i = 0; i < b.size(); i++){
		line += (char)b[i];
		if(b[i] != '\n' && i+1 < b.size()) continue;
		std::string l = lower(line);
		l.erase(std::remove_if(l.begin(), l.end(), [](char c){ return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }), l.end());
		if(l == "end") section.clear();
		else if(section.empty()) section = l;
		else if(section == "objs"){
			// id, model, txd, meshes, distances, flags
			size_t p = l.find(','), q = p == l.npos ? p : l.find(',', p+1);
			if(q != l.npos)
				for(const auto &f : modelFlags){
					if(l.compare(p+1, q-p-1, f.model) != 0) continue;
					size_t last = l.rfind(',')+1, at = line.rfind(',')+1;
					if(l.substr(last) != std::to_string(f.ps2)) continue;
					line.replace(line.find_first_of("0123456789", at), l.size()-last, std::to_string(f.pc));
					n++;
				}
		}
		text += line;
		line.clear();
	}
	writeFile(out/"data/maps/gta3.ide", text.data(), text.size());
	printf("  %zu models corrected\n", n);
}

static bool started;

static void
run(const fs::path &iso, const fs::path &out, const fs::path &gamefiles)
{
	if(!fs::is_directory(gamefiles/"TEXT")) fail("re3's gamefiles folder isn't at " + gamefiles.string() + ", give it as the third argument");
	if(fs::exists(out) && !fs::is_empty(out)) fail(out.string() + " isn't empty, please name a new folder");
	Disc disc(iso);
	for(const char *n : { "models/gta3.img", "models/gta3.dir", "data/main.scm", "data/maps/gta3.ide", "anim/ped.ifp", "anim/cuts.img", "audio/music/head.vb" })
		if(!disc.has(n)) fail(std::string("this isn't the PS2 version of GTA III, there is no ") + n);
	if(!disc.has("slus_200.62")) printf("Note: only the American version (SLUS-20062) was tested\n");

	uint64_t need = 0;
	auto wanted = [](const std::string &n) {
		for(const char *d : { "audio/set", "models/gta3_" })	// converted below; copies, for speed on the disc
			if(n.compare(0, strlen(d), d) == 0) return false;
		for(const char *d : { "anim/", "audio/", "data/", "models/", "text/", "txd/" })
			if(n.compare(0, strlen(d), d) == 0) return true;
		return false;
	};
	for(auto &f : disc.files) if(wanted(f.first)) need += f.second.size;
	need += 250<<20;	// sounds
	fs::create_directories(out);
	if(fs::space(out).available < need) fail("not enough space, " + std::to_string(need>>20) + " MB are needed");

	started = true;
	printf("Copying files...\n"); fflush(stdout);
	for(auto &e : fs::recursive_directory_iterator(gamefiles)){	// re3's own ones
		if(!e.is_regular_file()) continue;
		fs::path to = out/lower(e.path().lexically_relative(gamefiles).generic_string());
		fs::create_directories(to.parent_path());
		fs::copy_file(e.path(), to);
	}
	for(auto &f : disc.files){
		if(!wanted(f.first)) continue;
		// re3's have the same texts and those of its menus, and particles that re3 knows
		if((f.first.compare(0, 5, "text/") == 0 || f.first == "data/particle.cfg") && fs::exists(out/f.first)) continue;
		disc.extract(f.first, out/f.first);
	}
	printf("Converting sounds...\n"); fflush(stdout);
	convertSounds(disc, out);
	printf("Adding what only the PC version has...\n"); fflush(stdout);
	splitLists(out);
	correctFlags(out);
	makeAnims(out);
	makeTextures(out, gamefiles);
	arrangeFont(out);
	for(const char *d : { "mp3", "skins", "userfiles" }) fs::create_directories(out/d);
	const char ini[] = "[PS2]\nGraphics=1\n";
	writeFile(out/"re3.ini", ini, sizeof(ini)-1);
}

int
main(int argc, char *argv[])
{
#ifdef RE3_GAMEFILES
	const char *gamefiles = RE3_GAMEFILES;
#else
	const char *gamefiles = "gamefiles";
#endif
	if(argc < 3 || argc > 4){
		fprintf(stderr, "Usage: %s DISC.iso NEW_FOLDER [GAMEFILES]\n"
			"Makes a game folder for re3 from your PS2 disc of GTA III.\n", argv[0]);
		return 2;
	}
	try{
		run(argv[1], argv[2], argc > 3 ? argv[3] : gamefiles);
	}catch(const std::exception &e){
		fprintf(stderr, "Error: %s\n", e.what());
		if(started) fprintf(stderr, "%s is unfinished, delete it before the next try\n", argv[2]);
		return 1;
	}
	printf("Done. Put the re3 executable into %s and start it there.\n", argv[2]);
	return 0;
}
