#include "executor.h"
#include "builtins.h"

#include <iostream>
#include <sstream>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>

std::vector<char *> make_args(std::vector<std::string> &cmd) {
    std::vector<char *> args;
    for (std::string &s : cmd)
        args.push_back(s.data());
    args.push_back(nullptr);
    return args;
}

void handle_redirection(bool is_stdout_redirect, bool is_stderr_redirect, const std::string &file_name) {
    if (is_stdout_redirect && !file_name.empty()) {
        int fd = open(file_name.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd < 0) {
            perror("open failed");
            _exit(1);
        }
        dup2(fd, STDOUT_FILENO);
        close(fd);
    } else if (is_stderr_redirect && !file_name.empty()) {
        int fd = open(file_name.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd < 0) {
            perror("open failed");
            _exit(1);
        }
        dup2(fd, STDERR_FILENO);
        close(fd);
    }
}

void handle_double_redirection(bool is_stdoutdouble_redirect, bool is_stderrdouble_redirect, std::string &file_name) {
    if (is_stdoutdouble_redirect && !file_name.empty()) {
        int fd = open(file_name.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
        if (fd < 0) {
            perror("open failed");
            _exit(1);
        }
        dup2(fd, STDOUT_FILENO);
        close(fd);
    }

    if (is_stderrdouble_redirect && !file_name.empty()) {
        int fd = open(file_name.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
        if (fd < 0) {
            perror("open failed");
            _exit(1);
        }
        dup2(fd, STDERR_FILENO);
        close(fd);
    }
}

void handle_pipe(std::vector<std::string> tokens) {
    std::vector<std::string> commands;
    std::string current_cmd = "";

    for (const auto &token : tokens) {
        if (token == "|") {
            commands.push_back(current_cmd);
            current_cmd = "";
            continue;
        }
        if (!current_cmd.empty()) {
            current_cmd += " ";
        }
        current_cmd += token;
    }
    if (!current_cmd.empty()) {
        commands.push_back(current_cmd);
    }

    int last_pipe_fd = -1;
    size_t num_cmds = commands.size();
    std::vector<pid_t> pids;

    for (size_t i = 0; i < num_cmds; ++i) {
        std::stringstream ss(commands[i]);
        std::string arg;
        std::vector<std::string> str_args;

        while (ss >> arg) {
            str_args.push_back(arg);
        }

        if (str_args.empty())
            continue;

        std::vector<char *> args;
        for (auto &s : str_args) {
            args.push_back(const_cast<char *>(s.c_str()));
        }
        args.push_back(nullptr);

        int fds[2];
        if (i < num_cmds - 1) {
            if (pipe(fds) < 0) {
                perror("pipe error");
                return;
            }
        }

        pid_t pid = fork();
        if (pid == -1) {
            perror("fork error");
            return;
        }

        if (pid == 0) {
            if (last_pipe_fd != -1) {
                dup2(last_pipe_fd, STDIN_FILENO);
                close(last_pipe_fd);
            }
            if (i < num_cmds - 1) {
                dup2(fds[1], STDOUT_FILENO);
                close(fds[0]);
                close(fds[1]);
            }
            if (str_args[0] == "echo") {
                handle_echo(str_args);
                _exit(0);
            } else if (str_args[0] == "pwd") {
                handle_pwd();
                _exit(0);
            } else if (str_args[0] == "type") {
                handle_type(str_args);
                _exit(0);
            } else if (str_args[0] == "exit") {
                _exit(0);
            } else if (str_args[0] == "cd") {
                handle_cd(str_args);
                _exit(0);
            }
            execvp(args[0], args.data());
            perror("execvp failed");
            _exit(1);
        }

        pids.push_back(pid);

        if (last_pipe_fd != -1) {
            close(last_pipe_fd);
        }

        if (i < num_cmds - 1) {
            close(fds[1]);
            last_pipe_fd = fds[0];
        }
    }

    for (pid_t p : pids) {
        int status;
        waitpid(p, &status, 0);
    }
}
