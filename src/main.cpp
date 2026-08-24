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
#include <cstring>
#include <dirent.h>
#include <unordered_set>

#include <readline/readline.h>
#include <readline/history.h>

using namespace std;

const vector<string> builtins = {
    "echo",
    "exit",
    "type",
    "pwd",
    "cd"};

bool isBuiltin(const string &command)
{
  return command == "echo" ||
         command == "exit" ||
         command == "type" ||
         command == "pwd" ||
         command == "cd" ||
         command == "history";
}

vector<string> parse_command_line(const string &input)
{
  vector<string> tokens;
  string token = "";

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

        token.clear();
      }
      else
      {
        token += ch;

        if (is_prev_backslash)
          is_prev_backslash = false;
      }
    }
    else
    {
      token += ch;

      if (is_prev_backslash)
        is_prev_backslash = false;
    }
  }

  if (!token.empty())
    tokens.push_back(token);

  return tokens;
}

void handle_redirection(bool is_stdout_redirect, bool is_stderr_redirect, const string &file_name)
{
  if (is_stdout_redirect && !file_name.empty())
  {
    int fd = open(
        file_name.c_str(),
        O_WRONLY | O_CREAT | O_TRUNC,
        0644);

    if (fd < 0)
    {
      perror("open failed");
      _exit(1);
    }

    dup2(fd, STDOUT_FILENO);
    close(fd);
  }
  else if (is_stderr_redirect && !file_name.empty())
  {
    int fd = open(
        file_name.c_str(),
        O_WRONLY | O_CREAT | O_TRUNC,
        0644);

    if (fd < 0)
    {
      perror("open failed");
      _exit(1);
    }

    dup2(fd, STDERR_FILENO);
    close(fd);
  }
}

void handle_double_redirection(bool is_stdoutdouble_redirect, bool is_stderrdouble_redirect, string &file_name)
{
  if (is_stdoutdouble_redirect && !file_name.empty())
  {
    int fd = open(
        file_name.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);

    if (fd < 0)
    {
      perror("open failed");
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
      perror("open failed");
      _exit(1);
    }

    dup2(fd, STDERR_FILENO);
    close(fd);
  }
}
void handle_type(const vector<string> &tokens)
{
  if (tokens.size() < 2)
    return;

  string command = tokens[1];

  if (isBuiltin(command))
  {
    cout << command << " is a shell builtin\n";
    return;
  }

  const char *pathEnv = getenv("PATH");

  bool found = false;

  if (pathEnv != nullptr)
  {
    stringstream path(pathEnv);
    string directory;

    while (getline(path, directory, ':'))
    {
      if (directory.empty())
        directory = ".";

      string fullPath = directory + "/" + command;

      if (access(fullPath.c_str(), X_OK) == 0)
      {
        cout << command << " is " << fullPath << '\n';
        found = true;
        break;
      }
    }
  }

  if (!found)
  {
    cout << command << ": not found\n";
  }
}

void handle_echo(const vector<string> &tokens)
{
  if (tokens.size() == 1)
    return;

  for (size_t i = 1; i < tokens.size(); i++)
  {
    cout << tokens[i];

    if (i + 1 < tokens.size())
      cout << " ";
  }

  cout << "\n";
}

void handle_pwd()
{
  char buffer[PATH_MAX];

  if (getcwd(buffer, sizeof(buffer)) != nullptr)
  {
    cout << buffer << '\n';
  }
  else
  {
    cerr << "getcwd failed!\n";
  }
}

void handle_cd(const vector<string> &tokens)
{
  string target_dir;

  if (tokens.size() == 1 || tokens[1] == "~")
  {
    const char *home = getenv("HOME");

    if (home == nullptr)
    {
      cerr << "cd: HOME environment variable not set\n";
      return;
    }

    target_dir = home;
  }
  else
  {
    target_dir = tokens[1];
  }

  if (chdir(target_dir.c_str()) != 0)
  {
    cerr << "cd: " << target_dir << ": No such file or directory\n";
  }
}

vector<string> get_completions(const string &prefix)
{
  vector<string> result;

  unordered_set<string> seen;

  for (const string &name : builtins)
  {
    if (name.compare(0, prefix.size(), prefix) == 0)
    {
      if (seen.insert(name).second)
      {
        result.push_back(name);
      }
    }
  }

  const char *pathEnv = getenv("PATH");

  if (pathEnv == nullptr)
    return result;

  stringstream path(pathEnv);
  string directory;

  while (getline(path, directory, ':'))
  {
    if (directory.empty())
      directory = ".";

    DIR *dir = opendir(directory.c_str());

    if (dir == nullptr)
      continue;

    struct dirent *entry;

    while ((entry = readdir(dir)) != nullptr)
    {
      string name = entry->d_name;

      if (name.compare(0, prefix.size(), prefix) != 0)
        continue;

      string fullPath = directory + "/" + name;

      if (access(fullPath.c_str(), X_OK) == 0)
      {
        if (seen.insert(name).second)
        {
          result.push_back(name);
        }
      }
    }

    closedir(dir);
  }

  return result;
}

char *command_generator(const char *text, int state)
{
  static vector<string> matches;
  static size_t index;

  if (state == 0)
  {
    index = 0;

    matches = get_completions(text);
  }

  if (index < matches.size())
  {
    return strdup(matches[index++].c_str());
  }

  return nullptr;
}

char **custom_completion(const char *text, int start, int end)
{
  (void)end;
  // rl_attempted_completion_over = 1;
  if (start == 0)
  {
    return rl_completion_matches(text, command_generator);
  }
  return nullptr;
}
vector<char *> make_args(vector<string> &cmd)
{
  vector<char *> args;

  for (string &s : cmd)
    args.push_back(s.data());

  args.push_back(nullptr);

  return args;
}
void handle_pipe(std::vector<std::string> tokens)
{
  // vector<string> cmd1, cmd2;
  // int i = 0;
  // while (tokens[i] != "|")
  // {
  //   cmd1.push_back(tokens[i]);
  //   i++;
  // }

  // i++;
  // while (i < tokens.size())
  // {
  //   cmd2.push_back(tokens[i]);
  //   i++;
  // }
  // vector<char *> args1 = make_args(cmd1);
  // vector<char *> args2 = make_args(cmd2);
  // int fds[2];

  // if (pipe(fds) == -1)
  // {
  //   perror("pipe");
  //   return;
  // }

  // int pid1 = fork();

  // if (pid1 == -1)
  // {
  //   perror("fork");
  //   return;
  // }

  // if (pid1 == 0)
  // {
  //   dup2(fds[1], STDOUT_FILENO);

  //   close(fds[0]);
  //   close(fds[1]);
  //   if (cmd1[0] == "echo")
  //   {
  //     handle_echo(cmd1);
  //     exit(0);
  //   }
  //   else if (cmd1[0] == "pwd")
  //   {
  //     handle_pwd();
  //     exit(0);
  //   }
  //   else if (cmd1[0] == "type")
  //   {
  //     handle_type(cmd1);
  //     exit(0);
  //   }
  //   else if (cmd1[0] == "exit")
  //   {
  //     exit(0);
  //   }
  //   else if (cmd1[0] == "cd")
  //   {
  //     handle_cd(cmd1);
  //     exit(0);
  //   }
  //   execvp(args1[0], args1.data());

  //   perror("execvp");
  //   exit(1);
  // }

  // int pid2 = fork();

  // if (pid2 == -1)
  // {
  //   perror("fork");
  //   return;
  // }

  // if (pid2 == 0)
  // {
  //   dup2(fds[0], STDIN_FILENO);

  //   close(fds[0]);
  //   close(fds[1]);
  //   if (cmd2[0] == "echo")
  //   {
  //     handle_echo(cmd2);
  //     exit(0);
  //   }
  //   else if (cmd2[0] == "pwd")
  //   {
  //     handle_pwd();
  //     exit(0);
  //   }
  //   else if (cmd2[0] == "type")
  //   {
  //     handle_type(cmd2);
  //     exit(0);
  //   }
  //   else if (cmd2[0] == "exit")
  //   {
  //     exit(0);
  //   }
  //   else if (cmd2[0] == "cd")
  //   {
  //     handle_cd(cmd2);
  //     exit(0);
  //   }
  //   execvp(args2[0], args2.data());

  //   perror("execvp");
  //   exit(1);
  // }

  // close(fds[0]);
  // close(fds[1]);

  // waitpid(pid1, nullptr, 0);
  // waitpid(pid2, nullptr, 0);
  std::vector<std::string> commands;
  std::string current_cmd = "";
  for (const auto &token : tokens)
  {
    if (token == "|")
    {
      commands.push_back(current_cmd);
      current_cmd = "";
      continue;
    }
    if (!current_cmd.empty())
    {
      current_cmd += " ";
    }
    current_cmd += token;
  }
  if (!current_cmd.empty())
  {
    commands.push_back(current_cmd);
  }

  int last_pipe_fd = -1;
  size_t num_cmds = commands.size();
  std::vector<pid_t> pids;

  for (size_t i = 0; i < num_cmds; ++i)
  {
    std::stringstream ss(commands[i]);
    std::string arg;
    std::vector<std::string> str_args;

    while (ss >> arg)
    {
      str_args.push_back(arg);
    }

    if (str_args.empty())
      continue;

    std::vector<char *> args;
    for (auto &s : str_args)
    {
      args.push_back(const_cast<char *>(s.c_str()));
    }
    args.push_back(nullptr);

    int fds[2];
    if (i < num_cmds - 1)
    {
      if (pipe(fds) < 0)
      {
        perror("pipe error");
        return;
      }
    }

    pid_t pid = fork();
    if (pid == -1)
    {
      perror("fork error");
      return;
    }

    if (pid == 0)
    {
      if (last_pipe_fd != -1)
      {
        dup2(last_pipe_fd, STDIN_FILENO);
        close(last_pipe_fd);
      }
      if (i < num_cmds - 1)
      {
        dup2(fds[1], STDOUT_FILENO);
        close(fds[0]);
        close(fds[1]);
      }
      if (str_args[0] == "echo")
      {
        handle_echo(str_args);
        _exit(0);
      }
      else if (str_args[0] == "pwd")
      {
        handle_pwd();
        _exit(0);
      }
      else if (str_args[0] == "type")
      {
        handle_type(str_args);
        _exit(0);
      }
      else if (str_args[0] == "exit")
      {
        _exit(0);
      }
      else if (str_args[0] == "cd")
      {
        handle_cd(str_args);
        _exit(0);
      }
      execvp(args[0], args.data());
      perror("execvp failed");
      _exit(1);
    }

    pids.push_back(pid);

    if (last_pipe_fd != -1)
    {
      close(last_pipe_fd);
    }

    if (i < num_cmds - 1)
    {
      close(fds[1]);
      last_pipe_fd = fds[0];
    }
  }

  for (pid_t p : pids)
  {
    int status;
    waitpid(p, &status, 0);
  }
}
int main()
{
  cout << unitbuf;
  cerr << unitbuf;

  rl_attempted_completion_function = custom_completion;

  rl_completion_append_character = ' ';

  vector<string> history;
  while (true)
  {
    char *input_buff = readline("$ ");

    if (input_buff == nullptr)
    {
      break;
    }

    string input(input_buff);

    history.push_back(input);
    free(input_buff);

    if (input.empty())
    {
      continue;
    }

    add_history(input.c_str());

    while (!input.empty() && isspace(static_cast<unsigned char>(input[0])))
    {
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
      else if (tokens[i] == "|")
      {
        is_pipe_present = true;
      }

      args.push_back(tokens[i].data());
    }

    bool is_redirect = is_stdout_redirect || is_stderr_redirect;

    bool is_double_redirect = is_stdoutdouble_redirect || is_stderrdouble_redirect;

    args.push_back(nullptr);
    if (is_pipe_present)
    {
      handle_pipe(tokens);
    }
    else if (tokens[0] == "exit")
    {
      break;
    }

    else if (tokens[0] == "type" && !is_redirect && !is_double_redirect)
    {
      handle_type(tokens);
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
    else if (tokens[0] == "history" && !is_redirect && !is_double_redirect)
    {
      int start;
      if (tokens.size() == 1)
        start = 0;
      else
      {
        int n = stoi(tokens[1]);
        start = history.size() - (n);
      }
      for (int i = start; i < history.size(); i++)
      {
        cout << "    " << i + 1 << "  " << history[i] << "\n";
      }
    }
    else
    {

      pid_t pid = fork();

      if (pid == -1)
      {
        cerr << "Fork failed\n";
        continue;
      }

      if (pid == 0)
      {
        handle_redirection(is_stdout_redirect, is_stderr_redirect, file_name);
        handle_double_redirection(is_stdoutdouble_redirect, is_stderrdouble_redirect, file_name);
        execvp(args[0], args.data());

        cerr << input << ": command not found\n";
        _exit(1);
      }

      else
      {
        waitpid(pid, nullptr, 0);
      }
    }
  }

  return 0;
}