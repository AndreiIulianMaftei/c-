#include<iostream>
#include<vector>
#include<fstream>
#include <filesystem>
#include "Table.h"
#include "Command.h"
#include <memory>
#include <map>

// Function to save a table to CSV format
void saveTableToCSV(const Table& table, const std::string& filename) {
    std::ofstream csvFile(filename);
    if (!csvFile.is_open()) {
        std::cerr << "Error: Could not create CSV file: " << filename << std::endl;
        return;
    }

    // Write header row (column names)
    csvFile << table.getColumn1Name() << "," << table.getColumn2Name() << std::endl;

    // Write data rows
    for (size_t i = 0; i < table.getRowCount(); ++i) {
        ColumnValue col1Value = table.getColumnValue(i, 1);
        ColumnValue col2Value = table.getColumnValue(i, 2);

        // Convert column values to strings for CSV
        std::string col1Str, col2Str;
        if (std::holds_alternative<int>(col1Value)) {
            col1Str = std::to_string(std::get<int>(col1Value));
        } else {
            col1Str = "\"" + std::get<std::string>(col1Value) + "\""; // Quote strings
        }

        if (std::holds_alternative<int>(col2Value)) {
            col2Str = std::to_string(std::get<int>(col2Value));
        } else {
            col2Str = "\"" + std::get<std::string>(col2Value) + "\""; // Quote strings
        }

        csvFile << col1Str << "," << col2Str << std::endl;
    }

    csvFile.close();
    std::cout << "Table '" << table.getName() << "' saved to: " << filename << std::endl;
}

void testTableFunctionality() {
    std::cout << "\n=== Comprehensive Table Functionality Tests ===" << std::endl;

    try {
        // Test 1: Create and display table schema
        std::cout << "\n--- Test 1: Table Creation and Schema ---" << std::endl;
        Table testTable("employees", "id", "int", "name", "string");
        testTable.displaySchema();

        // Test 2: Insert data
        std::cout << "\n--- Test 2: Inserting Data ---" << std::endl;
        testTable.insert(1, std::string("Alice"));
        testTable.insert(2, std::string("Bob"));
        testTable.insert(3, std::string("Charlie"));
        testTable.insert(4, std::string("Diana"));
        testTable.insert(5, std::string("Eve"));
        std::cout << "Inserted 5 employees" << std::endl;
        testTable.select();

        // Test 3: Select with WHERE clause
        std::cout << "\n--- Test 3: SELECT WHERE Tests ---" << std::endl;
        testTable.selectWhere("name", std::string("Bob"));
        testTable.selectWhere("id", 3);

        // Test 4: Template operations - find rows
        std::cout << "\n--- Test 4: Template Operations ---" << std::endl;
        auto indices = testTable.findRowsWithValue<int>("id", 2);
        std::cout << "Found " << indices.size() << " rows with id = 2" << std::endl;

        auto nameIndices = testTable.findRowsWithValue<std::string>("name", std::string("Alice"));
        std::cout << "Found " << nameIndices.size() << " rows with name = Alice" << std::endl;

        // Test 5: nextWhere functionality with different comparison types
        std::cout << "\n--- Test 5: nextWhere Comparison Tests ---" << std::endl;
        int equalIndex = testTable.nextWhere("id", 3, 1); // equal
        std::cout << "First row with id = 3: " << equalIndex << std::endl;

        int notEqualIndex = testTable.nextWhere("id", 3, 2); // not equal
        std::cout << "First row with id != 3: " << notEqualIndex << std::endl;

        int greaterEqualIndex = testTable.nextWhere("id", 3, 3); // greater or equal
        std::cout << "First row with id >= 3: " << greaterEqualIndex << std::endl;

        int lessEqualIndex = testTable.nextWhere("id", 3, 4); // less or equal
        std::cout << "First row with id <= 3: " << lessEqualIndex << std::endl;

        int greaterIndex = testTable.nextWhere("id", 3, 5); // strictly greater
        std::cout << "First row with id > 3: " << greaterIndex << std::endl;

        int lessIndex = testTable.nextWhere("id", 3, 6); // strictly less
        std::cout << "First row with id < 3: " << lessIndex << std::endl;

        // Test 6: Update operations
        std::cout << "\n--- Test 6: Update Operations ---" << std::endl;
        std::cout << "Before update:" << std::endl;
        testTable.select();

        testTable.update(1, 2, std::string("Robert")); // Update Bob to Robert
        std::cout << "After updating row 1 (Bob -> Robert):" << std::endl;
        testTable.select();

        // Test 7: Delete operations
        std::cout << "\n--- Test 7: Delete Operations ---" << std::endl;
        std::cout << "Before deletion (current row count: " << testTable.getRowCount() << "):" << std::endl;
        testTable.select();

        testTable.deleteRow(0); // Delete first row (Alice)
        std::cout << "After deleting row 0 (Alice) - new row count: " << testTable.getRowCount() << std::endl;
        testTable.select();

        // Test 8: Template predicate operations
        std::cout << "\n--- Test 8: Template Predicate Operations ---" << std::endl;
        testTable.selectWherePredicate([](const ColumnValue &col1, const ColumnValue &col2) {
            return std::holds_alternative<int>(col1) && std::get<int>(col1) >= 3;
        });

        // Test 9: forEach template operation
        std::cout << "\n--- Test 9: forEach Template Operation ---" << std::endl;
        std::cout << "Using forEach to display all rows with indices:" << std::endl;
        testTable.forEach([](size_t index, const ColumnValue &col1, const ColumnValue &col2) {
            std::cout << "Row " << index << ": ";
            if (std::holds_alternative<int>(col1)) {
                std::cout << std::get<int>(col1);
            } else {
                std::cout << std::get<std::string>(col1);
            }
            std::cout << " | ";
            if (std::holds_alternative<int>(col2)) {
                std::cout << std::get<int>(col2);
            } else {
                std::cout << std::get<std::string>(col2);
            }
            std::cout << std::endl;
        });

        // Test 10: Error handling
        std::cout << "\n--- Test 10: Error Handling Tests ---" << std::endl;

        // Test invalid type insertion
        try {
            testTable.canInsert(std::string("invalid"), 123); // Wrong types
            std::cout << "ERROR: Should have thrown exception for invalid types" << std::endl;
        } catch (const std::exception &e) {
            std::cout << "✓ Correctly caught invalid type error: " << e.what() << std::endl;
        }

        // Test out of range deletion
        try {
            testTable.deleteRow(100); // Out of range
            std::cout << "ERROR: Should have thrown exception for out of range" << std::endl;
        } catch (const std::exception &e) {
            std::cout << "✓ Correctly caught out of range error: " << e.what() << std::endl;
        }

        // Test 11: Clear table
        std::cout << "\n--- Test 11: Clear Table ---" << std::endl;
        std::cout << "Before clear - row count: " << testTable.getRowCount() << std::endl;
        testTable.clear();
        std::cout << "After clear - row count: " << testTable.getRowCount() << std::endl;
        testTable.select();

        // Test 12: Different column types
        std::cout << "\n--- Test 12: Different Column Type Combinations ---" << std::endl;
        Table stringTable("products", "name", "string", "category", "string");
        stringTable.insert(std::string("Laptop"), std::string("Electronics"));
        stringTable.insert(std::string("Book"), std::string("Education"));
        stringTable.displaySchema();
        stringTable.select();

        Table intTable("coordinates", "x", "int", "y", "int");
        intTable.insert(10, 20);
        intTable.insert(30, 40);
        intTable.displaySchema();
        intTable.select();
    } catch (const std::exception &e) {
        std::cerr << "Test error: " << e.what() << std::endl;
    }
}

// Function to load tables from C++ files in input folder
void loadTablesFromCppFiles(std::vector<Table>& tables) {
    std::string inputPath = "../input";

    std::cout << "\n=== Loading tables from C++ files ===" << std::endl;

    try {
        for (const auto& entry : std::filesystem::directory_iterator(inputPath)) {
            if (entry.is_regular_file() && entry.path().extension() == ".cpp") {
                std::string filename = entry.path().filename().string();
                std::cout << "Found C++ file: " << filename << std::endl;

                std::ifstream file(entry.path());
                if (!file.is_open()) {
                    std::cerr << "Could not open file: " << filename << std::endl;
                    continue;
                }

                std::string line;
                std::cout << "Processing commands from " << filename << ":" << std::endl;

                while (std::getline(file, line)) {
                    line = trim(line);
                    if (!line.empty() && line[0] != '/' && line[0] != '*') {
                        // Split line by semicolons to handle multiple commands per line
                        std::vector<std::string> commands = split(line, ';');
                        for (const auto& command : commands) {
                            std::string trimmedCommand = trim(command);
                            if (!trimmedCommand.empty()) {
                                CommandType cmdType = getCommandType(trimmedCommand);
                                if (cmdType != UNKNOWN) {
                                    std::cout << "  Executing: " << trimmedCommand << std::endl;
                                    executeCommand(trimmedCommand, tables);
                                }
                            }
                        }
                    }
                }
                file.close();
            }
        }
    } catch (const std::filesystem::filesystem_error& e) {
        std::cerr << "Filesystem error: " << e.what() << std::endl;
    }
}

// Function to save all tables to CSV files
void saveAllTablesToCSV(const std::vector<Table>& tables) {
    std::cout << "\n=== Saving all tables to CSV files ===" << std::endl;

    for (const auto& table : tables) {
        if (table.getRowCount() > 0) {
            std::string filename = table.getName() + ".csv";
            saveTableToCSV(table, filename);
        } else {
            std::cout << "Table '" << table.getName() << "' is empty, skipping CSV export." << std::endl;
        }
    }
}

int main() {
    std::cout << "Current working directory: " << std::filesystem::current_path() << std::endl;

    // Ask user if they want to load tables from C++ files
    std::cout << "\nDo you want to load tables from C++ files in the input folder? (y/n): ";
    char choice;
    std::cin >> choice;
    std::cin.ignore(); // Clear the input buffer

    std::vector<Table> tables;

    if (choice == 'y' || choice == 'Y') {
        // Load tables from C++ files
        loadTablesFromCppFiles(tables);
    }

    // Read and process commands from input/commands.txt
    std::ifstream inputFile("../input/commands.txt");
    if (!inputFile.is_open()) {
        std::cerr << "Error opening input file commands.txt." << std::endl;
        return 1;
    }

    std::cout << "\n=== Processing commands from commands.txt ===" << std::endl;
    std::string line;
    while (std::getline(inputFile, line)) {
        line = trim(line);
        if (!line.empty()) {
            // Split line by semicolons to handle multiple commands per line
            std::vector<std::string> commands = split(line, ';');
            for (const auto& command : commands) {
                std::string trimmedCommand = trim(command);
                if (!trimmedCommand.empty()) {
                    std::cout << "\nExecuting: " << trimmedCommand << std::endl;
                    executeCommand(trimmedCommand, tables);

                    // Show current database state after each command
                    std::cout << "\n=== Current Database State ===" << std::endl;
                    if (tables.empty()) {
                        std::cout << "No tables in database." << std::endl;
                    } else {
                        for (const auto& table : tables) {
                            table.select();
                            std::cout << std::endl;
                        }
                    }
                    std::cout << "=============================\n" << std::endl;
                }
            }
        }
    }
    inputFile.close();

    // Save all tables to CSV files at the end
    saveAllTablesToCSV(tables);

    std::cout << "\n=== Program completed ===" << std::endl;
    std::cout << "Total tables processed: " << tables.size() << std::endl;

    return 0;
}
