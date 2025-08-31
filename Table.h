#ifndef TABLE_H
#define TABLE_H

#include <string>
#include <vector>
#include <variant>
#include <iostream>
#include <algorithm>

// Using variant to support both int and string types
using ColumnValue = std::variant<int, std::string>;

class Table {
private:
    std::string name;
    std::vector<ColumnValue> column1_data;
    std::vector<ColumnValue> column2_data;
    std::string column1_name;
    std::string column2_name;
    std::string column1_type; // "int" or "string"
    std::string column2_type; // "int" or "string"

public:
    // Constructor
    Table(const std::string& table_name,
          const std::string& col1_name, const std::string& col1_type,
          const std::string& col2_name, const std::string& col2_type);

    // Destructor
    ~Table() = default;

    // Basic operations
    void insert(const ColumnValue& col1_value, const ColumnValue& col2_value);

    void canInsert(const ColumnValue &col1_value, const ColumnValue &col2_value);

    void deleteRow(size_t index);

    int nextWhere(const std::string &column_name, const ColumnValue &value, int type_of_compare) const;

    void select() const; // Display all rows
    void selectWhere(const std::string& column_name, const ColumnValue& value) const;
    void update(size_t index, const ColumnValue& col1_value, const ColumnValue& col2_value);
    void clear(); // Delete all rows

    // Utility operations
    size_t getRowCount() const;
    void displaySchema() const;
    std::string getName() const;
    std::string getColumn1Name() const;
    std::string getColumn2Name() const;
    ColumnValue getColumnValue(size_t rowIndex, int columnNumber) const;

    // Template operations for various data manipulations
    template<typename T>
    std::vector<size_t> findRowsWithValue(const std::string& column_name, const T& value) const;

    template<typename Predicate>
    void selectWherePredicate(Predicate pred) const;

    template<typename Func>
    void forEach(Func func) const;

private:
    // Helper functions
    bool isValidType(const std::string& type) const;
    bool isCompatibleValue(const ColumnValue& value, const std::string& expected_type) const;
    void printRow(size_t index) const;
    std::string valueToString(const ColumnValue& value) const;
};

// Template method implementations
template<typename T>
std::vector<size_t> Table::findRowsWithValue(const std::string& column_name, const T& value) const {
    std::vector<size_t> indices;

    for (size_t i = 0; i < getRowCount(); ++i) {
        if (column_name == column1_name) {
            if (std::holds_alternative<T>(column1_data[i]) &&
                std::get<T>(column1_data[i]) == value) {
                indices.push_back(i);
            }
        } else if (column_name == column2_name) {
            if (std::holds_alternative<T>(column2_data[i]) &&
                std::get<T>(column2_data[i]) == value) {
                indices.push_back(i);
            }
        }
    }

    return indices;
}

template<typename Predicate>
void Table::selectWherePredicate(Predicate pred) const {
    std::cout << "Table: " << name << std::endl;
    std::cout << column1_name << " | " << column2_name << std::endl;
    std::cout << "----------------" << std::endl;

    for (size_t i = 0; i < getRowCount(); ++i) {
        if (pred(column1_data[i], column2_data[i])) {
            printRow(i);
        }
    }
}

template<typename Func>
void Table::forEach(Func func) const {
    for (size_t i = 0; i < getRowCount(); ++i) {
        func(i, column1_data[i], column2_data[i]);
    }
}

#endif // TABLE_H
