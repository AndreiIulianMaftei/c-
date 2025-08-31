#include <catch2/catch_test_macros.hpp>
#include "../Table.h"
#include "../Command.h"
#include <sstream>

TEST_CASE("Table Creation", "[table][create]") {
    SECTION("Create table with int and string columns") {
        Table table("employees", "id", "int", "name", "string");
        REQUIRE(table.getName() == "employees");
        REQUIRE(table.getColumn1Name() == "id");
        REQUIRE(table.getColumn2Name() == "name");
        REQUIRE(table.getRowCount() == 0);
    }

    SECTION("Create table with two string columns") {
        Table table("products", "name", "string", "category", "string");
        REQUIRE(table.getName() == "products");
        REQUIRE(table.getColumn1Name() == "name");
        REQUIRE(table.getColumn2Name() == "category");
        REQUIRE(table.getRowCount() == 0);
    }

    SECTION("Create table with two int columns") {
        Table table("coordinates", "x", "int", "y", "int");
        REQUIRE(table.getName() == "coordinates");
        REQUIRE(table.getColumn1Name() == "x");
        REQUIRE(table.getColumn2Name() == "y");
        REQUIRE(table.getRowCount() == 0);
    }
}

TEST_CASE("Table INSERT operations", "[table][insert]") {
    SECTION("Insert valid data into mixed-type table") {
        Table table("employees", "id", "int", "name", "string");

        REQUIRE_NOTHROW(table.insert(1, std::string("Alice")));
        REQUIRE_NOTHROW(table.insert(2, std::string("Bob")));
        REQUIRE_NOTHROW(table.insert(3, std::string("Charlie")));

        REQUIRE(table.getRowCount() == 3);
    }

    SECTION("Insert data into string-only table") {
        Table table("products", "name", "string", "category", "string");

        REQUIRE_NOTHROW(table.insert(std::string("Laptop"), std::string("Electronics")));
        REQUIRE_NOTHROW(table.insert(std::string("Book"), std::string("Education")));

        REQUIRE(table.getRowCount() == 2);
    }

    SECTION("Insert data into int-only table") {
        Table table("coordinates", "x", "int", "y", "int");

        REQUIRE_NOTHROW(table.insert(10, 20));
        REQUIRE_NOTHROW(table.insert(-5, 15));
        REQUIRE_NOTHROW(table.insert(0, 0));

        REQUIRE(table.getRowCount() == 3);
    }

    SECTION("Insert invalid data types - graceful handling") {
        Table table("employees", "id", "int", "name", "string");

        // NOTE: These used to throw exceptions, but now are handled gracefully
        // The insert is skipped and an error message is printed
        size_t initial_count = table.getRowCount();

        // Try to insert invalid integer - should be skipped gracefully
        table.insert(std::string("not_a_number"), std::string("Alice"));
        REQUIRE(table.getRowCount() == initial_count); // No rows added

        // Try to insert wrong type for second column - should throw since it's not convertible
        REQUIRE_THROWS(table.insert(1, 123)); // second column should be string
    }
}

TEST_CASE("Table SELECT operations", "[table][select]") {
    Table table("employees", "id", "int", "name", "string");
    table.insert(1, std::string("Alice"));
    table.insert(2, std::string("Bob"));
    table.insert(3, std::string("Charlie"));

    SECTION("Select all rows") {
        // Capture output to verify select works
        std::ostringstream output;
        std::streambuf* orig = std::cout.rdbuf();
        std::cout.rdbuf(output.rdbuf());

        table.select();

        std::cout.rdbuf(orig);
        std::string result = output.str();

        REQUIRE(result.find("Alice") != std::string::npos);
        REQUIRE(result.find("Bob") != std::string::npos);
        REQUIRE(result.find("Charlie") != std::string::npos);
    }

    SECTION("Select with WHERE clause on int column") {
        std::ostringstream output;
        std::streambuf* orig = std::cout.rdbuf();
        std::cout.rdbuf(output.rdbuf());

        table.selectWhere("id", 2);

        std::cout.rdbuf(orig);
        std::string result = output.str();

        REQUIRE(result.find("Bob") != std::string::npos);
        REQUIRE(result.find("Alice") == std::string::npos);
        REQUIRE(result.find("Charlie") == std::string::npos);
    }

    SECTION("Select with WHERE clause on string column") {
        std::ostringstream output;
        std::streambuf* orig = std::cout.rdbuf();
        std::cout.rdbuf(output.rdbuf());

        table.selectWhere("name", std::string("Alice"));

        std::cout.rdbuf(orig);
        std::string result = output.str();

        REQUIRE(result.find("Alice") != std::string::npos);
        REQUIRE(result.find("Bob") == std::string::npos);
        REQUIRE(result.find("Charlie") == std::string::npos);
    }
}

TEST_CASE("Table UPDATE operations", "[table][update]") {
    Table table("employees", "id", "int", "name", "string");
    table.insert(1, std::string("Alice"));
    table.insert(2, std::string("Bob"));
    table.insert(3, std::string("Charlie"));

    SECTION("Update valid row") {
        REQUIRE_NOTHROW(table.update(1, 2, std::string("Robert")));

        // Verify the update worked
        std::ostringstream output;
        std::streambuf* orig = std::cout.rdbuf();
        std::cout.rdbuf(output.rdbuf());

        table.selectWhere("name", std::string("Robert"));

        std::cout.rdbuf(orig);
        std::string result = output.str();

        REQUIRE(result.find("Robert") != std::string::npos);
        REQUIRE(result.find("Bob") == std::string::npos);
    }

    SECTION("Update with invalid types should throw") {
        REQUIRE_THROWS(table.update(0, std::string("invalid"), std::string("Alice")));
    }

    SECTION("Update non-existent row should throw") {
        REQUIRE_THROWS(table.update(999, 999, std::string("Invalid")));
    }
}

TEST_CASE("Table DELETE operations", "[table][delete]") {
    Table table("employees", "id", "int", "name", "string");
    table.insert(1, std::string("Alice"));
    table.insert(2, std::string("Bob"));
    table.insert(3, std::string("Charlie"));

    SECTION("Delete valid row") {
        size_t initial_count = table.getRowCount();
        REQUIRE_NOTHROW(table.deleteRow(1));
        REQUIRE(table.getRowCount() == initial_count - 1);
    }

    SECTION("Delete non-existent row should throw") {
        REQUIRE_THROWS(table.deleteRow(999));
    }

    SECTION("Clear all rows") {
        table.clear();
        REQUIRE(table.getRowCount() == 0);
    }
}

TEST_CASE("Table nextWhere operations", "[table][nextwhere]") {
    Table table("numbers", "value", "int", "description", "string");
    table.insert(1, std::string("one"));
    table.insert(3, std::string("three"));
    table.insert(5, std::string("five"));
    table.insert(3, std::string("three_again"));
    table.insert(7, std::string("seven"));

    SECTION("Equal comparison") {
        int result = table.nextWhere("value", 3, 1); // equal
        REQUIRE(result >= 0);
    }

    SECTION("Not equal comparison") {
        int result = table.nextWhere("value", 3, 2); // not equal
        REQUIRE(result >= 0);
    }

    SECTION("Greater or equal comparison") {
        int result = table.nextWhere("value", 3, 3); // greater or equal
        REQUIRE(result >= 0);
    }

    SECTION("Less or equal comparison") {
        int result = table.nextWhere("value", 5, 4); // less or equal
        REQUIRE(result >= 0);
    }

    SECTION("Strictly greater comparison") {
        int result = table.nextWhere("value", 3, 5); // strictly greater
        REQUIRE(result >= 0);
    }

    SECTION("Strictly less comparison") {
        int result = table.nextWhere("value", 5, 6); // strictly less
        REQUIRE(result >= 0);
    }
}
