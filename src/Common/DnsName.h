#pragma once
#include <string>

inline bool NormalizeName(std::string& name)
{
    // Završna tačka i veličina slova ne mijenjaju identitet imena.
    if (!name.empty() && name.back() == '.')
        name.pop_back();
    if (name.empty() || name.size() > 253)
        return false;

    unsigned length = 0;
    bool hyphen = false;
    for (char& ch : name)
    {
        if (ch == '.')
        {
            if (!length || hyphen)
                return false;
            length = 0;
            continue;
        }

        if (ch >= 'A' && ch <= 'Z')
            ch += 'a' - 'A';
        hyphen = ch == '-';
        if (hyphen && !length)
            return false;
        if (!hyphen && !(ch >= 'a' && ch <= 'z') && !(ch >= '0' && ch <= '9'))
            return false;
        if (++length > 63)
            return false;
    }
    return length && !hyphen;
}
