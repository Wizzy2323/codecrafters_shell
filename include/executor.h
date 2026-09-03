#pragma once

#include <string>
#include <vector>

void handle_redirection(bool is_stdout_redirect, bool is_stderr_redirect, const std::string &file_name);
void handle_double_redirection(bool is_stdoutdouble_redirect, bool is_stderrdouble_redirect, std::string &file_name);
void handle_pipe(std::vector<std::string> tokens);
std::vector<char *> make_args(std::vector<std::string> &cmd);
