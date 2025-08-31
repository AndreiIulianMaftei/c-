#include "Command.h"
#include <iostream>
#include <sstream>
#include <algorithm>
#include <stdexcept>

std::string trim(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) return "";
    size_t end = str.find_last_not_of(" \t\n\r");
    return str.substr(start, end - start + 1);
}

std::vector<std::string> split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::stringstream ss(str);
    std::string token;
    while (std::getline(ss, token, delimiter)) {
        tokens.push_back(trim(token));
    }
    return tokens;
}

std::string toLower(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(), ::tolower);
    return result;
}

std::string suggest_command(const std::string& input) {
    std::string lower_input = toLower(input);

    // Simple command suggestions based on common typos
    if (lower_input.find("creat") == 0) return "CREATE";
    if (lower_input.find("insrt") == 0 || lower_input.find("inser") == 0) return "INSERT";
    if (lower_input.find("selct") == 0 || lower_input.find("selec") == 0) return "SELECT";
    if (lower_input.find("updat") == 0 || lower_input.find("updte") == 0) return "UPDATE";
    if (lower_input.find("delet") == 0 || lower_input.find("delte") == 0) return "DELETE";

    return "Unknown command";
}

CommandType getCommandType(const std::string& command) {
    std::string trimmed = trim(command);
    std::string lower = toLower(trimmed);

    if (lower.find("create table") == 0) return CREATE_TABLE;
    if (lower.find("insert into") == 0) return INSERT_INTO;
    if (lower.find("select") == 0) return SELECT_FROM;
    if (lower.find("update") == 0) return UPDATE_SET;
    if (lower.find("delete from") == 0) return DELETE_FROM;

    return UNKNOWN;
}

Table* findTable(const std::string& name, std::vector<Table>& tables) {
    for (auto& table : tables) {
        if (table.getName() == name) {
            return &table;
        }
    }
    return nullptr;
}

void executeCommand(const std::string& command, std::vector<Table>& tables) {
    std::string trimmed = trim(command);
    if (trimmed.empty()) {
        throw std::runtime_error("Empty command");
    }

    CommandType type = getCommandType(trimmed);

    switch (type) {
        case CREATE_TABLE:
            parseCreateTable(trimmed, tables);
            break;
        case INSERT_INTO:
            parseInsertInto(trimmed, tables);
            break;
        case SELECT_FROM:
            parseSelectFrom(trimmed, tables);
            break;
        case UPDATE_SET:
            parseUpdateSet(trimmed, tables);
            break;
        case DELETE_FROM:
            parseDeleteFrom(trimmed, tables);
            break;
        case UNKNOWN:
            throw std::runtime_error("Unknown command. Did you mean: " + suggest_command(trimmed) + "?");
    }
}

void parseCreateTable(const std::string& command, std::vector<Table>& tables) {
    // Expected format: CREATE TABLE tablename (col1 type1, col2 type2)
    std::string lower = toLower(command);
    size_t tablePos = lower.find("table");
    if (tablePos == std::string::npos) {
        throw std::runtime_error("Invalid CREATE TABLE syntax: missing TABLE keyword");
    }

    // Find table name
    size_t nameStart = command.find_first_not_of(" \t", tablePos + 5);
    if (nameStart == std::string::npos) {
        throw std::runtime_error("Invalid CREATE TABLE syntax: missing table name");
    }

    size_t nameEnd = command.find_first_of(" \t(", nameStart);
    if (nameEnd == std::string::npos) {
        throw std::runtime_error("Invalid CREATE TABLE syntax: missing column definitions");
    }

    std::string tableName = command.substr(nameStart, nameEnd - nameStart);

    // Check if table already exists
    if (findTable(tableName, tables) != nullptr) {
        throw std::runtime_error("Table '" + tableName + "' already exists");
    }

    // Parse column definitions
    size_t parenStart = command.find('(', nameEnd);
    size_t parenEnd = command.find(')', parenStart);
    if (parenStart == std::string::npos || parenEnd == std::string::npos) {
        throw std::runtime_error("Invalid CREATE TABLE syntax: missing parentheses for column definitions");
    }

    std::string columnDefs = command.substr(parenStart + 1, parenEnd - parenStart - 1);
    std::vector<std::string> columns = split(columnDefs, ',');

    if (columns.size() != 2) {
        throw std::runtime_error("Invalid CREATE TABLE syntax: exactly 2 columns required");
    }

    // Parse first column
    std::vector<std::string> col1Parts = split(columns[0], ' ');
    if (col1Parts.size() != 2) {
        throw std::runtime_error("Invalid column definition: " + columns[0]);
    }

    // Parse second column
    std::vector<std::string> col2Parts = split(columns[1], ' ');
    if (col2Parts.size() != 2) {
        throw std::runtime_error("Invalid column definition: " + columns[1]);
    }

    // Validate column types
    std::string col1Type = toLower(col1Parts[1]);
    std::string col2Type = toLower(col2Parts[1]);

    if (col1Type != "int" && col1Type != "string") {
        throw std::runtime_error("Invalid column type: " + col1Parts[1] + ". Must be 'int' or 'string'");
    }
    if (col2Type != "int" && col2Type != "string") {
        throw std::runtime_error("Invalid column type: " + col2Parts[1] + ". Must be 'int' or 'string'");
    }

    // Create the table
    tables.emplace_back(tableName, col1Parts[0], col1Type, col2Parts[0], col2Type);
    std::cout << "Table '" << tableName << "' created successfully." << std::endl;
}

void parseInsertInto(const std::string& command, std::vector<Table>& tables) {
    // Expected format: INSERT INTO tablename VALUES (val1, val2), (val3, val4), ...
    std::string lower = toLower(command);
    size_t intoPos = lower.find("into");
    size_t valuesPos = lower.find("values");

    if (intoPos == std::string::npos || valuesPos == std::string::npos) {
        throw std::runtime_error("Invalid INSERT syntax: missing INTO or VALUES keyword");
    }

    // Extract table name
    size_t nameStart = command.find_first_not_of(" \t", intoPos + 4);
    size_t nameEnd = command.find_first_of(" \t", nameStart);
    if (nameStart == std::string::npos || nameEnd == std::string::npos) {
        throw std::runtime_error("Invalid INSERT syntax: missing table name");
    }

    std::string tableName = command.substr(nameStart, nameEnd - nameStart);

    // Find table
    Table* table = findTable(tableName, tables);
    if (table == nullptr) {
        throw std::runtime_error("Table '" + tableName + "' does not exist");
    }

    // Parse values - handle multiple value sets
    std::string valuesSection = command.substr(valuesPos + 6); // after "VALUES"
    valuesSection = trim(valuesSection);

    // Find all value sets between parentheses
    std::vector<std::string> valueSets;
    size_t pos = 0;

    while (pos < valuesSection.length()) {
        size_t parenStart = valuesSection.find('(', pos);
        if (parenStart == std::string::npos) break;

        size_t parenEnd = valuesSection.find(')', parenStart);
        if (parenEnd == std::string::npos) {
            throw std::runtime_error("Invalid INSERT syntax: missing closing parenthesis");
        }

        std::string valueSet = valuesSection.substr(parenStart + 1, parenEnd - parenStart - 1);
        valueSets.push_back(valueSet);

        pos = parenEnd + 1;

        // Skip comma and whitespace
        while (pos < valuesSection.length() && (valuesSection[pos] == ',' || valuesSection[pos] == ' ' || valuesSection[pos] == '\t')) {
            pos++;
        }
    }

    if (valueSets.empty()) {
        throw std::runtime_error("Invalid INSERT syntax: no values found");
    }

    // Process each value set
    for (const auto& valueSet : valueSets) {
        std::vector<std::string> values = split(valueSet, ',');

        if (values.size() != 2) {
            throw std::runtime_error("Invalid INSERT syntax: exactly 2 values required per row");
        }

        // Convert values to appropriate types
        ColumnValue col1Value, col2Value;

        // Process first column value
        std::string val1 = trim(values[0]);
        if (val1.front() == '"' && val1.back() == '"') {
            // String value with double quotes
            col1Value = val1.substr(1, val1.length() - 2);
        } else if (val1.front() == '\'' && val1.back() == '\'') {
            // String value with single quotes
            col1Value = val1.substr(1, val1.length() - 2);
        } else {
            // Try to convert to int
            int intVal;
            if (stringToInt(val1, intVal)) {
                col1Value = intVal;
            } else {
                col1Value = val1; // fallback to string
            }
        }

        // Process second column value
        std::string val2 = trim(values[1]);
        if (val2.front() == '"' && val2.back() == '"') {
            // String value with double quotes
            col2Value = val2.substr(1, val2.length() - 2);
        } else if (val2.front() == '\'' && val2.back() == '\'') {
            // String value with single quotes
            col2Value = val2.substr(1, val2.length() - 2);
        } else {
            // Try to convert to int
            int intVal;
            if (stringToInt(val2, intVal)) {
                col2Value = intVal;
            } else {
                col2Value = val2; // fallback to string
            }
        }

        // Insert the values
        table->insert(col1Value, col2Value);
    }

    std::cout << "Inserted " << valueSets.size() << " record(s) successfully." << std::endl;
}

void parseSelectFrom(const std::string& command, std::vector<Table>& tables) {
    // Expected format: SELECT * FROM tablename [WHERE column = value]
    std::string lower = toLower(command);
    size_t fromPos = lower.find("from");

    if (fromPos == std::string::npos) {
        throw std::runtime_error("Invalid SELECT syntax: missing FROM keyword");
    }

    // Extract table name
    size_t nameStart = command.find_first_not_of(" \t", fromPos + 4);
    size_t nameEnd = command.find_first_of(" \t", nameStart);
    if (nameEnd == std::string::npos) nameEnd = command.length();

    if (nameStart == std::string::npos) {
        throw std::runtime_error("Invalid SELECT syntax: missing table name");
    }

    std::string tableName = command.substr(nameStart, nameEnd - nameStart);

    // Find table
    Table* table = findTable(tableName, tables);
    if (table == nullptr) {
        throw std::runtime_error("Table '" + tableName + "' does not exist");
    }

    // Check for WHERE clause
    size_t wherePos = lower.find("where", nameEnd);
    if (wherePos == std::string::npos) {
        // No WHERE clause, select all
        table->select();
    } else {
        // Parse WHERE clause
        std::string whereClause = command.substr(wherePos + 5);
        std::vector<std::string> parts = split(whereClause, '=');

        if (parts.size() != 2) {
            throw std::runtime_error("Invalid WHERE clause: expected 'column = value'");
        }

        std::string columnName = trim(parts[0]);
        std::string valueStr = trim(parts[1]);

        // Convert value
        ColumnValue value;
        if (valueStr.front() == '\'' && valueStr.back() == '\'') {
            value = valueStr.substr(1, valueStr.length() - 2);
        } else {
            int intVal;
            if (stringToInt(valueStr, intVal)) {
                value = intVal;
            } else {
                value = valueStr;
            }
        }

        table->selectWhere(columnName, value);
    }
}

void parseUpdateSet(const std::string& command, std::vector<Table>& tables) {
    // Expected format: UPDATE tablename SET column = value WHERE column = value
    std::string lower = toLower(command);
    size_t setPos = lower.find("set");
    size_t wherePos = lower.find("where");

    if (setPos == std::string::npos || wherePos == std::string::npos) {
        throw std::runtime_error("Invalid UPDATE syntax: missing SET or WHERE keyword");
    }

    // Extract table name
    size_t nameStart = command.find_first_not_of(" \t", 6); // after "UPDATE"
    size_t nameEnd = command.find_first_of(" \t", nameStart);

    if (nameStart == std::string::npos || nameEnd == std::string::npos) {
        throw std::runtime_error("Invalid UPDATE syntax: missing table name");
    }

    std::string tableName = command.substr(nameStart, nameEnd - nameStart);

    // Find table
    Table* table = findTable(tableName, tables);
    if (table == nullptr) {
        throw std::runtime_error("Table '" + tableName + "' does not exist");
    }

    // Parse SET clause
    std::string setClause = command.substr(setPos + 3, wherePos - setPos - 3);
    std::vector<std::string> setParts = split(setClause, '=');

    if (setParts.size() != 2) {
        throw std::runtime_error("Invalid SET clause: expected 'column = value'");
    }

    std::string setColumn = trim(setParts[0]);
    std::string setValue = trim(setParts[1]);

    // Parse WHERE clause
    std::string whereClause = command.substr(wherePos + 5);
    std::vector<std::string> whereParts = split(whereClause, '=');

    if (whereParts.size() != 2) {
        throw std::runtime_error("Invalid WHERE clause: expected 'column = value'");
    }

    std::string whereColumn = trim(whereParts[0]);
    std::string whereValue = trim(whereParts[1]);

    // Convert WHERE value - handle both single and double quotes
    ColumnValue whereVal;
    if ((whereValue.front() == '"' && whereValue.back() == '"') ||
        (whereValue.front() == '\'' && whereValue.back() == '\'')) {
        whereVal = whereValue.substr(1, whereValue.length() - 2);
    } else {
        int intVal;
        if (stringToInt(whereValue, intVal)) {
            whereVal = intVal;
        } else {
            whereVal = whereValue;
        }
    }

    // Find the row to update
    int rowIndex = table->nextWhere(whereColumn, whereVal, 1); // equal comparison
    if (rowIndex == -1) {
        throw std::runtime_error("No matching row found for UPDATE");
    }

    // Convert SET value - handle both single and double quotes properly
    ColumnValue setVal;
    if ((setValue.front() == '"' && setValue.back() == '"') ||
        (setValue.front() == '\'' && setValue.back() == '\'')) {
        setVal = setValue.substr(1, setValue.length() - 2);
    } else {
        int intVal;
        if (stringToInt(setValue, intVal)) {
            setVal = intVal;
        } else {
            setVal = setValue;
        }
    }

    // Determine which column to update and create appropriate values
    if (setColumn == table->getColumn1Name()) {
        ColumnValue col2Val = table->getColumnValue(rowIndex, 2);
        table->update(rowIndex, setVal, col2Val);
    } else if (setColumn == table->getColumn2Name()) {
        ColumnValue col1Val = table->getColumnValue(rowIndex, 1);
        table->update(rowIndex, col1Val, setVal);
    } else {
        throw std::runtime_error("Column '" + setColumn + "' does not exist in table '" + tableName + "'");
    }

    std::cout << "Record updated successfully." << std::endl;
}

void parseDeleteFrom(const std::string& command, std::vector<Table>& tables) {
    // Expected format: DELETE FROM tablename WHERE column operator value
    std::string lower = toLower(command);
    size_t fromPos = lower.find("from");
    size_t wherePos = lower.find("where");

    if (fromPos == std::string::npos || wherePos == std::string::npos) {
        throw std::runtime_error("Invalid DELETE syntax: missing FROM or WHERE keyword");
    }

    // Extract table name
    std::string tableName = trim(command.substr(fromPos + 4, wherePos - fromPos - 4));

    // Find table
    Table* table = findTable(tableName, tables);
    if (table == nullptr) {
        throw std::runtime_error("Table '" + tableName + "' does not exist");
    }

    // Parse WHERE clause - support multiple operators
    std::string whereClause = command.substr(wherePos + 5);

    std::string columnName;
    std::string valueStr;
    int comparisonType = 1; // default to equal

    // Check for different operators in order of precedence (longer ones first)
    if (whereClause.find(">=") != std::string::npos) {
        std::vector<std::string> parts = split(whereClause, '>');
        if (parts.size() != 2 || parts[1].empty() || parts[1][0] != '=') {
            throw std::runtime_error("Invalid WHERE clause: expected 'column >= value'");
        }
        columnName = trim(parts[0]);
        valueStr = trim(parts[1].substr(1)); // remove the '=' part
        comparisonType = 3; // greater or equal
    }
    else if (whereClause.find("<=") != std::string::npos) {
        std::vector<std::string> parts = split(whereClause, '<');
        if (parts.size() != 2 || parts[1].empty() || parts[1][0] != '=') {
            throw std::runtime_error("Invalid WHERE clause: expected 'column <= value'");
        }
        columnName = trim(parts[0]);
        valueStr = trim(parts[1].substr(1)); // remove the '=' part
        comparisonType = 4; // less or equal
    }
    else if (whereClause.find("!=") != std::string::npos) {
        std::vector<std::string> parts = split(whereClause, '!');
        if (parts.size() != 2 || parts[1].empty() || parts[1][0] != '=') {
            throw std::runtime_error("Invalid WHERE clause: expected 'column != value'");
        }
        columnName = trim(parts[0]);
        valueStr = trim(parts[1].substr(1)); // remove the '=' part
        comparisonType = 2; // not equal
    }
    else if (whereClause.find(">") != std::string::npos) {
        std::vector<std::string> parts = split(whereClause, '>');
        if (parts.size() != 2) {
            throw std::runtime_error("Invalid WHERE clause: expected 'column > value'");
        }
        columnName = trim(parts[0]);
        valueStr = trim(parts[1]);
        comparisonType = 5; // strictly greater
    }
    else if (whereClause.find("<") != std::string::npos) {
        std::vector<std::string> parts = split(whereClause, '<');
        if (parts.size() != 2) {
            throw std::runtime_error("Invalid WHERE clause: expected 'column < value'");
        }
        columnName = trim(parts[0]);
        valueStr = trim(parts[1]);
        comparisonType = 6; // strictly less
    }
    else if (whereClause.find("=") != std::string::npos) {
        std::vector<std::string> parts = split(whereClause, '=');
        if (parts.size() != 2) {
            throw std::runtime_error("Invalid WHERE clause: expected 'column = value'");
        }
        columnName = trim(parts[0]);
        valueStr = trim(parts[1]);
        comparisonType = 1; // equal
    }
    else {
        throw std::runtime_error("Invalid WHERE clause: no valid operator found (=, !=, <, >, <=, >=)");
    }

    // Convert value - handle both single and double quotes
    ColumnValue value;
    if ((valueStr.front() == '"' && valueStr.back() == '"') ||
        (valueStr.front() == '\'' && valueStr.back() == '\'')) {
        value = valueStr.substr(1, valueStr.length() - 2);
    } else {
        int intVal;
        if (stringToInt(valueStr, intVal)) {
            value = intVal;
        } else {
            value = valueStr;
        }
    }

    // Find and delete all matching rows (start from the end to maintain indices)
    std::vector<size_t> rowsToDelete;
    for (size_t i = 0; i < table->getRowCount(); ++i) {
        int rowIndex = table->nextWhere(columnName, value, comparisonType);
        if (rowIndex != -1) {
            rowsToDelete.push_back(rowIndex);
        }
    }

    // Alternative approach: scan all rows and collect matching indices
    rowsToDelete.clear();
    for (size_t i = 0; i < table->getRowCount(); ++i) {
        ColumnValue rowValue;
        if (columnName == table->getColumn1Name()) {
            rowValue = table->getColumnValue(i, 1);
        } else if (columnName == table->getColumn2Name()) {
            rowValue = table->getColumnValue(i, 2);
        } else {
            throw std::runtime_error("Column '" + columnName + "' does not exist in table '" + tableName + "'");
        }

        bool shouldDelete = false;

        // Perform comparison based on type
        if (std::holds_alternative<int>(rowValue) && std::holds_alternative<int>(value)) {
            int rowInt = std::get<int>(rowValue);
            int valueInt = std::get<int>(value);

            switch (comparisonType) {
                case 1: shouldDelete = (rowInt == valueInt); break;     // equal
                case 2: shouldDelete = (rowInt != valueInt); break;     // not equal
                case 3: shouldDelete = (rowInt >= valueInt); break;     // greater or equal
                case 4: shouldDelete = (rowInt <= valueInt); break;     // less or equal
                case 5: shouldDelete = (rowInt > valueInt); break;      // strictly greater
                case 6: shouldDelete = (rowInt < valueInt); break;      // strictly less
            }
        } else if (std::holds_alternative<std::string>(rowValue) && std::holds_alternative<std::string>(value)) {
            const std::string& rowStr = std::get<std::string>(rowValue);
            const std::string& valueStr = std::get<std::string>(value);

            switch (comparisonType) {
                case 1: shouldDelete = (rowStr == valueStr); break;     // equal
                case 2: shouldDelete = (rowStr != valueStr); break;     // not equal
                case 3: shouldDelete = (rowStr >= valueStr); break;     // greater or equal (lexicographic)
                case 4: shouldDelete = (rowStr <= valueStr); break;     // less or equal (lexicographic)
                case 5: shouldDelete = (rowStr > valueStr); break;      // strictly greater (lexicographic)
                case 6: shouldDelete = (rowStr < valueStr); break;      // strictly less (lexicographic)
            }
        }

        if (shouldDelete) {
            rowsToDelete.push_back(i);
        }
    }

    if (rowsToDelete.empty()) {
        std::cout << "Warning: No matching rows found for DELETE. No rows were deleted." << std::endl;
        return;
    }

    // Delete rows in reverse order to maintain indices
    for (auto it = rowsToDelete.rbegin(); it != rowsToDelete.rend(); ++it) {
        table->deleteRow(*it);
    }

    std::cout << "Deleted " << rowsToDelete.size() << " record(s) successfully." << std::endl;
}
