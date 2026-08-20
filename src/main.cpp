#include <iostream>
#include <string>
#include <sstream>
#include <cstdlib>
#include <unistd.h>
#include <sys/wait.h>
#include <cctype>
#include <vector>
#include <limits.h>
#include <fcntl.h>
#include <readline/readline.h>
#include <readline/history.h>
#include <cstring>
const std::vector<std::string> builtins = {"echo", "exit"};
bool isBuiltin(const std::string &command)
{
  return command == "echo" ||
         command == "exit" ||
         command == "type" ||
         command == "pwd" ||
         command == "cd";
}

std::vector<std::string> parse_command_line(const std::string &input)
{
  std::vector<std::string> tokens;
  std::string token = "";
  bool inside_single_quote = false;
  bool inside_double_quote = false;
  bool is_prev_backslash = false;

  for (size_t i = 0; i < input.size(); i++)
  {
    char ch = input[i];
    if (ch == '\'' && !inside_double_quote && !is_prev_backslash)
    {
      inside_single_quote = !inside_single_quote;
    }
    else if (ch == '\"' && !inside_single_quote && !is_prev_backslash)
    {
      inside_double_quote = !inside_double_quote;
    }
    else if (ch == '\\' && !is_prev_backslash && !inside_single_quote)
    {
      is_prev_backslash = true;
    }
    else if (ch == ' ' || ch == '\t')
    {
      if (!inside_single_quote && !inside_double_quote && !is_prev_backslash)
      {
        if (!token.empty())
          tokens.push_back(token);
        token = "";
      }
      else
      {
        token += ch;
        if (is_prev_backslash)
          is_prev_backslash = !is_prev_backslash;
      }
    }
    else
    {
      token += ch;
      if (is_prev_backslash)
        is_prev_backslash = !is_prev_backslash;
    }
  }
  if (!token.empty())
    tokens.push_back(token);

  return tokens;
}

void handle_redirection(bool is_stdout_redirect, bool is_stderr_redirect, const std::string &file_name)
{
  if (is_stdout_redirect && !file_name.empty())
  {
    int fd = open(file_name.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0)
    {
      std::perror("open failed");
      _exit(1);
    }
    dup2(fd, STDOUT_FILENO);
    close(fd);
  }
  else if (is_stderr_redirect && !file_name.empty())
  {
    int fd = open(file_name.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0)
    {
      std::perror("open failed");
      _exit(1);
    }
    dup2(fd, STDERR_FILENO);
    close(fd);
  }
}
void handle_double_redirection(bool is_stdoutdouble_redirect, bool is_stderrdouble_redirect, std::string &file_name)
{
  if (is_stdoutdouble_redirect && !file_name.empty())
  {
    int fd = open(file_name.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd < 0)
    {
      std::perror("open failed");
      _exit(1);
    }
    dup2(fd, STDOUT_FILENO);
    close(fd);
  }
  if (is_stderrdouble_redirect && !file_name.empty())
  {
    int fd = open(file_name.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd < 0)
    {
      std::perror("open failed");
      _exit(1);
    }
    dup2(fd, STDERR_FILENO);
    close(fd);
  }
}

void handle_type(const std::string &input)
{
  std::string command = input.substr(5);

  if (isBuiltin(command))
  {
    std::cout << command << " is a shell builtin\n";
    return;
  }

  const char *pathEnv = std::getenv("PATH");
  bool found = false;

  if (pathEnv != nullptr)
  {
    std::stringstream path(pathEnv);
    std::string directory;

    while (std::getline(path, directory, ':'))
    {
      std::string fullPath = directory + "/" + command;

      if (access(fullPath.c_str(), X_OK) == 0)
      {
        std::cout << command << " is " << fullPath << '\n';
        found = true;
        break;
      }
    }
  }

  if (!found)
  {
    std::cout << command << ": not found\n";
  }
}

void handle_echo(const std::vector<std::string> &tokens)
{
  if (tokens.size() == 1)
    return;

  for (size_t i = 1; i < tokens.size(); i++)
  {
    std::cout << tokens[i] << " ";
  }
  std::cout << "\n";
}

void handle_pwd()
{
  char buffer[PATH_MAX];
  if (getcwd(buffer, sizeof(buffer)) != nullptr)
  {
    std::cout << buffer << '\n';
  }
  else
  {
    std::cerr << "getcwd failed!\n";
  }
}

void handle_cd(const std::vector<std::string> &tokens)
{
  std::string target_dir;
  if (tokens.size() == 1 || tokens[1] == "~")
  {
    const char *home = std::getenv("HOME");
    if (home == nullptr)
    {
      std::cerr << "cd: HOME environment variable not set\n";
      return;
    }
    target_dir = home;
  }
  else if (tokens.size() > 1)
  {
    target_dir = tokens[1];
  }

  if (chdir(target_dir.c_str()) != 0)
  {
    std::cout << "cd: " << tokens[1] << ": No such file or directory\n";
  }
}
char *command_generator(const char *text, int state)
{
  static size_t list_index;
  static size_t len;

  if (state == 0)
  {
    list_index = 0;
    len = std::strlen(text);
  }

  while (list_index < builtins.size())
  {
    const std::string &name = builtins[list_index];
    list_index++;

    if (name.compare(0, len, text) == 0)
    {
      return strdup(name.c_str());
    }
  }

  return nullptr;
}
char **custom_completion(const char *text, int start, int end)
{
  // rl_attempted_completion_over = 1;

  if (start == 0)
  {
    return rl_completion_matches(text, command_generator);
  }

  return nullptr;
}

// ----------------------------------------------------
// 4. Main REPL Loop
// ----------------------------------------------------
int main()
{
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;
  // Configure readline options
  rl_attempted_completion_function = custom_completion;

  // Automatically append a space after a successful completion
  rl_completion_append_character = ' ';
  while (true)
  {
    char *input_buff = readline("$ ");
    if (input_buff == nullptr)
    {
      break;
    }
    std::string input(input_buff);
    free(input_buff);
    if (input.empty())
    {
      continue;
    }
    add_history(input.c_str());
    if (input == "exit")
    {
      break;
    }
    while (!input.empty() && std::isspace(static_cast<unsigned char>(input[0])))
    {
      input.erase(0, 1);
    }

    std::vector<std::string> tokens = parse_command_line(input);
    if (tokens.empty())
      continue;

    // Process arguments and check for redirection
    std::vector<char *> args;
    bool is_stdout_redirect = false;
    bool is_stderr_redirect = false;
    bool is_stdoutdouble_redirect = false;
    bool is_stderrdouble_redirect = false;
    std::string file_name;

    for (size_t i = 0; i < tokens.size(); i++)
    {
      if (tokens[i] == ">" || tokens[i] == "1>")
      {
        is_stdout_redirect = true;
        if (i + 1 < tokens.size())
          file_name = tokens[i + 1];
        break;
      }
      else if (tokens[i] == "2>")
      {
        is_stderr_redirect = true;
        if (i + 1 < tokens.size())
          file_name = tokens[i + 1];
        break;
      }
      else if (tokens[i] == ">>" || tokens[i] == "1>>")
      {
        is_stdoutdouble_redirect = true;
        if (i + 1 < tokens.size())
          file_name = tokens[i + 1];
        break;
      }
      else if (tokens[i] == "2>>")
      {
        is_stderrdouble_redirect = true;
        if (i + 1 < tokens.size())
          file_name = tokens[i + 1];
        break;
      }
      args.push_back(tokens[i].data());
    }

    bool is_redirect = is_stdout_redirect || is_stderr_redirect;
    bool is_double_redirect = is_stdoutdouble_redirect || is_stderrdouble_redirect;
    args.push_back(nullptr);

    // --- Command Routing ---
    if (tokens[0] == "exit")
    {
      break;
    }
    else if (tokens[0] == "type" && !is_redirect && !is_double_redirect)
    {
      handle_type(input);
    }
    else if (tokens[0] == "echo" && !is_redirect && !is_double_redirect)
    {
      handle_echo(tokens);
    }
    else if (tokens[0] == "pwd" && !is_redirect && !is_double_redirect)
    {
      handle_pwd();
    }
    else if (tokens[0] == "cd" && !is_redirect && !is_double_redirect)
    {
      handle_cd(tokens);
    }
    else
    {
      // Fork and Execute
      pid_t pid = fork();
      if (pid == -1)
      {
        std::cerr << "Fork failed\n";
        continue;
      }

      if (pid == 0)
      {
        handle_redirection(is_stdout_redirect, is_stderr_redirect, file_name);
        handle_double_redirection(is_stdoutdouble_redirect, is_stderrdouble_redirect, file_name);
        execvp(args[0], args.data());
        std::cerr << input << ": command not found\n";
        exit(1);
      }
      else
      {
        waitpid(pid, nullptr, 0);
      }
    }
  }

  return 0;
}