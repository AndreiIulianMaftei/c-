#include "Table.h"
#include <stdexcept>
#include <iomanip>

// Custom string to integer conversion function for Table.cpp
bool stringToInt2(const std::string& str, int& result) {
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

// Constructor
Table::Table(const std::string& table_name,
             const std::string& col1_name, const std::string& col1_type,
             const std::string& col2_name, const std::string& col2_type)
    : name(table_name), column1_name(col1_name), column1_type(col1_type),
      column2_name(col2_name), column2_type(col2_type) {

    if (!isValidType(col1_type) || !isValidType(col2_type)) {
        throw std::invalid_argument("Column types must be 'int' or 'string'");
    }
}

// Basic operations
void Table::insert(const ColumnValue& col1_value, const ColumnValue& col2_value) {
    ColumnValue col1 = col1_value;
    ColumnValue col2 = col2_value;
    // Check and convert col1 if needed
    if (column1_type == "int" && std::holds_alternative<std::string>(col1)) {
        try {
            int intValue;
            if (!stringToInt2(std::get<std::string>(col1), intValue)) {
                throw std::invalid_argument("Invalid integer value");
            }
            col1 = intValue;
        } catch (...) {
            std::cerr << "Error: Cannot convert '" << std::get<std::string>(col1) << "' to int for column '" << column1_name << "'. Skipping insert.\n";
            return;
        }
    }
    // Check and convert col2 if needed
    if (column2_type == "int" && std::holds_alternative<std::string>(col2)) {
        try {
            int intValue;
            if (!stringToInt2(std::get<std::string>(col2), intValue)) {
                throw std::invalid_argument("Invalid integer value");
            }
            col2 = intValue;
        } catch (...) {
            std::cerr << "Error: Cannot convert '" << std::get<std::string>(col2) << "' to int for column '" << column2_name << "'. Skipping insert.\n";
            return;
        }
    }
    if (!isCompatibleValue(col1, column1_type) || !isCompatibleValue(col2, column2_type)) {
        throw std::invalid_argument("Value types don't match column types");
    }

    column1_data.push_back(col1);
    column2_data.push_back(col2);
}
void Table::canInsert(const ColumnValue& col1_value, const ColumnValue& col2_value) {
    if (!isCompatibleValue(col1_value, column1_type) ||
        !isCompatibleValue(col2_value, column2_type)) {
        throw std::invalid_argument("Value types don't match column types");
    }
}

void Table::deleteRow(size_t index) {
    if (index >= getRowCount()) {
        throw std::out_of_range("Row index out of range");
    }

    column1_data.erase(column1_data.begin() + index);
    column2_data.erase(column2_data.begin() + index);
}
int Table::nextWhere(const::std::string& column_name, const ColumnValue& value, int type_of_compare ) const{

    switch (type_of_compare) {
        case 1: // equal
            for (size_t i = 0; i < getRowCount(); ++i) {
                if (column_name == column1_name && column1_data[i] == value) {
                    return i;
                } else if (column_name == column2_name && column2_data[i] == value) {
                    return i;
                }
            }
            break;
        case 2: // not equal
            for (size_t i = 0; i < getRowCount(); ++i) {
                if (column_name == column1_name && column1_data[i] != value) {
                    return i;
                } else if (column_name == column2_name && column2_data[i] != value) {
                    return i;
                }
            }
            break;
        case 3: //greater or equal
            for (size_t i = 0; i < getRowCount(); ++i) {
                if (column_name == column1_name && std::holds_alternative<int>(column1_data[i]) && std::holds_alternative<int>(value) && std::get<int>(column1_data[i]) >= std::get<int>(value)) {
                    return i;
                } else if (column_name == column2_name && std::holds_alternative<int>(column2_data[i]) && std::holds_alternative<int>(value) && std::get<int>(column2_data[i]) >= std::get<int>(value)) {
                    return i;
                }
            }
            break;
        case 4: //less or equal
            for (size_t i = 0; i < getRowCount(); ++i) {
                if (column_name == column1_name && std::holds_alternative<int>(column1_data[i]) && std::holds_alternative<int>(value) && std::get<int>(column1_data[i]) <= std::get<int>(value)) {
                    return i;
                } else if (column_name == column2_name && std::holds_alternative<int>(column2_data[i]) && std::holds_alternative<int>(value) && std::get<int>(column2_data[i]) <= std::get<int>(value)) {
                    return i;
                }
            }
            break;
        case 5: //strictly greater
            for (size_t i = 0; i < getRowCount(); ++i) {
                if (column_name == column1_name && std::holds_alternative<int>(column1_data[i]) && std::holds_alternative<int>(value) && std::get<int>(column1_data[i]) > std::get<int>(value)) {
                    return i;
                } else if (column_name == column2_name && std::holds_alternative<int>(column2_data[i]) && std::holds_alternative<int>(value) && std::get<int>(column2_data[i]) > std::get<int>(value)) {
                    return i;
                }
            }
            break;
        case 6: //strictly less
            for (size_t i = 0; i < getRowCount(); ++i) {
                if (column_name == column1_name && std::holds_alternative<int>(column1_data[i]) && std::holds_alternative<int>(value) && std::get<int>(column1_data[i]) < std::get<int>(value)) {
                    return i;
                } else if (column_name == column2_name && std::holds_alternative<int>(column2_data[i]) && std::holds_alternative<int>(value) && std::get<int>(column2_data[i]) < std::get<int>(value)) {
                    return i;
                }
            }
            break;
    }
    return -1; // not found

}
void Table::select() const {
    std::cout << "Table: " << name << std::endl;
    std::cout << std::left << std::setw(15) << column1_name << " | " << column2_name << std::endl;
    std::cout << "--------------------------------" << std::endl;

    for (size_t i = 0; i < getRowCount(); ++i) {
        printRow(i);
    }
    std::cout << std::endl;
}

void Table::selectWhere(const std::string& column_name, const ColumnValue& value) const {
    std::cout << "Table: " << name << " (WHERE " << column_name << " = " << valueToString(value) << ")" << std::endl;
    std::cout << std::left << std::setw(15) << column1_name << " | " << column2_name << std::endl;
    std::cout << "--------------------------------" << std::endl;

    for (size_t i = 0; i < getRowCount(); ++i) {
        bool match = false;

        if (column_name == column1_name && column1_data[i] == value) {
            match = true;
        } else if (column_name == column2_name && column2_data[i] == value) {
            match = true;
        }

        if (match) {
            printRow(i);
        }
    }
    std::cout << std::endl;
}

void Table::update(size_t index, const ColumnValue& col1_value, const ColumnValue& col2_value) {
    if (index >= getRowCount()) {
        throw std::out_of_range("Row index out of range");
    }

    if (!isCompatibleValue(col1_value, column1_type) ||
        !isCompatibleValue(col2_value, column2_type)) {
        throw std::invalid_argument("Value types don't match column types");
    }

    column1_data[index] = col1_value;
    column2_data[index] = col2_value;
}

void Table::clear() {
    column1_data.clear();
    column2_data.clear();
}

// Utility operations
size_t Table::getRowCount() const {
    return column1_data.size();
}

void Table::displaySchema() const {
    std::cout << "Table Schema: " << name << std::endl;
    std::cout << "Column 1: " << column1_name << " (" << column1_type << ")" << std::endl;
    std::cout << "Column 2: " << column2_name << " (" << column2_type << ")" << std::endl;
    std::cout << "Rows: " << getRowCount() << std::endl;
    std::cout << std::endl;
}

std::string Table::getName() const {
    return name;
}

// Helper functions
bool Table::isValidType(const std::string& type) const {
    return type == "int" || type == "string";
}

bool Table::isCompatibleValue(const ColumnValue& value, const std::string& expected_type) const {
    if (expected_type == "int") {
        return std::holds_alternative<int>(value);
    } else if (expected_type == "string") {
        return std::holds_alternative<std::string>(value);
    }
    return false;
}

void Table::printRow(size_t index) const {
    std::cout << std::left << std::setw(15) << valueToString(column1_data[index])
              << " | " << valueToString(column2_data[index]) << std::endl;
}

std::string Table::valueToString(const ColumnValue& value) const {
    if (std::holds_alternative<int>(value)) {
        return std::to_string(std::get<int>(value));
    } else {
        return std::get<std::string>(value);
    }
}

std::string Table::getColumn1Name() const {
    return column1_name;
}

std::string Table::getColumn2Name() const {
    return column2_name;
}

ColumnValue Table::getColumnValue(size_t rowIndex, int columnNumber) const {
    if (rowIndex >= getRowCount()) {
        throw std::out_of_range("Row index out of range");
    }

    if (columnNumber == 1) {
        return column1_data[rowIndex];
    } else if (columnNumber == 2) {
        return column2_data[rowIndex];
    } else {
        throw std::invalid_argument("Column number must be 1 or 2");
    }
}
