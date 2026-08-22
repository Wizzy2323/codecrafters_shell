#include <iostream>
#include <string>
#include <vector>

using namespace std;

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
      continue;
    }
    else if (ch == '"' && !inside_single_quote && !is_prev_backslash)
    {
      inside_double_quote = !inside_double_quote;
      continue;
    }
    else if (ch == '\\' && !is_prev_backslash && !inside_single_quote)
    {
      is_prev_backslash = true;
      continue;
    }

    if ((ch == ' ' || ch == '\t') && !inside_single_quote && !inside_double_quote && !is_prev_backslash)
    {
      if (!token.empty())
      {
        tokens.push_back(token);
        token.clear();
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

int main()
{
  vector<string> tokens = parse_command_line("cat output.txt");
  for (const auto &t : tokens)
    cout << t << "\n";
  return 0;
}
