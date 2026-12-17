#pragma once

#include <SDL_filesystem.h>
#include <SDL_stdinc.h>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace vlsui
{
struct Language
{
    std::string code, name;
    std::map<std::string, std::string, std::less<>> messages;
};

struct LanguageSettings
{
    std::vector<Language> choices{{"ru", "Русский", {}}};
    std::filesystem::path preference;
    size_t current = 0, pending = 0;
    bool saveFailed = false;
};

inline LanguageSettings& Languages()
{
    static LanguageSettings settings;
    return settings;
}

// Dictionaries stay in memory across switches so cached captions remain valid.
inline const char* Tr(const char* source)
{
    const auto& state = Languages();
    if (!state.current || !source) return source;
    const auto& messages = state.choices[state.current].messages;
    const auto found = messages.find(source);
    return found == messages.end() ? source : found->second.c_str();
}

namespace detail
{
// Only accept the original printf conversions in their original order.
inline bool CompatibleTranslation(std::string_view source, std::string_view target)
{
    using namespace std::literals;
    if (target.empty() || target.find('\0') != target.npos) return false;
    const auto suffix = [](std::string_view s) {
        auto pos = s.find("##");
        return pos == s.npos ? ""sv : s.substr(pos);
    };
    if (suffix(source) != suffix(target)) return false;
    while (true)
    {
        const auto a = source.find('%'), b = target.find('%');
        if (a == source.npos || b == target.npos) return a == b;
        source.remove_prefix(a);
        target.remove_prefix(b);
        if (source == "%" || target == "%") return source == target;
        // A literal percent in the low-energy tooltip (unformatted text).
        if (source.starts_with("% ") && target.starts_with("% "))
        {
            source.remove_prefix(2);
            target.remove_prefix(2);
            continue;
        }
        auto end = source.find_first_of("diufsc%", 1);
        if (end == source.npos || !target.starts_with(source.substr(0, end + 1))) return false;
        source.remove_prefix(end + 1);
        target.remove_prefix(end + 1);
    }
}

inline std::string DecodeLine(std::string value)
{
    for (size_t i = 0; (i = value.find("\\r\\n", i)) != std::string::npos; i += 2)
        value.replace(i, 4, "\r\n");
    return value;
}
}

inline void InitializeLanguages(const std::filesystem::path& directory, const std::filesystem::path& preference)
{
    LanguageSettings state;
    state.preference = preference;
    std::string selected, line;
    std::ifstream saved(preference);
    std::getline(saved, selected);
    std::error_code error;
    for (std::filesystem::directory_iterator it(directory, error), end; !error && it != end; it.increment(error))
    {
        const auto& path = it->path();
        if (path.extension() != ".lang" || !it->is_regular_file(error)) continue;
        Language language;
        const auto stem = path.stem().u8string();
        language.code.assign(reinterpret_cast<const char*>(stem.data()), stem.size());
        if (language.code == "ru") continue;
        std::ifstream input(path);
        if (!std::getline(input, language.name) || language.name.empty()) continue;
        if (language.name.starts_with("\xEF\xBB\xBF")) language.name.erase(0, 3);
        while (std::getline(input, line))
        {
            const auto tab = line.find('\t');
            if (tab == line.npos || !tab) continue;
            auto source = detail::DecodeLine(line.substr(0, tab));
            auto target = detail::DecodeLine(line.substr(tab + 1));
            if (detail::CompatibleTranslation(source, target))
                language.messages.emplace(std::move(source), std::move(target));
        }
        if (language.messages.empty()) continue;
        if (language.code == selected) state.current = state.pending = state.choices.size();
        state.choices.push_back(std::move(language));
    }
    Languages() = std::move(state);
}

inline void InitializeLanguages()
{
    char* base = SDL_GetBasePath();
    char* prefs = SDL_GetPrefPath("VirtualLifeSimulator", "VirtualLifeSimulator");
    InitializeLanguages(std::filesystem::path(base ? std::u8string(base, base + SDL_strlen(base)) : u8"") / "languages",
        prefs ? std::filesystem::path(std::u8string(prefs, prefs + SDL_strlen(prefs))) / "language.ini" : std::filesystem::path{});
    SDL_free(base);
    SDL_free(prefs);
}

// Apply at a frame boundary to keep widget labels consistent throughout a frame.
inline void ApplyPendingLanguage()
{
    auto& state = Languages();
    if (state.pending == state.current || state.pending >= state.choices.size()) return;
    state.current = state.pending;
    std::ofstream output(state.preference);
    output << state.choices[state.current].code << '\n';
    output.close();
    state.saveFailed = output.fail();
}
}
