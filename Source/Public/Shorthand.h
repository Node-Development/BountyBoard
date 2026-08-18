#pragma once

#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <cstddef>

namespace BountyBoard::Shorthand
{
    inline unsigned Step(const std::string& text, std::size_t& at)
    {
        const std::size_t left = text.size() - at;
        const unsigned char one = static_cast<unsigned char>(text[at]);

        if (one < 0x80) { ++at; return one; }

        if ((one & 0xE0) == 0xC0 && left >= 2)
        {
            const unsigned char two = static_cast<unsigned char>(text[at + 1]);
            if ((two & 0xC0) == 0x80) { at += 2; return ((one & 0x1Fu) << 6) | (two & 0x3Fu); }
        }
        if ((one & 0xF0) == 0xE0 && left >= 3)
        {
            const unsigned char two = static_cast<unsigned char>(text[at + 1]);
            const unsigned char three = static_cast<unsigned char>(text[at + 2]);
            if ((two & 0xC0) == 0x80 && (three & 0xC0) == 0x80)
            { at += 3; return ((one & 0x0Fu) << 12) | ((two & 0x3Fu) << 6) | (three & 0x3Fu); }
        }
        if ((one & 0xF8) == 0xF0 && left >= 4)
        {
            const unsigned char two = static_cast<unsigned char>(text[at + 1]);
            const unsigned char three = static_cast<unsigned char>(text[at + 2]);
            const unsigned char four = static_cast<unsigned char>(text[at + 3]);
            if ((two & 0xC0) == 0x80 && (three & 0xC0) == 0x80 && (four & 0xC0) == 0x80)
            {
                at += 4;
                return ((one & 0x07u) << 18) | ((two & 0x3Fu) << 12) | ((three & 0x3Fu) << 6) | (four & 0x3Fu);
            }
        }

        ++at;
        return 0xFFFFFFFFu;
    }

    inline bool Latin(unsigned cp, std::string& out)
    {
        if (cp >= 0x00C0 && cp <= 0x00C5) { out += 'a'; return true; }
        if (cp >= 0x00E0 && cp <= 0x00E5) { out += 'a'; return true; }
        if (cp == 0x00C6 || cp == 0x00E6) { out += "ae"; return true; }
        if (cp == 0x00C7 || cp == 0x00E7) { out += 'c'; return true; }
        if (cp >= 0x00C8 && cp <= 0x00CB) { out += 'e'; return true; }
        if (cp >= 0x00E8 && cp <= 0x00EB) { out += 'e'; return true; }
        if (cp >= 0x00CC && cp <= 0x00CF) { out += 'i'; return true; }
        if (cp >= 0x00EC && cp <= 0x00EF) { out += 'i'; return true; }
        if (cp == 0x00D0 || cp == 0x00F0) { out += 'd'; return true; }
        if (cp == 0x00D1 || cp == 0x00F1) { out += 'n'; return true; }
        if (cp >= 0x00D2 && cp <= 0x00D6) { out += 'o'; return true; }
        if (cp >= 0x00F2 && cp <= 0x00F6) { out += 'o'; return true; }
        if (cp == 0x00D8 || cp == 0x00F8) { out += 'o'; return true; }
        if (cp >= 0x00D9 && cp <= 0x00DC) { out += 'u'; return true; }
        if (cp >= 0x00F9 && cp <= 0x00FC) { out += 'u'; return true; }
        if (cp == 0x00DD || cp == 0x00FD || cp == 0x00FF) { out += 'y'; return true; }
        if (cp == 0x00DE || cp == 0x00FE) { out += "th"; return true; }
        if (cp == 0x00DF) { out += "ss"; return true; }

        if (cp >= 0x0100 && cp <= 0x0105) { out += 'a'; return true; }
        if (cp >= 0x0106 && cp <= 0x010D) { out += 'c'; return true; }
        if (cp >= 0x010E && cp <= 0x0111) { out += 'd'; return true; }
        if (cp >= 0x0112 && cp <= 0x011B) { out += 'e'; return true; }
        if (cp >= 0x011C && cp <= 0x0123) { out += 'g'; return true; }
        if (cp >= 0x0124 && cp <= 0x0127) { out += 'h'; return true; }
        if (cp >= 0x0128 && cp <= 0x0131) { out += 'i'; return true; }
        if (cp == 0x0132 || cp == 0x0133) { out += "ij"; return true; }
        if (cp == 0x0134 || cp == 0x0135) { out += 'j'; return true; }
        if (cp >= 0x0136 && cp <= 0x0138) { out += 'k'; return true; }
        if (cp >= 0x0139 && cp <= 0x0142) { out += 'l'; return true; }
        if (cp >= 0x0143 && cp <= 0x014B) { out += 'n'; return true; }
        if (cp >= 0x014C && cp <= 0x0151) { out += 'o'; return true; }
        if (cp == 0x0152 || cp == 0x0153) { out += "oe"; return true; }
        if (cp >= 0x0154 && cp <= 0x0159) { out += 'r'; return true; }
        if (cp >= 0x015A && cp <= 0x0161) { out += 's'; return true; }
        if (cp >= 0x0162 && cp <= 0x0167) { out += 't'; return true; }
        if (cp >= 0x0168 && cp <= 0x0173) { out += 'u'; return true; }
        if (cp == 0x0174 || cp == 0x0175) { out += 'w'; return true; }
        if (cp >= 0x0176 && cp <= 0x0178) { out += 'y'; return true; }
        if (cp >= 0x0179 && cp <= 0x017E) { out += 'z'; return true; }
        if (cp == 0x017F) { out += 's'; return true; }

        return false;
    }

    inline bool LookAlike(unsigned cp, std::string& out)
    {
        switch (cp)
        {
        case 0x0410: case 0x0430: case 0x0391: case 0x03B1: out += 'a'; return true;
        case 0x0412: case 0x0432: case 0x0392: case 0x03B2: out += 'b'; return true;
        case 0x0421: case 0x0441: case 0x03C2:              out += 'c'; return true;
        case 0x0415: case 0x0435: case 0x0395: case 0x03B5: out += 'e'; return true;
        case 0x041D: case 0x043D: case 0x0397:              out += 'h'; return true;
        case 0x0406: case 0x0456: case 0x0399: case 0x03B9: out += 'i'; return true;
        case 0x0408: case 0x0458:                           out += 'j'; return true;
        case 0x041A: case 0x043A: case 0x039A: case 0x03BA: out += 'k'; return true;
        case 0x041C: case 0x043C: case 0x039C:              out += 'm'; return true;
        case 0x039D:                                        out += 'n'; return true;
        case 0x041E: case 0x043E: case 0x039F: case 0x03BF: out += 'o'; return true;
        case 0x0420: case 0x0440: case 0x03A1: case 0x03C1: out += 'p'; return true;
        case 0x0405: case 0x0455:                           out += 's'; return true;
        case 0x0422: case 0x0442: case 0x03A4: case 0x03C4: out += 't'; return true;
        case 0x03C5:                                        out += 'u'; return true;
        case 0x03BD:                                        out += 'v'; return true;
        case 0x0425: case 0x0445: case 0x03A7: case 0x03C7: out += 'x'; return true;
        case 0x0423: case 0x0443: case 0x03A5:              out += 'y'; return true;
        case 0x0396:                                        out += 'z'; return true;
        default: break;
        }
        return false;
    }

    inline bool Fancy(unsigned cp, std::string& out)
    {
        if (cp >= 0xFF21 && cp <= 0xFF3A) { out += static_cast<char>('a' + (cp - 0xFF21)); return true; }
        if (cp >= 0xFF41 && cp <= 0xFF5A) { out += static_cast<char>('a' + (cp - 0xFF41)); return true; }
        if (cp >= 0xFF10 && cp <= 0xFF19) { out += static_cast<char>('0' + (cp - 0xFF10)); return true; }
        if (cp >= 0x24B6 && cp <= 0x24CF) { out += static_cast<char>('a' + (cp - 0x24B6)); return true; }
        if (cp >= 0x24D0 && cp <= 0x24E9) { out += static_cast<char>('a' + (cp - 0x24D0)); return true; }

        if (cp >= 0x1D400 && cp <= 0x1D6A3)
        {
            const unsigned slot = (cp - 0x1D400) % 52;
            out += static_cast<char>('a' + (slot < 26 ? slot : slot - 26));
            return true;
        }
        if (cp >= 0x1D7CE && cp <= 0x1D7FF)
        {
            out += static_cast<char>('0' + ((cp - 0x1D7CE) % 10));
            return true;
        }

        switch (cp)
        {
        case 0x2102: case 0x212D:                           out += 'c'; return true;
        case 0x2145: case 0x2146:                           out += 'd'; return true;
        case 0x2130: case 0x212F: case 0x2147:              out += 'e'; return true;
        case 0x2131:                                        out += 'f'; return true;
        case 0x210A:                                        out += 'g'; return true;
        case 0x210B: case 0x210C: case 0x210D: case 0x210E: out += 'h'; return true;
        case 0x2110: case 0x2111: case 0x2148:              out += 'i'; return true;
        case 0x2149:                                        out += 'j'; return true;
        case 0x2112: case 0x2113:                           out += 'l'; return true;
        case 0x2133:                                        out += 'm'; return true;
        case 0x2115:                                        out += 'n'; return true;
        case 0x2134: case 0x2126:                           out += 'o'; return true;
        case 0x2119:                                        out += 'p'; return true;
        case 0x211A:                                        out += 'q'; return true;
        case 0x211B: case 0x211C: case 0x211D:              out += 'r'; return true;
        case 0x2124: case 0x2128:                           out += 'z'; return true;
        default: break;
        }
        return false;
    }

    inline void PutUtf8(unsigned cp, std::string& out)
    {
        if (cp < 0x80) { out += static_cast<char>(cp); return; }

        if (cp < 0x800)
        {
            out += static_cast<char>(0xC0 | (cp >> 6));
            out += static_cast<char>(0x80 | (cp & 0x3F));
            return;
        }

        out += static_cast<char>(0xE0 | (cp >> 12));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    }

    inline bool Quieten(unsigned cp, std::string& out)
    {
        if (cp >= 0x0410 && cp <= 0x042F) { PutUtf8(cp + 0x20, out); return true; }
        if (cp >= 0x0400 && cp <= 0x040F) { PutUtf8(cp + 0x50, out); return true; }
        if (cp >= 0x0391 && cp <= 0x03A9 && cp != 0x03A2) { PutUtf8(cp + 0x20, out); return true; }
        return false;
    }

    inline std::string Plain(const std::string& raw)
    {
        std::string out;
        out.reserve(raw.size());

        std::size_t at = 0;
        while (at < raw.size())
        {
            const std::size_t was = at;
            const unsigned cp = Step(raw, at);

            if (cp == 0xFFFFFFFFu) continue;

            if (cp < 0x80)
            {
                const char c = static_cast<char>(std::tolower(static_cast<unsigned char>(cp)));
                if (c == ' ' || c == '\t' || c == '\n' || c == '\r')
                {
                    if (!out.empty() && out.back() != ' ') out += ' ';
                }
                else out += c;
                continue;
            }

            if (Latin(cp, out)) continue;
            if (LookAlike(cp, out)) continue;
            if (Fancy(cp, out)) continue;
            if (Quieten(cp, out)) continue;

            if (cp == 0x00A0 || cp == 0x2000 || cp == 0x2001 || cp == 0x2002 || cp == 0x2003
                || cp == 0x2007 || cp == 0x2008 || cp == 0x2009 || cp == 0x200A || cp == 0x3000)
            {
                if (!out.empty() && out.back() != ' ') out += ' ';
                continue;
            }
            if (cp == 0x200B || cp == 0x200C || cp == 0x200D || cp == 0xFEFF) continue;

            out.append(raw, was, at - was);
        }

        while (!out.empty() && out.back() == ' ') out.pop_back();
        std::size_t head = 0;
        while (head < out.size() && out[head] == ' ') ++head;
        return head == 0 ? out : out.substr(head);
    }

    inline std::string Tight(const std::string& plain)
    {
        std::string out;
        out.reserve(plain.size());
        for (const char c : plain)
            if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) out += c;
        return out;
    }

    inline std::string Bare(const std::string& plain)
    {
        std::string swapped;
        swapped.reserve(plain.size());

        for (const char c : plain)
        {
            switch (c)
            {
            case '@': swapped += 'a'; break;
            case '$': swapped += 's'; break;
            case '!': case '|': swapped += 'i'; break;
            case '+': swapped += 't'; break;
            case '(': swapped += 'c'; break;
            case '0': swapped += 'o'; break;
            case '1': case 'l': swapped += 'i'; break;
            case '2': swapped += 'z'; break;
            case '3': swapped += 'e'; break;
            case '4': swapped += 'a'; break;
            case '5': swapped += 's'; break;
            case '6': case '9': swapped += 'g'; break;
            case '7': swapped += 't'; break;
            case '8': swapped += 'b'; break;
            default: swapped += c; break;
            }
        }

        std::string out;
        out.reserve(swapped.size());
        for (const char c : swapped)
        {
            if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) continue;
            if (!out.empty() && out.back() == c) continue;
            out += c;
        }
        return out;
    }

    inline int Typos(const std::string& one, const std::string& two, int room)
    {
        const int a = static_cast<int>(one.size());
        const int b = static_cast<int>(two.size());
        if (a == 0 || b == 0) return room + 1;
        if (a - b > room || b - a > room) return room + 1;

        std::vector<int> older(static_cast<std::size_t>(b) + 1, 0);
        std::vector<int> prev(static_cast<std::size_t>(b) + 1, 0);
        std::vector<int> row(static_cast<std::size_t>(b) + 1, 0);

        for (int j = 0; j <= b; ++j) prev[static_cast<std::size_t>(j)] = j;

        for (int i = 1; i <= a; ++i)
        {
            row[0] = i;
            int bestOnRow = row[0];

            for (int j = 1; j <= b; ++j)
            {
                const int cost = one[static_cast<std::size_t>(i - 1)] == two[static_cast<std::size_t>(j - 1)] ? 0 : 1;
                int here = prev[static_cast<std::size_t>(j)] + 1;
                here = (std::min)(here, row[static_cast<std::size_t>(j - 1)] + 1);
                here = (std::min)(here, prev[static_cast<std::size_t>(j - 1)] + cost);

                if (i > 1 && j > 1
                    && one[static_cast<std::size_t>(i - 1)] == two[static_cast<std::size_t>(j - 2)]
                    && one[static_cast<std::size_t>(i - 2)] == two[static_cast<std::size_t>(j - 1)])
                    here = (std::min)(here, older[static_cast<std::size_t>(j - 2)] + 1);

                row[static_cast<std::size_t>(j)] = here;
                bestOnRow = (std::min)(bestOnRow, here);
            }

            if (bestOnRow > room) return room + 1;

            older = prev;
            prev = row;
        }

        return prev[static_cast<std::size_t>(b)];
    }

    inline bool Starts(const std::string& hay, const std::string& want)
    {
        return want.size() <= hay.size() && hay.compare(0, want.size(), want) == 0;
    }

    inline bool Inside(const std::string& hay, const std::string& want)
    {
        return !want.empty() && hay.find(want) != std::string::npos;
    }

    inline bool HexId(const std::string& token)
    {
        if (token.size() != 32) return false;
        for (const char c : token)
        {
            const bool ok = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
            if (!ok) return false;
        }
        return true;
    }

    inline bool AllDigits(const std::string& token)
    {
        if (token.empty() || token.size() > 19) return false;
        for (const char c : token) if (c < '0' || c > '9') return false;
        return true;
    }

    inline bool ReadStake(const std::string& raw, long long& out)
    {
        std::string text;
        for (const char c : raw)
        {
            if (c == ',' || c == '_' || c == '\'') continue;
            text += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        if (text.empty()) return false;

        long long times = 1;
        if (text.back() == 'k') { times = 1000; text.pop_back(); }
        else if (text.back() == 'm') { times = 1000000; text.pop_back(); }
        if (text.empty()) return false;

        std::size_t dot = text.find('.');
        std::string whole = dot == std::string::npos ? text : text.substr(0, dot);
        std::string part = dot == std::string::npos ? std::string("") : text.substr(dot + 1);

        if (dot != std::string::npos && times == 1) return false;
        if (whole.empty()) whole = "0";
        if (!AllDigits(whole)) return false;
        if (!part.empty() && !AllDigits(part)) return false;
        if (part.size() > 6) return false;

        long long value = 0;
        try { value = std::stoll(whole); }
        catch (const std::exception&) { return false; }
        if (value > 900000000LL) return false;

        long long total = value * times;
        if (!part.empty())
        {
            long long slice = times;
            for (std::size_t i = 0; i < part.size(); ++i) slice /= 10;
            if (slice <= 0) return false;
            long long extra = 0;
            try { extra = std::stoll(part); }
            catch (const std::exception&) { return false; }
            total += extra * slice;
        }

        if (total <= 0) return false;
        out = total;
        return true;
    }

    inline std::vector<std::string> Chop(const std::string& line)
    {
        std::vector<std::string> out;
        std::string cur;
        bool quoted = false;

        std::size_t at = 0;
        while (at < line.size())
        {
            const std::size_t was = at;
            const unsigned cp = Step(line, at);

            const bool fence = cp == '"' || cp == 0x201C || cp == 0x201D || cp == 0x00AB || cp == 0x00BB;
            if (fence)
            {
                if (quoted) { out.push_back(cur); cur.clear(); quoted = false; }
                else if (cur.empty()) quoted = true;
                continue;
            }

            const bool blank = cp == ' ' || cp == '\t' || cp == 0x00A0 || cp == 0x3000;
            if (blank && !quoted)
            {
                if (!cur.empty()) { out.push_back(cur); cur.clear(); }
                continue;
            }

            cur.append(line, was, at - was);
        }

        if (!cur.empty()) out.push_back(cur);
        return out;
    }
}
