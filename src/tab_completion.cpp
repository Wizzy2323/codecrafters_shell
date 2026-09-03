#include "tab_completion.h"
#include "builtins.h"

#include <sstream>
#include <cstdlib>
#include <unistd.h>
#include <cstring>
#include <dirent.h>
#include <unordered_set>
#include <readline/readline.h>

std::vector<std::string> get_completions(const std::string &prefix) {
    std::vector<std::string> result;
    std::unordered_set<std::string> seen;

    for (const std::string &name : builtins) {
        if (name.compare(0, prefix.size(), prefix) == 0) {
            if (seen.insert(name).second) {
                result.push_back(name);
            }
        }
    }

    const char *pathEnv = getenv("PATH");
    if (pathEnv == nullptr)
        return result;

    std::stringstream path(pathEnv);
    std::string directory;

    while (std::getline(path, directory, ':')) {
        if (directory.empty())
            directory = ".";

        DIR *dir = opendir(directory.c_str());
        if (dir == nullptr)
            continue;

        struct dirent *entry;
        while ((entry = readdir(dir)) != nullptr) {
            std::string name = entry->d_name;

            if (name.compare(0, prefix.size(), prefix) != 0)
                continue;

            std::string fullPath = directory + "/" + name;

            if (access(fullPath.c_str(), X_OK) == 0) {
                if (seen.insert(name).second) {
                    result.push_back(name);
                }
            }
        }
        closedir(dir);
    }

    return result;
}

char *command_generator(const char *text, int state) {
    static std::vector<std::string> matches;
    static size_t index;

    if (state == 0) {
        index = 0;
        matches = get_completions(text);
    }

    if (index < matches.size()) {
        return strdup(matches[index++].c_str());
    }

    return nullptr;
}

char **custom_completion(const char *text, int start, int end) {
    (void)end;
    if (start == 0) {
        return rl_completion_matches(text, command_generator);
    }
    return nullptr;
}
