# In-Memory SQL-Like Database (C++)

## Overview
This project implements a lightweight in-memory database engine with a simplified SQL-like interface. It parses and executes a subset of SQL commands to manage tables, insert/update/delete data, and perform filtered selection. The focus is on clean C++ design (RAII, type safety via `std::variant`, exceptions for error handling) and testability using Catch2.

## Implemented SQL Subset
Supported (current implementation):
- CREATE TABLE name (col1 type, col2 type);
  * Exactly two columns per table (design simplification).
  * Types supported: `int`, `string` (spec uses `int` / `str`; code uses `string`).
- INSERT INTO tableName VALUES (v1, v2), (v3, v4), ...;
  * Values may be unquoted integers or single/double-quoted strings.
  * Multiple row groups per statement.
- SELECT * FROM tableName;
- SELECT * FROM tableName WHERE column = value;
  * WHERE currently supports only single-column equality in SELECT.
- UPDATE tableName SET column = value WHERE column = value;
  * Updates first matching row only (can be extended to all matches).
- DELETE FROM tableName WHERE column <op> value;
  * Operators implemented: =, !=, <, >, <=, >= (numeric or lexicographic for strings).

Additional utility (non-SQL) demonstrated in code/tests:
- Programmatic iteration (`forEach`, predicate filtering templates).
- Row search with comparison variants (`nextWhere`).
- Export of populated tables to CSV on program termination.
- Optional batch loading of commands from `input/` folder C++ source-like files and from `input/commands.txt`.

## Not Yet Implemented / Differences from Specification
| Specification Item | Status / Deviation |
|--------------------|--------------------|
| Case-sensitive keywords (must be uppercase) | Current parser lowercases input → accepts mixed case. |
| Arbitrary number of columns | Restricted to 2 columns per table. |
| Column list in INSERT (e.g. INSERT INTO t (c1,c2) VALUES ...) | Parser assumes full column order only; ignores explicit column list. |
| SELECT specific columns / reordering | Only `SELECT *` implemented; no projection/reordering. |
| WHERE in SELECT with !=, <, >, <=, >=, AND/OR | Only `=` in SELECT; extended operators only in DELETE. No logical AND/OR or parentheses. |
| JOIN (Extension Option 1) | Not implemented. |
| Persistence (Extension Option 3) | Partial: CSV export only (no load from CSV into engine state). |
| Full statement splitter respecting quotes | Current splitting is naive (per line, semicolon split without quote awareness). |
| Multiple-row UPDATE / DELETE semantics | UPDATE stops at first match; DELETE scans all rows. |

## Architecture
Core components:
- Table (Table.h / Table.cpp)
  * Stores two parallel `std::vector<ColumnValue>` columns (`ColumnValue = std::variant<int, std::string>`).
  * Enforces column type constraints at insertion/update time.
  * Provides selection, conditional scanning (`nextWhere`), and templated utilities (`findRowsWithValue`, `selectWherePredicate`, `forEach`).
- Command Parsing (Command.h / Command.cpp)
  * Straightforward string parsing using trimming, case-normalization, and ad-hoc splitting.
  * Maps raw command strings to enum `CommandType` then dispatches specific parse/execute functions.
  * Error handling via exceptions (`std::runtime_error`, `std::invalid_argument`, `std::out_of_range`).
- Main Driver (main.cpp)
  * Optional bootstrap from `input/` folder.
  * Reads `input/commands.txt`, executes statements sequentially, printing intermediate database state.
  * Exports non-empty tables to CSV at exit.
- Tests (tests/*.cpp with Catch2)
  * Cover creation, insertion, selection, updating, deletion, comparison variants, and error scenarios.

## Error Handling Strategy
- Invalid syntax or semantic issues throw exceptions surfaced to caller.
- Type mismatch on insert: integer coercion attempted if target is `int` and source is string numeric; otherwise insert is skipped with an error message (mixed approach—future work: unify by consistently throwing or consistently reporting). 
- Out-of-range row operations throw `std::out_of_range`.

## Building
Prerequisites:
- CMake (≥ 3.16 recommended)
- A C++17 capable compiler (MSVC, Clang, or GCC)

Steps (example):
```
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Debug
cmake --build .
```
Executables:
- `untitled` (main interactive/batch runner)
- `tests` (unit tests)

## Running
Place commands in `input/commands.txt`, e.g.:
```
CREATE TABLE employees (id int, name string);
INSERT INTO employees VALUES (1, "Alice"), (2, "Bob");
SELECT * FROM employees;
UPDATE employees SET name = "Robert" WHERE id = 2;
DELETE FROM employees WHERE id >= 2;
SELECT * FROM employees;
```
Run:
```
./untitled
```
Choose whether to bootstrap from C++ files (y/n) when prompted.
Result tables are exported to `<table>.csv` in working directory.

Run tests:
```
./tests
```

## CSV Export Format
- First row: column headers.
- String values are double-quoted; integers unquoted.
- One file per non-empty table upon program completion.

## Example Output (SELECT * FROM employees)
```
Table: employees
id              | name
--------------------------------
1               | Alice
2               | Bob
```

## Design Highlights
- Type Safety: `std::variant` & `std::holds_alternative` prevent unsafe casts.
- Templates: Generic query helpers avoid code duplication for both column types.
- Separation of Concerns: Parsing logic isolated from storage engine.
- Minimal Dependencies: Only Catch2 for tests.

## Testing
Tests cover:
- Table creation across type combinations.
- Valid and invalid inserts (including graceful failures).
- Selection (full and conditional).
- Update logic & error cases.
- Delete operations with varied comparison operators.
- Comparison scanning via `nextWhere`.
- Clearing and schema introspection.
Each category includes both nominal and negative paths to validate error robustness.

## Extension Opportunities
1. Full SQL-like tokenizer aware of quoted strings & escaped characters.
2. Support arbitrary column counts using a vector of variants plus a schema descriptor.
3. Implement projection (SELECT colA, colB) and expression filtering with AND/OR precedence.
4. JOIN support (INNER JOIN as per assignment extension option).
5. Persistent binary storage & reload at startup.
6. Enhanced UPDATE to affect all qualifying rows; RETURNING semantics.
7. Indexing for faster WHERE lookups (e.g., hash map for equality, balanced tree for ranges).
8. Unified error policy (all semantic errors via exceptions; no silent skips).
9. Benchmark & profiling instrumentation.
10. Add sanitizers and static analysis (ASan, UBSan, clang-tidy) to CI.

## Limitations Summary
- Two-column restriction
- Limited SELECT WHERE support
- Naive parser (whitespace & quoting edge cases may fail)
- Mixed error handling style for inserts

## Contributing
Fork, create a feature branch, add tests for new behavior, ensure all existing tests pass.

## License
Educational / project assignment context. Add a license file if distributing.

## Acknowledgments
- Catch2 for unit testing framework.
- Project specification outlining simplified SQL engine requirements.

