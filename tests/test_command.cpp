#include <catch2/catch_test_macros.hpp>
#include "../Command.h"
#include "../Table.h"
#include <vector>
#include <sstream>

TEST_CASE("SQL CREATE TABLE parsing and execution", "[command][create]") {
    std::vector<Table> tables;

    SECTION("Valid CREATE TABLE statement") {
        std::string command = "CREATE TABLE employees (id int, name string)";

        // Capture output to verify command execution
        std::ostringstream output;
        std::streambuf* orig = std::cout.rdbuf();
        std::cout.rdbuf(output.rdbuf());

        REQUIRE_NOTHROW(executeCommand(command, tables));

        std::cout.rdbuf(orig);

        REQUIRE(tables.size() == 1);
        REQUIRE(tables[0].getName() == "employees");
        REQUIRE(tables[0].getColumn1Name() == "id");
        REQUIRE(tables[0].getColumn2Name() == "name");
    }

    SECTION("CREATE TABLE with different column types") {
        std::string command = "CREATE TABLE products (name string, price int)";

        REQUIRE_NOTHROW(executeCommand(command, tables));

        REQUIRE(tables.size() == 1);
        REQUIRE(tables[0].getName() == "products");
        REQUIRE(tables[0].getColumn1Name() == "name");
        REQUIRE(tables[0].getColumn2Name() == "price");
    }

    SECTION("Invalid CREATE TABLE statements") {
        // Missing table name
        REQUIRE_THROWS(executeCommand("CREATE TABLE", tables));

        // Invalid syntax
        REQUIRE_THROWS(executeCommand("CREATE TABLE employees invalid", tables));

        // Missing column definitions
        REQUIRE_THROWS(executeCommand("CREATE TABLE employees ()", tables));

        // Invalid column type
        REQUIRE_THROWS(executeCommand("CREATE TABLE employees (id invalidtype, name string)", tables));
    }

    SECTION("Duplicate table creation should fail") {
        executeCommand("CREATE TABLE employees (id int, name string)", tables);

        // Creating same table again should throw
        REQUIRE_THROWS(executeCommand("CREATE TABLE employees (id int, name string)", tables));
    }
}

TEST_CASE("SQL INSERT parsing and execution", "[command][insert]") {
    std::vector<Table> tables;
    executeCommand("CREATE TABLE employees (id int, name string)", tables);

    SECTION("Valid INSERT statements") {
        REQUIRE_NOTHROW(executeCommand("INSERT INTO employees VALUES (1, 'Alice')", tables));
        REQUIRE_NOTHROW(executeCommand("INSERT INTO employees VALUES (2, 'Bob')", tables));

        REQUIRE(tables[0].getRowCount() == 2);
    }

    SECTION("INSERT with different data types") {
        executeCommand("CREATE TABLE products (name string, price int)", tables);

        REQUIRE_NOTHROW(executeCommand("INSERT INTO products VALUES ('Laptop', 1000)", tables));
        REQUIRE_NOTHROW(executeCommand("INSERT INTO products VALUES ('Mouse', 25)", tables));

        REQUIRE(tables[1].getRowCount() == 2);
    }

    SECTION("Invalid INSERT statements") {
        // Wrong table name
        REQUIRE_THROWS(executeCommand("INSERT INTO nonexistent VALUES (1, 'Alice')", tables));

        // NOTE: Type mismatches are now handled gracefully, so these don't throw exceptions
        // The insert is simply skipped with an error message

        // Missing values
        REQUIRE_THROWS(executeCommand("INSERT INTO employees VALUES (1)", tables));
        REQUIRE_THROWS(executeCommand("INSERT INTO employees VALUES", tables));

        // Invalid syntax
        REQUIRE_THROWS(executeCommand("INSERT employees VALUES (1, 'Alice')", tables));
    }
}

TEST_CASE("SQL SELECT parsing and execution", "[command][select]") {
    std::vector<Table> tables;
    executeCommand("CREATE TABLE employees (id int, name string)", tables);
    executeCommand("INSERT INTO employees VALUES (1, 'Alice')", tables);
    executeCommand("INSERT INTO employees VALUES (2, 'Bob')", tables);
    executeCommand("INSERT INTO employees VALUES (3, 'Charlie')", tables);

    SECTION("SELECT all rows") {
        std::ostringstream output;
        std::streambuf* orig = std::cout.rdbuf();
        std::cout.rdbuf(output.rdbuf());

        REQUIRE_NOTHROW(executeCommand("SELECT * FROM employees", tables));

        std::cout.rdbuf(orig);
        std::string result = output.str();

        REQUIRE(result.find("Alice") != std::string::npos);
        REQUIRE(result.find("Bob") != std::string::npos);
        REQUIRE(result.find("Charlie") != std::string::npos);
    }

    SECTION("SELECT with WHERE clause") {
        std::ostringstream output;
        std::streambuf* orig = std::cout.rdbuf();
        std::cout.rdbuf(output.rdbuf());

        REQUIRE_NOTHROW(executeCommand("SELECT * FROM employees WHERE id = 2", tables));

        std::cout.rdbuf(orig);
        std::string result = output.str();

        REQUIRE(result.find("Bob") != std::string::npos);
        REQUIRE(result.find("Alice") == std::string::npos);
        REQUIRE(result.find("Charlie") == std::string::npos);
    }

    SECTION("SELECT with string WHERE clause") {
        std::ostringstream output;
        std::streambuf* orig = std::cout.rdbuf();
        std::cout.rdbuf(output.rdbuf());

        REQUIRE_NOTHROW(executeCommand("SELECT * FROM employees WHERE name = 'Alice'", tables));

        std::cout.rdbuf(orig);
        std::string result = output.str();

        REQUIRE(result.find("Alice") != std::string::npos);
        REQUIRE(result.find("Bob") == std::string::npos);
        REQUIRE(result.find("Charlie") == std::string::npos);
    }

    SECTION("Invalid SELECT statements") {
        // Wrong table name
        REQUIRE_THROWS(executeCommand("SELECT * FROM nonexistent", tables));

        // NOTE: Invalid WHERE clauses are now handled gracefully
        // They just return no results instead of throwing exceptions

        // Missing FROM
        REQUIRE_THROWS(executeCommand("SELECT * employees", tables));

        // Invalid syntax
        REQUIRE_THROWS(executeCommand("SELECT", tables));
    }
}

TEST_CASE("SQL UPDATE parsing and execution", "[command][update]") {
    std::vector<Table> tables;
    executeCommand("CREATE TABLE employees (id int, name string)", tables);
    executeCommand("INSERT INTO employees VALUES (1, 'Alice')", tables);
    executeCommand("INSERT INTO employees VALUES (2, 'Bob')", tables);
    executeCommand("INSERT INTO employees VALUES (3, 'Charlie')", tables);

    SECTION("Valid UPDATE statements") {
        REQUIRE_NOTHROW(executeCommand("UPDATE employees SET name = 'Robert' WHERE id = 2", tables));

        // Verify the update worked
        std::ostringstream output;
        std::streambuf* orig = std::cout.rdbuf();
        std::cout.rdbuf(output.rdbuf());

        executeCommand("SELECT * FROM employees WHERE name = 'Robert'", tables);

        std::cout.rdbuf(orig);
        std::string result = output.str();

        REQUIRE(result.find("Robert") != std::string::npos);
        REQUIRE(result.find("Bob") == std::string::npos);
    }

    SECTION("UPDATE with different data types") {
        executeCommand("CREATE TABLE products (name string, price int)", tables);
        executeCommand("INSERT INTO products VALUES ('Laptop', 1000)", tables);

        REQUIRE_NOTHROW(executeCommand("UPDATE products SET price = 1200 WHERE name = 'Laptop'", tables));
    }

    SECTION("Invalid UPDATE statements") {
        // Wrong table name
        REQUIRE_THROWS(executeCommand("UPDATE nonexistent SET name = 'Test' WHERE id = 1", tables));

        // Invalid column name
        REQUIRE_THROWS(executeCommand("UPDATE employees SET invalidcolumn = 'Test' WHERE id = 1", tables));

        // Missing WHERE clause
        REQUIRE_THROWS(executeCommand("UPDATE employees SET name = 'Test'", tables));

        // Invalid syntax
        REQUIRE_THROWS(executeCommand("UPDATE employees name = 'Test' WHERE id = 1", tables));
    }
}

TEST_CASE("SQL DELETE parsing and execution", "[command][delete]") {
    std::vector<Table> tables;
    executeCommand("CREATE TABLE employees (id int, name string)", tables);
    executeCommand("INSERT INTO employees VALUES (1, 'Alice')", tables);
    executeCommand("INSERT INTO employees VALUES (2, 'Bob')", tables);
    executeCommand("INSERT INTO employees VALUES (3, 'Charlie')", tables);

    SECTION("Valid DELETE statements") {
        size_t initial_count = tables[0].getRowCount();

        REQUIRE_NOTHROW(executeCommand("DELETE FROM employees WHERE id = 2", tables));

        REQUIRE(tables[0].getRowCount() < initial_count);

        // Verify Bob is gone
        std::ostringstream output;
        std::streambuf* orig = std::cout.rdbuf();
        std::cout.rdbuf(output.rdbuf());

        executeCommand("SELECT * FROM employees", tables);

        std::cout.rdbuf(orig);
        std::string result = output.str();

        REQUIRE(result.find("Bob") == std::string::npos);
        REQUIRE(result.find("Alice") != std::string::npos);
        REQUIRE(result.find("Charlie") != std::string::npos);
    }

    SECTION("DELETE with string WHERE clause") {
        size_t initial_count = tables[0].getRowCount();

        REQUIRE_NOTHROW(executeCommand("DELETE FROM employees WHERE name = 'Alice'", tables));

        REQUIRE(tables[0].getRowCount() < initial_count);
    }

    SECTION("Invalid DELETE statements") {
        // Wrong table name
        REQUIRE_THROWS(executeCommand("DELETE FROM nonexistent WHERE id = 1", tables));

        // Missing WHERE clause
        REQUIRE_THROWS(executeCommand("DELETE FROM employees", tables));

        // Invalid syntax
        REQUIRE_THROWS(executeCommand("DELETE employees WHERE id = 1", tables));
    }
}

TEST_CASE("Command error handling and suggestions", "[command][error-handling]") {
    std::vector<Table> tables;

    SECTION("Invalid command should suggest closest valid command") {
        // Test typos in commands
        REQUIRE_THROWS(executeCommand("CREAT TABLE test (id int, name string)", tables));
        REQUIRE_THROWS(executeCommand("INSRT INTO test VALUES (1, 'test')", tables));
        REQUIRE_THROWS(executeCommand("SELCT * FROM test", tables));
        REQUIRE_THROWS(executeCommand("UPDAT test SET name = 'new' WHERE id = 1", tables));
        REQUIRE_THROWS(executeCommand("DELET FROM test WHERE id = 1", tables));
    }

    SECTION("Empty command should be handled gracefully") {
        REQUIRE_THROWS(executeCommand("", tables));
        REQUIRE_THROWS(executeCommand("   ", tables));
    }

    SECTION("Complex malformed commands") {
        REQUIRE_THROWS(executeCommand("CREATE TABLE employees (id int name string)", tables)); // missing comma
        REQUIRE_THROWS(executeCommand("INSERT INTO employees VALUES 1, 'Alice'", tables)); // missing parentheses
        REQUIRE_THROWS(executeCommand("SELECT * employees WHERE id = 1", tables)); // missing FROM
        REQUIRE_THROWS(executeCommand("UPDATE employees name = 'Test' WHERE id = 1", tables)); // missing SET
        REQUIRE_THROWS(executeCommand("DELETE employees WHERE id = 1", tables)); // missing FROM
    }
}

TEST_CASE("Command Type Recognition", "[command][type]") {
    std::vector<Table> tables;

    SECTION("CREATE TABLE command") {
        std::string command = "CREATE TABLE employees (id int, name string)";

        REQUIRE_NOTHROW(executeCommand(command, tables));
        REQUIRE(tables.size() == 1);
        REQUIRE(tables[0].getName() == "employees");
    }

    SECTION("INSERT command") {
        executeCommand("CREATE TABLE employees (id int, name string)", tables);

        REQUIRE_NOTHROW(executeCommand("INSERT INTO employees VALUES (1, 'Alice')", tables));
        REQUIRE(tables[0].getRowCount() == 1);
    }

    SECTION("SELECT command") {
        executeCommand("CREATE TABLE employees (id int, name string)", tables);
        executeCommand("INSERT INTO employees VALUES (1, 'Alice')", tables);

        std::ostringstream output;
        std::streambuf* orig = std::cout.rdbuf();
        std::cout.rdbuf(output.rdbuf());

        REQUIRE_NOTHROW(executeCommand("SELECT * FROM employees", tables));

        std::cout.rdbuf(orig);
        std::string result = output.str();

        REQUIRE(result.find("Alice") != std::string::npos);
    }

    SECTION("UPDATE command") {
        executeCommand("CREATE TABLE employees (id int, name string)", tables);
        executeCommand("INSERT INTO employees VALUES (1, 'Alice')", tables);

        REQUIRE_NOTHROW(executeCommand("UPDATE employees SET name = 'Bob' WHERE id = 1", tables));
        REQUIRE(tables[0].getRowCount() == 1);
    }

    SECTION("DELETE command") {
        executeCommand("CREATE TABLE employees (id int, name string)", tables);
        executeCommand("INSERT INTO employees VALUES (1, 'Alice')", tables);

        size_t initial_count = tables[0].getRowCount();
        REQUIRE_NOTHROW(executeCommand("DELETE FROM employees WHERE id = 1", tables));
        REQUIRE(tables[0].getRowCount() < initial_count);
    }
}
