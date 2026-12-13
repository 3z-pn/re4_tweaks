#include "ArabicUI.h"
#include <unordered_map>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <algorithm>

#ifndef AR_NO_IMGUI
#include "imgui.h"
#endif

namespace ar
{
	// ---------------------------------------------------------------
	// Translations
	// ---------------------------------------------------------------
	struct Pair { const char* en; const char* ar; };
	static const Pair kStrings[] = {
#include "ArabicStrings.inc"
		{ nullptr, nullptr }
	};

	static std::unordered_map<std::string, const char*>& Table()
	{
		static std::unordered_map<std::string, const char*> t;
		if (t.empty())
			for (const Pair* p = kStrings; p->en; ++p)
				t[p->en] = p->ar;
		return t;
	}

	const char* Tr(const char* en)
	{
		if (!en || !*en)
			return en;
		auto& t = Table();
		auto it = t.find(en);
		return it != t.end() ? it->second : en;
	}

	// ---------------------------------------------------------------
	// UTF-8 <-> code points
	// ---------------------------------------------------------------
	static std::u32string Decode(const std::string& s)
	{
		std::u32string out;
		out.reserve(s.size());
		for (size_t i = 0; i < s.size();)
		{
			unsigned char c = (unsigned char)s[i];
			char32_t cp; int n;
			if (c < 0x80) { cp = c; n = 1; }
			else if ((c >> 5) == 6) { cp = c & 0x1F; n = 2; }
			else if ((c >> 4) == 14) { cp = c & 0x0F; n = 3; }
			else if ((c >> 3) == 30) { cp = c & 0x07; n = 4; }
			else { out.push_back(0xFFFD); ++i; continue; }
			if (i + n > s.size()) { out.push_back(0xFFFD); break; }
			for (int k = 1; k < n; ++k) cp = (cp << 6) | ((unsigned char)s[i + k] & 0x3F);
			out.push_back(cp);
			i += n;
		}
		return out;
	}

	static std::string Encode(const std::u32string& u)
	{
		std::string out;
		out.reserve(u.size() * 2);
		for (char32_t cp : u)
		{
			if (cp < 0x80) out += (char)cp;
			else if (cp < 0x800) { out += (char)(0xC0 | (cp >> 6)); out += (char)(0x80 | (cp & 0x3F)); }
			else if (cp < 0x10000) { out += (char)(0xE0 | (cp >> 12)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
			else { out += (char)(0xF0 | (cp >> 18)); out += (char)(0x80 | ((cp >> 12) & 0x3F)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
		}
		return out;
	}

	// ---------------------------------------------------------------
	// Shaping (Arabic Presentation Forms-B)
	// ---------------------------------------------------------------
	// iso, fin, ini, med (0 = form does not exist)
	struct Forms { char16_t iso, fin, ini, med; };
	static const Forms kForms[] = {
		/*0621 ء*/{0xFE80,0,0,0},           /*0622 آ*/{0xFE81,0xFE82,0,0},
		/*0623 أ*/{0xFE83,0xFE84,0,0},      /*0624 ؤ*/{0xFE85,0xFE86,0,0},
		/*0625 إ*/{0xFE87,0xFE88,0,0},      /*0626 ئ*/{0xFE89,0xFE8A,0xFE8B,0xFE8C},
		/*0627 ا*/{0xFE8D,0xFE8E,0,0},      /*0628 ب*/{0xFE8F,0xFE90,0xFE91,0xFE92},
		/*0629 ة*/{0xFE93,0xFE94,0,0},      /*062A ت*/{0xFE95,0xFE96,0xFE97,0xFE98},
		/*062B ث*/{0xFE99,0xFE9A,0xFE9B,0xFE9C}, /*062C ج*/{0xFE9D,0xFE9E,0xFE9F,0xFEA0},
		/*062D ح*/{0xFEA1,0xFEA2,0xFEA3,0xFEA4}, /*062E خ*/{0xFEA5,0xFEA6,0xFEA7,0xFEA8},
		/*062F د*/{0xFEA9,0xFEAA,0,0},      /*0630 ذ*/{0xFEAB,0xFEAC,0,0},
		/*0631 ر*/{0xFEAD,0xFEAE,0,0},      /*0632 ز*/{0xFEAF,0xFEB0,0,0},
		/*0633 س*/{0xFEB1,0xFEB2,0xFEB3,0xFEB4}, /*0634 ش*/{0xFEB5,0xFEB6,0xFEB7,0xFEB8},
		/*0635 ص*/{0xFEB9,0xFEBA,0xFEBB,0xFEBC}, /*0636 ض*/{0xFEBD,0xFEBE,0xFEBF,0xFEC0},
		/*0637 ط*/{0xFEC1,0xFEC2,0xFEC3,0xFEC4}, /*0638 ظ*/{0xFEC5,0xFEC6,0xFEC7,0xFEC8},
		/*0639 ع*/{0xFEC9,0xFECA,0xFECB,0xFECC}, /*063A غ*/{0xFECD,0xFECE,0xFECF,0xFED0},
		/*063B*/{0,0,0,0},/*063C*/{0,0,0,0},/*063D*/{0,0,0,0},/*063E*/{0,0,0,0},/*063F*/{0,0,0,0},
		/*0640 ـ*/{0x0640,0x0640,0x0640,0x0640},
		/*0641 ف*/{0xFED1,0xFED2,0xFED3,0xFED4}, /*0642 ق*/{0xFED5,0xFED6,0xFED7,0xFED8},
		/*0643 ك*/{0xFED9,0xFEDA,0xFEDB,0xFEDC}, /*0644 ل*/{0xFEDD,0xFEDE,0xFEDF,0xFEE0},
		/*0645 م*/{0xFEE1,0xFEE2,0xFEE3,0xFEE4}, /*0646 ن*/{0xFEE5,0xFEE6,0xFEE7,0xFEE8},
		/*0647 ه*/{0xFEE9,0xFEEA,0xFEEB,0xFEEC}, /*0648 و*/{0xFEED,0xFEEE,0,0},
		/*0649 ى*/{0xFEEF,0xFEF0,0,0},      /*064A ي*/{0xFEF1,0xFEF2,0xFEF3,0xFEF4},
	};

	static const Forms* FormsOf(char32_t c)
	{
		if (c < 0x0621 || c > 0x064A) return nullptr;
		const Forms* f = &kForms[c - 0x0621];
		return f->iso ? f : nullptr;
	}
	static bool IsTransparent(char32_t c) { return (c >= 0x064B && c <= 0x065F) || c == 0x0670; }
	static bool JoinsNext(char32_t c) { const Forms* f = FormsOf(c); return f && f->ini; }   // dual-joining
	static bool JoinsPrev(char32_t c) { const Forms* f = FormsOf(c); return f && f->fin; }

	static char32_t LamAlef(char32_t alef, bool fin)
	{
		switch (alef)
		{
		case 0x0622: return fin ? 0xFEF6 : 0xFEF5;
		case 0x0623: return fin ? 0xFEF8 : 0xFEF7;
		case 0x0625: return fin ? 0xFEFA : 0xFEF9;
		case 0x0627: return fin ? 0xFEFC : 0xFEFB;
		}
		return 0;
	}

	static std::u32string Shape(const std::u32string& in)
	{
		std::u32string out;
		out.reserve(in.size());
		const size_t n = in.size();

		auto prevIdx = [&](size_t i) -> long { for (long j = (long)i - 1; j >= 0; --j) if (!IsTransparent(in[j])) return j; return -1; };
		auto nextIdx = [&](size_t i) -> long { for (size_t j = i + 1; j < n; ++j) if (!IsTransparent(in[j])) return (long)j; return -1; };

		for (size_t i = 0; i < n; ++i)
		{
			char32_t c = in[i];
			const Forms* f = FormsOf(c);
			if (!f) { out.push_back(c); continue; }

			long p = prevIdx(i), q = nextIdx(i);
			bool jp = p >= 0 && JoinsNext(in[p]) && JoinsPrev(c);

			// Lam + Alef ligature
			if (c == 0x0644 && q >= 0 && LamAlef(in[q], false))
			{
				out.push_back(LamAlef(in[q], jp));
				for (size_t k = i + 1; k < (size_t)q; ++k) out.push_back(in[k]); // marks between
				i = (size_t)q;
				continue;
			}

			bool jn = q >= 0 && JoinsNext(c) && JoinsPrev(in[q]);
			char16_t g = jp && jn ? f->med : jp ? f->fin : jn ? f->ini : f->iso;
			out.push_back(g ? g : f->iso);
		}
		return out;
	}

	// ---------------------------------------------------------------
	// Simplified bidi for a right-to-left paragraph
	// ---------------------------------------------------------------
	enum Cls { R, L, N };
	static bool IsArabicCp(char32_t c) { return (c >= 0x0590 && c <= 0x08FF) || (c >= 0xFB1D && c <= 0xFDFF) || (c >= 0xFE70 && c <= 0xFEFF); }
	static bool IsDigit(char32_t c) { return c >= '0' && c <= '9'; }
	static Cls ClassOf(char32_t c)
	{
		if (IsArabicCp(c)) return R;
		if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || IsDigit(c)) return L;
		if (c >= 0xC0 && c < 0x2000) return L;   // accented Latin, Greek, Cyrillic...
		if (c >= 0x3000) return L;                // CJK, icons (private use area)
		return N;
	}
	static char32_t Mirror(char32_t c)
	{
		switch (c)
		{
		case '(': return ')'; case ')': return '(';
		case '[': return ']'; case ']': return '[';
		case '{': return '}'; case '}': return '{';
		case '<': return '>'; case '>': return '<';
		case 0xAB: return 0xBB; case 0xBB: return 0xAB;
		}
		return c;
	}

	static std::u32string ReorderLine(const std::u32string& s)
	{
		const size_t n = s.size();
		std::vector<Cls> cls(n);
		for (size_t i = 0; i < n; ++i) cls[i] = ClassOf(s[i]);

		// Number-attached signs (100%, 1.5, 16:10, -5, +2) stay with the number
		for (size_t i = 0; i < n; ++i)
		{
			if (cls[i] != N) continue;
			char32_t c = s[i];
			bool dPrev = i > 0 && IsDigit(s[i - 1]);
			bool dNext = i + 1 < n && IsDigit(s[i + 1]);
			if ((c == '%' && dPrev) || ((c == '.' || c == ',' || c == ':' || c == '/' || c == 'x') && dPrev && dNext) || ((c == '-' || c == '+') && dNext))
				cls[i] = L;
		}

		// Neutrals: L only when surrounded by L on both sides, otherwise follow the RTL paragraph
		for (size_t i = 0; i < n;)
		{
			if (cls[i] != N) { ++i; continue; }
			size_t j = i;
			while (j < n && cls[j] == N) ++j;
			Cls before = i > 0 ? cls[i - 1] : R;
			Cls after = j < n ? cls[j] : R;
			Cls r = (before == L && after == L) ? L : R;
			for (size_t k = i; k < j; ++k) cls[k] = r;
			i = j;
		}

		// Split into runs, reverse run order, reverse (and mirror) RTL runs
		std::vector<std::u32string> runs;
		std::vector<Cls> runCls;
		for (size_t i = 0; i < n;)
		{
			size_t j = i;
			while (j < n && cls[j] == cls[i]) ++j;
			runs.emplace_back(s.substr(i, j - i));
			runCls.push_back(cls[i]);
			i = j;
		}
		std::u32string out;
		out.reserve(n);
		for (long r = (long)runs.size() - 1; r >= 0; --r)
		{
			if (runCls[r] == L)
				out += runs[r];
			else
			{
				// reverse, but keep combining marks after their base letter
				const std::u32string& run = runs[r];
				std::vector<std::u32string> clusters;
				for (char32_t c : run)
				{
					if (IsTransparent(c) && !clusters.empty()) clusters.back().push_back(c);
					else clusters.emplace_back(1, Mirror(c));
				}
				for (long k = (long)clusters.size() - 1; k >= 0; --k) out += clusters[k];
			}
		}
		return out;
	}

	bool HasArabic(const char* s)
	{
		if (!s) return false;
		for (const unsigned char* p = (const unsigned char*)s; *p; ++p)
			if (*p == 0xD8 || *p == 0xD9 || *p == 0xDA || *p == 0xDB) return true;   // U+0600..U+06FF lead bytes
		return false;
	}

	std::string Visual(const std::string& logical)
	{
		if (!HasArabic(logical.c_str()))
			return logical;
		std::u32string u = Decode(logical), out, line;
		for (size_t i = 0; i <= u.size(); ++i)
		{
			if (i == u.size() || u[i] == '\n')
			{
				out += ReorderLine(Shape(line));
				if (i < u.size()) out.push_back('\n');
				line.clear();
			}
			else
				line.push_back(u[i]);
		}
		return Encode(out);
	}

	const char* TrV(const char* en)
	{
		static std::unordered_map<std::string, std::string> cache;
		if (!en) return en;
		auto it = cache.find(en);
		if (it != cache.end()) return it->second.c_str();
		return cache.emplace(en, Visual(Tr(en))).first->second.c_str();
	}

	const char* Label(const char* en)
	{
		static std::unordered_map<std::string, std::string> cache;
		auto it = cache.find(en);
		if (it != cache.end()) return it->second.c_str();

		std::string s(en), shown = s, id = s;
		size_t hh = s.find("##");
		if (hh != std::string::npos) { shown = s.substr(0, hh); id = s.substr(hh + 2); }
		const char* tr = Tr(shown.c_str());
		std::string out = (tr == shown.c_str() || shown.empty()) ? s : Visual(tr) + "##" + id;
		return cache.emplace(s, out).first->second.c_str();
	}

	std::vector<std::string> WrapVisual(const std::string& logical, float width, float (*measure)(const char*))
	{
		std::vector<std::string> lines;
		size_t start = 0;
		while (start <= logical.size())
		{
			size_t nl = logical.find('\n', start);
			std::string para = logical.substr(start, nl == std::string::npos ? std::string::npos : nl - start);

			std::vector<std::string> words;
			for (size_t i = 0; i < para.size();)
			{
				size_t j = para.find(' ', i);
				if (j == std::string::npos) j = para.size();
				if (j > i) words.push_back(para.substr(i, j - i));
				i = j + 1;
			}

			std::string cur;
			for (const std::string& w : words)
			{
				std::string cand = cur.empty() ? w : cur + " " + w;
				if (!cur.empty() && measure(Visual(cand).c_str()) > width)
				{
					lines.push_back(Visual(cur));
					cur = w;
				}
				else
					cur = cand;
			}
			lines.push_back(Visual(cur));

			if (nl == std::string::npos) break;
			start = nl + 1;
		}
		return lines;
	}
}

#ifndef AR_NO_IMGUI
// -------------------------------------------------------------------
// ImGui helpers
// -------------------------------------------------------------------
static float MeasureVisual(const char* s) { return ImGui::CalcTextSize(s).x; }

static const char* FormatV(const char* fmt, va_list args)
{
	static char buf[4096];
	vsnprintf(buf, sizeof(buf), ar::Tr(fmt), args);
	return buf;
}

static void DrawRightAligned(const std::string& logical, bool wrap)
{
	float width = ImGui::GetContentRegionAvail().x;
	if (width < 50.0f) width = 50.0f;

	struct Entry { float width, fontSize; std::vector<std::string> lines; };
	static std::unordered_map<std::string, Entry> cache;
	if (cache.size() > 4000) cache.clear();

	float fs = ImGui::GetFontSize();
	Entry& e = cache[logical];
	if (e.lines.empty() || e.width != width || e.fontSize != fs)
	{
		e.width = width;
		e.fontSize = fs;
		if (wrap)
			e.lines = ar::WrapVisual(logical, width, &MeasureVisual);
		else
		{
			e.lines.clear();
			std::string v = ar::Visual(logical);
			size_t s = 0, p;
			while ((p = v.find('\n', s)) != std::string::npos) { e.lines.push_back(v.substr(s, p - s)); s = p + 1; }
			e.lines.push_back(v.substr(s));
		}
	}

	float x0 = ImGui::GetCursorPosX();
	for (const std::string& line : e.lines)
	{
		float w = ImGui::CalcTextSize(line.c_str()).x;
		ImGui::SetCursorPosX(x0 + std::max(0.0f, width - w));
		ImGui::TextUnformatted(line.c_str());
	}
}

void ArTextWrapped(const char* fmt, ...)
{
	va_list args; va_start(args, fmt);
	const char* text = FormatV(fmt, args);
	va_end(args);
	if (ar::HasArabic(text)) DrawRightAligned(text, true);
	else ImGui::TextWrapped("%s", text);
}

void ArText(const char* fmt, ...)
{
	va_list args; va_start(args, fmt);
	const char* text = FormatV(fmt, args);
	va_end(args);
	if (ar::HasArabic(text)) DrawRightAligned(text, false);
	else ImGui::TextUnformatted(text);
}

void ArBulletText(const char* fmt, ...)
{
	va_list args; va_start(args, fmt);
	const char* text = FormatV(fmt, args);
	va_end(args);
	ImGui::BulletText("%s", ar::Visual(text).c_str());
}

void ArSetTooltip(const char* fmt, ...)
{
	va_list args; va_start(args, fmt);
	const char* text = FormatV(fmt, args);
	va_end(args);
	ImGui::SetTooltip("%s", ar::Visual(text).c_str());
}

// Checkbox on the right, Arabic label to its left (RTL layout). Clicking the label toggles too.
bool ArCheckbox(const char* label, bool* v)
{
	const char* tr = ar::Tr(label);
	if (tr == label)
		return ImGui::Checkbox(label, v);

	const char* vis = ar::TrV(label);
	float avail = ImGui::GetContentRegionAvail().x;
	float x0 = ImGui::GetCursorPosX();
	float box = ImGui::GetFrameHeight();
	float sp = ImGui::GetStyle().ItemInnerSpacing.x;
	float tw = ImGui::CalcTextSize(vis).x;

	ImGui::PushID(label);
	ImGui::SetCursorPosX(x0 + std::max(0.0f, avail - box));
	bool changed = ImGui::Checkbox("##cb", v);
	ImGui::SameLine();
	ImGui::SetCursorPosX(x0 + std::max(0.0f, avail - box - sp - tw));
	ImGui::TextUnformatted(vis);
	if (ImGui::IsItemClicked())
	{
		*v = !*v;
		changed = true;
	}
	ImGui::PopID();
	return changed;
}
#endif
