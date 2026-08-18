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
  std::stringstream commandLine(input);
  std::vector<std::string> tokens;
  std::string token = "";
  bool inside_single_quote = false;
  bool inside_double_quote = false;
  bool is_prev_backslash = false;
  for (int i = 0; i < input.size(); i++)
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
int main()
{
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  while (true)
  {
    std::cout << "$ ";

    std::string input;
    std::getline(std::cin, input);
    while (!input.empty() && std::isspace(static_cast<unsigned char>(input[0])))
    {
      input.erase(0, 1);
    }
    std::vector<std::string> tokens = parse_command_line(input);
    if (tokens.empty())
      continue;
    std::vector<char *> args;
    bool is_redirection_present = false;
    std::string file_name;
    for (auto &i : tokens)
    {
      if (i == ">" || i == "1>")
      {
        is_redirection_present = true;
      }
      if (!is_redirection_present)
        args.push_back(i.data());
      file_name = i;
    }
    args.push_back(nullptr);
    if (tokens[0] == "exit")
    {
      break;
    }
    if (tokens[0] == "type")
    {
      std::string command = input.substr(5);

      if (isBuiltin(command))
      {
        std::cout << command << " is a shell builtin\n";
        continue;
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
    else if (tokens[0] == "echo" && !is_redirection_present)
    {
      if (tokens.size() == 1)
        continue;
      for (int i = 1; i < tokens.size(); i++)
        std::cout << tokens[i] << " ";
      std::cout << "\n";
    }
    else if (tokens[0] == "pwd")
    {
      char buffer[PATH_MAX];
      if (getcwd(buffer, sizeof(buffer)) != nullptr)
      {
        std::cout << buffer << '\n';
      }
      else
        std::cerr << "getcwd failed!\n";
      continue;
    }
    else if (tokens[0] == "cd")
    {
      std::string target_dir;
      if (tokens.size() == 1 || tokens[1] == "~")
      {
        const char *home = std::getenv("HOME");
        if (home == nullptr)
        {
          std::cerr << "cd: HOME environment variable not set\n";
          continue;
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
      continue;
    }
    else
    {
      pid_t pid = fork();
      if (pid == -1)
      {
        std::cerr << "Fork failed\n";
        continue;
      }
      if (pid == 0)
      {
        if (is_redirection_present && !file_name.empty())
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
}