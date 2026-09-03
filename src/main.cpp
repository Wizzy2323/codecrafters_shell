#include <iostream>
#include <string>
#include <vector>
#include <cctype>
#include <cstdlib>
#include <unistd.h>
#include <sys/wait.h>

#include <readline/readline.h>
#include <readline/history.h>

#include "parser.h"
#include "builtins.h"
#include "executor.h"
#include "tab_completion.h"

using namespace std;

int main() {
    cout << unitbuf;
    cerr << unitbuf;

    rl_attempted_completion_function = custom_completion;
    rl_completion_append_character = ' ';

    vector<string> history;

    while (true) {
        char *input_buff = readline("$ ");

        if (input_buff == nullptr) {
            break;
        }

        string input(input_buff);
        history.push_back(input);
        free(input_buff);

        if (input.empty()) {
            continue;
        }

        add_history(input.c_str());

        while (!input.empty() && isspace(static_cast<unsigned char>(input[0]))) {
            input.erase(0, 1);
        }

        vector<string> tokens = parse_command_line(input);

        if (tokens.empty())
            continue;

        vector<char *> args;
        bool is_stdout_redirect = false;
        bool is_stderr_redirect = false;
        bool is_stdoutdouble_redirect = false;
        bool is_stderrdouble_redirect = false;

        string file_name;
        bool is_pipe_present = false;

        for (size_t i = 0; i < tokens.size(); i++) {
            if (tokens[i] == ">" || tokens[i] == "1>") {
                is_stdout_redirect = true;
                if (i + 1 < tokens.size())
                    file_name = tokens[i + 1];
                break;
            } else if (tokens[i] == "2>") {
                is_stderr_redirect = true;
                if (i + 1 < tokens.size())
                    file_name = tokens[i + 1];
                break;
            } else if (tokens[i] == ">>" || tokens[i] == "1>>") {
                is_stdoutdouble_redirect = true;
                if (i + 1 < tokens.size())
                    file_name = tokens[i + 1];
                break;
            } else if (tokens[i] == "2>>") {
                is_stderrdouble_redirect = true;
                if (i + 1 < tokens.size())
                    file_name = tokens[i + 1];
                break;
            } else if (tokens[i] == "|") {
                is_pipe_present = true;
            }

            args.push_back(tokens[i].data());
        }

        bool is_redirect = is_stdout_redirect || is_stderr_redirect;
        bool is_double_redirect = is_stdoutdouble_redirect || is_stderrdouble_redirect;

        args.push_back(nullptr);

        if (is_pipe_present) {
            handle_pipe(tokens);
        } else if (tokens[0] == "exit") {
            break;
        } else if (tokens[0] == "type" && !is_redirect && !is_double_redirect) {
            handle_type(tokens);
        } else if (tokens[0] == "echo" && !is_redirect && !is_double_redirect) {
            handle_echo(tokens);
        } else if (tokens[0] == "pwd" && !is_redirect && !is_double_redirect) {
            handle_pwd();
        } else if (tokens[0] == "cd" && !is_redirect && !is_double_redirect) {
            handle_cd(tokens);
        } else if (tokens[0] == "history" && !is_redirect && !is_double_redirect) {
            handle_history(tokens, history);
        } else {
            pid_t pid = fork();

            if (pid == -1) {
                cerr << "Fork failed\n";
                continue;
            }

            if (pid == 0) {
                handle_redirection(is_stdout_redirect, is_stderr_redirect, file_name);
                handle_double_redirection(is_stdoutdouble_redirect, is_stderrdouble_redirect, file_name);
                execvp(args[0], args.data());

                cerr << input << ": command not found\n";
                _exit(1);
            } else {
                waitpid(pid, nullptr, 0);
            }
        }
    }

    return 0;
}
