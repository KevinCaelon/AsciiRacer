#ifndef ASCIIRACER_TEST_HELPERS_H
#define ASCIIRACER_TEST_HELPERS_H

#include <string>

// Removes ANSI CSI escape sequences (colors, cursor moves, etc.) so tests can
// compare the visible text/artwork independently of formatting.
inline std::string strip_ansi(const std::string& text)
{
    std::string result;
    result.reserve(text.size());

    for (size_t i = 0; i < text.size(); ++i)
    {
        if (text[i] == '\x1b' && i + 1 < text.size() && text[i + 1] == '[')
        {
            i += 2;
            while (i < text.size() && !(text[i] >= '@' && text[i] <= '~'))
            {
                ++i;
            }
            continue;
        }
        result.push_back(text[i]);
    }

    return result;
}

inline size_t count_occurrences(const std::string& haystack, const std::string& needle)
{
    size_t count = 0;
    size_t pos = 0;

    while ((pos = haystack.find(needle, pos)) != std::string::npos)
    {
        ++count;
        pos += needle.size();
    }

    return count;
}

#endif //ASCIIRACER_TEST_HELPERS_H
