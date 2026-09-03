#pragma once

#include <string>
#include <vector>

extern const std::vector<std::string> builtins;

void handle_type(const std::vector<std::string> &tokens);
void handle_echo(const std::vector<std::string> &tokens);
void handle_pwd();
void handle_cd(const std::vector<std::string> &tokens);
void handle_history(const std::vector<std::string> &tokens, const std::vector<std::string> &history);
