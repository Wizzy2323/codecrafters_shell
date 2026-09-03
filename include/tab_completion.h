#pragma once

#include <string>
#include <vector>

std::vector<std::string> get_completions(const std::string &prefix);
char *command_generator(const char *text, int state);
char **custom_completion(const char *text, int start, int end);
