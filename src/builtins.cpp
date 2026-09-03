#include "builtins.h"
#include "parser.h"

#include <iostream>
#include <sstream>
#include <cstdlib>
#include <unistd.h>
#include <climits>

const std::vector<std::string> builtins = {
    "echo",
    "exit",
    "type",
    "pwd",
    "cd"
};

void handle_type(const std::vector<std::string> &tokens) {
    if (tokens.size() < 2)
        return;

    std::string command = tokens[1];

    if (isBuiltin(command)) {
        std::cout << command << " is a shell builtin\n";
        return;
    }

    const char *pathEnv = getenv("PATH");
    bool found = false;

    if (pathEnv != nullptr) {
        std::stringstream path(pathEnv);
        std::string directory;

        while (std::getline(path, directory, ':')) {
            if (directory.empty())
                directory = ".";

            std::string fullPath = directory + "/" + command;

            if (access(fullPath.c_str(), X_OK) == 0) {
                std::cout << command << " is " << fullPath << '\n';
                found = true;
                break;
            }
        }
    }

    if (!found) {
        std::cout << command << ": not found\n";
    }
}

void handle_echo(const std::vector<std::string> &tokens) {
    if (tokens.size() == 1)
        return;

    for (size_t i = 1; i < tokens.size(); i++) {
        std::cout << tokens[i];
        if (i + 1 < tokens.size())
            std::cout << " ";
    }
    std::cout << "\n";
}

void handle_pwd() {
    char buffer[PATH_MAX];
    if (getcwd(buffer, sizeof(buffer)) != nullptr) {
        std::cout << buffer << '\n';
    } else {
        std::cerr << "getcwd failed!\n";
    }
}

void handle_cd(const std::vector<std::string> &tokens) {
    std::string target_dir;

    if (tokens.size() == 1 || tokens[1] == "~") {
        const char *home = getenv("HOME");
        if (home == nullptr) {
            std::cerr << "cd: HOME environment variable not set\n";
            return;
        }
        target_dir = home;
    } else {
        target_dir = tokens[1];
    }

    if (chdir(target_dir.c_str()) != 0) {
        std::cerr << "cd: " << target_dir << ": No such file or directory\n";
    }
}

void handle_history(const std::vector<std::string> &tokens, const std::vector<std::string> &history) {
    int start;
    if (tokens.size() == 1) {
        start = 0;
    } else {
        int n = std::stoi(tokens[1]);
        start = static_cast<int>(history.size()) - n;
        if (start < 0) start = 0;
    }
    for (size_t i = start; i < history.size(); i++) {
        std::cout << "    " << i + 1 << "  " << history[i] << "\n";
    }
}
