#ifndef COMMAND_H
#define COMMAND_H

#include <string>
#include <vector>
#include "Table.h"
#include <climits>

// Inline string to integer conversion function to avoid multiple definitions
inline bool stringToInt(const std::string& str, int& result) {
    if (str.empty()) {
        return false;
    }

    int sign = 1;
    int start = 0;

    // Handle sign
    if (str[0] == '-') {
        sign = -1;
        start = 1;
    } else if (str[0] == '+') {
        start = 1;
    }

    if (start >= str.length()) {
        return false;
    }

    result = 0;
    for (int i = start; i < str.length(); i++) {
        if (str[i] < '0' || str[i] > '9') {
            return false;  // Invalid character
        }

        // Check for overflow before multiplication
        if (result > (INT_MAX - (str[i] - '0')) / 10) {
            return false;  // Overflow
        }

        result = result * 10 + (str[i] - '0');
    }

    result *= sign;
    return true;
}

// Function to execute SQL commands
void executeCommand(const std::string& command, std::vector<Table>& tables);

// Helper functions for command parsing
std::string trim(const std::string& str);
std::vector<std::string> split(const std::string& str, char delimiter);
std::string toLower(const std::string& str);

// Helper function for command suggestions
std::string suggest_command(const std::string& input);

// Command type enumeration
enum CommandType {
    CREATE_TABLE,
    INSERT_INTO,
    SELECT_FROM,
    UPDATE_SET,
    DELETE_FROM,
    UNKNOWN
};

// Function to determine command type
CommandType getCommandType(const std::string& command);

// Specific command parsers
void parseCreateTable(const std::string& command, std::vector<Table>& tables);
void parseInsertInto(const std::string& command, std::vector<Table>& tables);
void parseSelectFrom(const std::string& command, std::vector<Table>& tables);
void parseUpdateSet(const std::string& command, std::vector<Table>& tables);
void parseDeleteFrom(const std::string& command, std::vector<Table>& tables);

// Helper function to find table by name
Table* findTable(const std::string& name, std::vector<Table>& tables);

#endif // COMMAND_H
