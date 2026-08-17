#include <iostream>
#include <string>
#include <sstream>
#include <cstdlib>
#include <unistd.h>
#include <sys/wait.h>
#include <cctype>
#include <vector>

bool isBuiltin(const std::string &command)
{
  return command == "echo" ||
         command == "exit" ||
         command == "type" ||
         command == "pwd";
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

    while (!input.empty() &&
           std::isspace(static_cast<unsigned char>(input[0])))
    {
      input.erase(0, 1);
    }

    if (input == "exit")
    {
      break;
    }
    if (input.rfind("type ", 0) == 0)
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
    else if (input.rfind("echo ", 0) == 0)
    {
      std::cout << input.substr(5) << '\n';
    }
    else if(input.rfind("pwd ",0)==0){
      const char *pathEnv = std::getenv("PATH");
      bool found = false;

      if (pathEnv != nullptr)
      {
        std::stringstream path(pathEnv);
        std::string directory;

        while (std::getline(path, directory, ':'))
        {
          std::string fullPath = directory + "/";

          if (access(fullPath.c_str(), X_OK) == 0)
          {
            std::cout << fullPath << '\n';
            found = true;
            break;
          }
        }
      }
    }
    else
    {
      std::stringstream commandLine(input);
      std::vector<std::string> tokens;
      std::string token;
      while (std::getline(commandLine, token, ' '))
      {
        if (!token.empty())
          tokens.push_back(token);
      }
      std::vector<char *> args;
      for (auto &i : tokens)
      {
        args.push_back(i.data());
      }
      args.push_back(nullptr);
      pid_t pid = fork();
      if (pid == -1)
      {
        std::cerr << "Fork failed\n";
        continue;
      }
      if (pid == 0)
      {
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