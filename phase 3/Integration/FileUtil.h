#pragma once
// Creates a folder if it does not exist yet (works on Windows/MinGW and Linux).
// Needed because every module saves its files into "data/".
#include <string>
#include <sys/stat.h>
#include <sys/types.h>
#ifdef _WIN32
#include <direct.h>
#endif

inline void ensureDirectory(const std::string& path) {
#ifdef _WIN32
    _mkdir(path.c_str());
#else
    mkdir(path.c_str(), 0755);
#endif
}
