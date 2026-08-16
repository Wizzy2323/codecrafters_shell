#include <iostream>
#include <bits/stdc++.h>

int main()
{
  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  // TODO: Uncomment the code below to pass the first stage
  while (true)
  {
    std::cout << "$ ";
    std::string input;
    std::getline(std::cin, input);
    while (!input.empty() && std::isspace(input[0]))
    {
      input.erase(0, 1);
    }
    if (input == "exit")
    {
      break;
    }
    if (input.substr(0, 5) == "type ")
    {
      std::string command = input.substr(5);
      if (command == "echo" || command == "exit" || command == "type")
        std::cout << command << " is a shell builtin\n";
      else
      {
        const char *pathEnv = std::getenv("PATH");
        if (pathEnv != nullptr)
        {
          std::stringstream path(pathEnv);
          std::string directory;
          bool flag=false;
          while (std::getline(path, directory, ':'))
          {
            std::string fullPath = directory + '/' + command;
            if (access(fullPath.c_str(), X_OK) == 0)
            {
              flag=true;
              std::cout << command << " is " << fullPath << '\n';
              break;
            }
          }
          if(!flag){
            std::cout<<command<<" not found\n";
          }
        }
      }
    }
    else if (input.substr(0, 5) == "echo ")
    {
      std::cout << input.substr(5) << '\n';
    }
    else
      std::cout << input << ": command not found\n";
  }
}
