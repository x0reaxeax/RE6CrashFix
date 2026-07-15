#ifndef _RE6_CRASHFIX_CONFIG_HPP
#define _RE6_CRASHFIX_CONFIG_HPP

#include <Windows.h>
#include <string>

void LogLine(
    const std::string& sLine
);

void LogLine(
    const std::wstring& wsLine
);

namespace LocalConfig {
    constexpr LPCSTR CONFIG_FILE_PATH = "re6cfg.json";

    typedef struct _Config {
        DWORD dwDisplayWidth;
        DWORD dwDisplayHeight;
        std::string szD3DTargetPath;
    } Config;

    Config LoadConfig(void);
}

#endif // _RE6_CRASHFIX_CONFIG_HPP