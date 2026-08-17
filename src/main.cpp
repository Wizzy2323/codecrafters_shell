#include <iostream>
#include <string>
#include <sstream>
#include <cstdlib>
#include <unistd.h>
#include <sys/wait.h>
#include <cctype>
#include <vector>
#include <limits.h>
bool isBuiltin(const std::string &command)
{
  return command == "echo" ||
         command == "exit" ||
         command == "type" ||
         command == "pwd" ||
         command == "cd";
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
    std::stringstream commandLine(input);
    std::vector<std::string> tokens;
    std::string token;
    while (std::getline(commandLine, token, ' '))
    {
      if (!token.empty())
        tokens.push_back(token);
    }
    while (!input.empty() &&
           std::isspace(static_cast<unsigned char>(input[0])))
    {
      input.erase(0, 1);
    }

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
    else if (tokens[0] == "echo")
    {
      std::cout << input.substr(5) << '\n';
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
      if(tokens.size()==1||tokens[1]=="~"){
        const char* home = std::getenv("HOME");
        if (home == nullptr) {
                    std::cerr << "cd: HOME environment variable not set\n";
                    continue;
                }
        target_dir=home;
      }
      else if(tokens.size()>1){
        target_dir=tokens[1];
      }
      if(chdir(target_dir.c_str())!=0){
        std::cout<<"cd: "<<tokens[1]<<": No such file or directory\n";
      }
      continue;
    }
    else
    {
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