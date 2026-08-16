#include <iostream>
#include <string>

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
    if (input == "exit")
      break;
    if (input.substr(0, 4) == "type")
    {
      std::string ss = input.substr(5);
      if (ss == "echo" || ss == "exit" || ss == "type")
        std::cout << ss << " is a shell builtin\n";
      else
      {
        std::cout << ss << " command not found\n";
      }
      continue;
    }
    if (input.substr(0, 4) == "echo")
    {
      std::cout << input.substr(5) << '\n';
    }
    else
      std::cout << input << ": command not found" << std::endl;
  }
}
