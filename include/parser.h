#pragma once

#include <string>
#include <vector>

// Checks if a given command is a shell builtin
bool isBuiltin(const std::string &command);

// Parses raw user input string into tokens, handling quotes and backslashes
std::vector<std::string> parse_command_line(const std::string &input);
