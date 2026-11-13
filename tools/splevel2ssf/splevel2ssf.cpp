// splevel2ssf - convert original SimplePlatformer .splevel files (Boost.Serialization
// text archives written by Katy Coe's level editor) into the flat "key:value" .ssf
// format used by Simple2DPlatformLevelEditor and simpleplatformer.
//
// Usage:  splevel2ssf <input.splevel> <output.ssf>
//
// Archive layout (Boost text archive, library version 9):
//
//   22 serialization::archive 9      header
//   0 0                              LevelDefinition class info
//   <playerStartX> <playerStartY>
//   0 0                              std::vector<GeometryDefinition> class info
//   <count> <item_version>
//   0 1                              GeometryDefinition class info (first element only)
//   <29 fields> * count              same field order as the .ssf format
//   1000 <wchar_t * 1000>            background filename (NUL terminated, rest is junk)
//   1000 <wchar_t * 1000>            mediumground filename
//
// Exit code is 0 on success, 1 on any parse/validation error.

#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
	struct Tokens
	{
		std::vector<std::string> t;
		size_t pos = 0;

		bool More() const { return pos < t.size(); }

		const std::string& Next(const char* what)
		{
			if (!More())
				throw std::runtime_error(std::string("unexpected end of archive reading ") + what);
			return t[pos++];
		}

		long long Int(const char* what)
		{
			const std::string& s = Next(what);
			char* end = nullptr;
			const long long v = std::strtoll(s.c_str(), &end, 10);
			if (end == s.c_str() || *end != '\0')
				throw std::runtime_error("expected integer for " + std::string(what) + ", got '" + s + "' at token " + std::to_string(pos - 1));
			return v;
		}

		double Real(const char* what)
		{
			const std::string& s = Next(what);
			char* end = nullptr;
			const double v = std::strtod(s.c_str(), &end);
			if (end == s.c_str() || *end != '\0')
				throw std::runtime_error("expected number for " + std::string(what) + ", got '" + s + "' at token " + std::to_string(pos - 1));
			return v;
		}

		void Expect(long long value, const char* what)
		{
			const long long v = Int(what);
			if (v != value)
				throw std::runtime_error("expected " + std::to_string(value) + " for " + what + ", got " + std::to_string(v) + " at token " + std::to_string(pos - 1));
		}

		// Boost serializes a fixed WCHAR[N] array as N followed by N integers
		std::string WideString(const char* what)
		{
			const long long n = Int(what);
			if (n <= 0 || n > 100000)
				throw std::runtime_error("bad string length " + std::to_string(n) + " for " + what);

			std::string s;
			bool terminated = false;
			for (long long i = 0; i < n; i++)
			{
				const long long c = Int(what);
				if (terminated) continue;      // junk after the terminator
				if (c == 0) { terminated = true; continue; }
				if (c < 32 || c > 126)
					throw std::runtime_error(std::string("non-ASCII character in ") + what);
				s += static_cast<char>(c);
			}
			return s;
		}
	};

	struct Def
	{
		long long surface, topLeftX, topLeftY, width, height, shape;
		double scaleX, scaleY; long long scalePoint;
		double skewAngleX, skewAngleY; long long skewPoint;
		double rotAngle; long long rotPoint;
		long long moving;
		long long moveFuncX, moveIntervalX; double moveAmplitudeX, moveBaseX, moveCropLowerX, moveCropUpperX; long long moveCycleTypeX;
		long long moveFuncY, moveIntervalY; double moveAmplitudeY, moveBaseY, moveCropLowerY, moveCropUpperY; long long moveCycleTypeY;
	};

	Def ReadDef(Tokens& tk)
	{
		Def d;
		d.surface = tk.Int("surface");
		d.topLeftX = tk.Int("topLeftX"); d.topLeftY = tk.Int("topLeftY");
		d.width = tk.Int("width"); d.height = tk.Int("height");
		d.shape = tk.Int("shape");
		d.scaleX = tk.Real("scaleX"); d.scaleY = tk.Real("scaleY"); d.scalePoint = tk.Int("scalePoint");
		d.skewAngleX = tk.Real("skewAngleX"); d.skewAngleY = tk.Real("skewAngleY"); d.skewPoint = tk.Int("skewPoint");
		d.rotAngle = tk.Real("rotAngle"); d.rotPoint = tk.Int("rotPoint");
		d.moving = tk.Int("moving");
		d.moveFuncX = tk.Int("moveFuncX"); d.moveIntervalX = tk.Int("moveIntervalX");
		d.moveAmplitudeX = tk.Real("moveAmplitudeX"); d.moveBaseX = tk.Real("moveBaseX");
		d.moveCropLowerX = tk.Real("moveCropLowerX"); d.moveCropUpperX = tk.Real("moveCropUpperX");
		d.moveCycleTypeX = tk.Int("moveCycleTypeX");
		d.moveFuncY = tk.Int("moveFuncY"); d.moveIntervalY = tk.Int("moveIntervalY");
		d.moveAmplitudeY = tk.Real("moveAmplitudeY"); d.moveBaseY = tk.Real("moveBaseY");
		d.moveCropLowerY = tk.Real("moveCropLowerY"); d.moveCropUpperY = tk.Real("moveCropUpperY");
		d.moveCycleTypeY = tk.Int("moveCycleTypeY");

		// Sanity checks so a mis-aligned parse fails loudly instead of producing junk
		if (d.surface < 0 || d.surface > 4) throw std::runtime_error("surface out of range: " + std::to_string(d.surface));
		if (d.shape < 0 || d.shape > 1) throw std::runtime_error("shape out of range: " + std::to_string(d.shape));
		if (d.width <= 0 || d.height <= 0) throw std::runtime_error("non-positive width/height");
		for (long long p : { d.scalePoint, d.skewPoint, d.rotPoint })
			if (p < 0 || p > 4) throw std::runtime_error("transform point out of range");
		if (d.moving != 0 && d.moving != 1) throw std::runtime_error("moving flag not 0/1");
		for (long long f : { d.moveFuncX, d.moveFuncY })
			if (f < 0 || f > 3) throw std::runtime_error("movement function out of range");
		for (long long c : { d.moveCycleTypeX, d.moveCycleTypeY })
			if (c < 0 || c > 2) throw std::runtime_error("cycle type out of range");
		return d;
	}

	// Same number formatting as Simple2DPlatformLevelEditor's LevelFile.h
	std::string F(double v) { char b[64]; std::snprintf(b, sizeof(b), "%.9g", static_cast<float>(v)); return b; }
	std::string D(double v) { char b[64]; std::snprintf(b, sizeof(b), "%.17g", v); return b; }
}

int main(int argc, char** argv)
{
	if (argc != 3)
	{
		std::fprintf(stderr, "usage: splevel2ssf <input.splevel> <output.ssf>\n");
		return 1;
	}

	try
	{
		std::ifstream in(argv[1]);
		if (!in) throw std::runtime_error(std::string("cannot open ") + argv[1]);

		Tokens tk;
		for (std::string s; in >> s; ) tk.t.push_back(s);

		// Header
		if (tk.Next("signature length") != "22" || tk.Next("signature") != "serialization::archive")
			throw std::runtime_error("not a Boost text archive");
		const long long libVersion = tk.Int("library version");
		if (libVersion != 9)
			throw std::runtime_error("unsupported Boost archive library version " + std::to_string(libVersion));

		tk.Expect(0, "level tracking"); tk.Expect(0, "level version");

		const double playerStartX = tk.Real("playerStartX");
		const double playerStartY = tk.Real("playerStartY");

		tk.Expect(0, "vector tracking"); tk.Expect(0, "vector version");
		const long long count = tk.Int("object count");
		if (count < 0 || count > 100000) throw std::runtime_error("bad object count");
		tk.Int("item version");

		std::vector<Def> defs;
		for (long long i = 0; i < count; i++)
		{
			if (i == 0) { tk.Int("geometry tracking"); tk.Int("geometry version"); }
			try { defs.push_back(ReadDef(tk)); }
			catch (const std::exception& e) { throw std::runtime_error("object " + std::to_string(i) + ": " + e.what()); }
		}

		const std::string bg = tk.WideString("backgroundFilename");
		const std::string mg = tk.WideString("mediumgroundFilename");

		std::ostringstream o;
		o << "version:0\n";
		o << "playerStartX:" << std::llround(playerStartX) << "\n";
		o << "playerStartY:" << std::llround(playerStartY) << "\n";
		o << "numWorldObjects:" << defs.size() << "\n";
		for (const Def& d : defs)
		{
			o << "surface:" << d.surface << "\n";
			o << "topLeftX:" << d.topLeftX << "\n" << "topLeftY:" << d.topLeftY << "\n";
			o << "width:" << d.width << "\n" << "height:" << d.height << "\n";
			o << "shape:" << d.shape << "\n";
			o << "scaleX:" << F(d.scaleX) << "\n" << "scaleY:" << F(d.scaleY) << "\n" << "scalePoint:" << d.scalePoint << "\n";
			o << "skewAngleX:" << F(d.skewAngleX) << "\n" << "skewAngleY:" << F(d.skewAngleY) << "\n" << "skewPoint:" << d.skewPoint << "\n";
			o << "rotAngle:" << F(d.rotAngle) << "\n" << "rotPoint:" << d.rotPoint << "\n";
			o << "moving:" << d.moving << "\n";
			o << "moveFuncX:" << d.moveFuncX << "\n" << "moveIntervalX:" << d.moveIntervalX << "\n";
			o << "moveAmplitudeX:" << D(d.moveAmplitudeX) << "\n" << "moveBaseX:" << D(d.moveBaseX) << "\n";
			o << "moveCropLowerX:" << D(d.moveCropLowerX) << "\n" << "moveCropUpperX:" << D(d.moveCropUpperX) << "\n";
			o << "moveCycleTypeX:" << d.moveCycleTypeX << "\n";
			o << "moveFuncY:" << d.moveFuncY << "\n" << "moveIntervalY:" << d.moveIntervalY << "\n";
			o << "moveAmplitudeY:" << D(d.moveAmplitudeY) << "\n" << "moveBaseY:" << D(d.moveBaseY) << "\n";
			o << "moveCropLowerY:" << D(d.moveCropLowerY) << "\n" << "moveCropUpperY:" << D(d.moveCropUpperY) << "\n";
			o << "moveCycleTypeY:" << d.moveCycleTypeY << "\n";
		}
		o << "backgroundFilename:" << bg << "\n";
		o << "mediumgroundFilename:" << mg << "\n";

		std::ofstream out(argv[2]);
		if (!out) throw std::runtime_error(std::string("cannot write ") + argv[2]);
		out << o.str();
		if (!out) throw std::runtime_error(std::string("error writing ") + argv[2]);

		std::printf("%s: start (%lld, %lld), %zu objects, bg '%s', mg '%s', %zu unused tokens\n",
			argv[1], std::llround(playerStartX), std::llround(playerStartY), defs.size(), bg.c_str(), mg.c_str(), tk.t.size() - tk.pos);
		return 0;
	}
	catch (const std::exception& e)
	{
		std::fprintf(stderr, "%s: error: %s\n", argv[1], e.what());
		return 1;
	}
}
