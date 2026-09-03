#include "parser.h"

bool isBuiltin(const std::string &command) {
    return command == "echo" ||
           command == "exit" ||
           command == "type" ||
           command == "pwd"  ||
           command == "cd"   ||
           command == "history";
}

std::vector<std::string> parse_command_line(const std::string &input) {
    std::vector<std::string> tokens;
    std::string token = "";

    bool inside_single_quote = false;
    bool inside_double_quote = false;
    bool is_prev_backslash = false;

    for (size_t i = 0; i < input.size(); i++) {
        char ch = input[i];

        if (ch == '\'' && !inside_double_quote && !is_prev_backslash) {
            inside_single_quote = !inside_single_quote;
        } else if (ch == '\"' && !inside_single_quote && !is_prev_backslash) {
            inside_double_quote = !inside_double_quote;
        } else if (ch == '\\' && !is_prev_backslash && !inside_single_quote) {
            is_prev_backslash = true;
        } else if (ch == ' ' || ch == '\t') {
            if (!inside_single_quote && !inside_double_quote && !is_prev_backslash) {
                if (!token.empty())
                    tokens.push_back(token);
                token.clear();
            } else {
                token += ch;
                if (is_prev_backslash)
                    is_prev_backslash = false;
            }
        } else {
            token += ch;
            if (is_prev_backslash)
                is_prev_backslash = false;
        }
    }

    if (!token.empty())
        tokens.push_back(token);

    return tokens;
}
