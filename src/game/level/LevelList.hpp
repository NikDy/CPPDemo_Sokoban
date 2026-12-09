#pragma once
#include <raylib.h>
#include <algorithm>
#include <string>
#include <vector>

namespace game {

    // путь следующего уровня по алфавиту или "" если текущий последний
    inline std::string nextLevelPath(const std::string& current) {
        std::vector<std::string> names;
        FilePathList files = LoadDirectoryFilesEx("assets/levels", ".txt", false);
        for (unsigned i = 0; i < files.count; ++i) names.push_back(GetFileName(files.paths[i]));
        UnloadDirectoryFiles(files);
        std::sort(names.begin(), names.end());

        const auto it = std::find(names.begin(), names.end(), GetFileName(current.c_str()));
        if (it == names.end() || it + 1 == names.end()) return "";
        return "assets/levels/" + *(it + 1);
    }

}
