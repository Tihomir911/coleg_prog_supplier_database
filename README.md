# Supplier Database

<div align="center">

  **A C++20 console application for supplier accounting and procurement data management.**

  ![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square&logo=cplusplus&logoColor=white)
  ![PostgreSQL](https://img.shields.io/badge/PostgreSQL-14%2B-4169E1?style=flat-square&logo=postgresql&logoColor=white)
  ![CMake](https://img.shields.io/badge/CMake-build-064F8C?style=flat-square&logo=cmake&logoColor=white)
  ![Status](https://img.shields.io/badge/status-in%20development-orange?style=flat-square)

</div>

---

## Project scope

The project implements the educational prototype described in the practice report “Supplier Database for Procurement Activities”.

The current application scope is intentionally limited to the operations specified for the first console prototype:

- Connect to PostgreSQL.
- Display all suppliers.
- Search suppliers by name, tax ID (INN), or email.
- Register a supplier.
- Change a supplier status (active, blocked, archived).
- Add a supplier rating from 1 to 5 with an optional comment.
- Display supplier totals grouped by status.

The SQL data model contains ten related tables for suppliers, contacts, product categories, products, supplier offers, contracts, purchase requests, request items, deliveries, and supplier ratings. In accordance with the report, the first console version exposes supplier and summary operations; the other entities are represented in the database model but do not yet have separate menu workflows.

Role-based authentication and separate interfaces for procurement specialists, suppliers, and administrators belong to the target model and are not implemented in this prototype.

### Typical application workflow

1. Prepare PostgreSQL and create the application database and role.
2. Apply the SQL schema from `database/schema.sql`.
3. Configure the connection string through `SUPPLIER_DB_CONN`.
4. Build and launch the console application.
5. Use the menu to view, search, register, and update supplier records.

The repository is an educational prototype. Use a separate test database for experiments and do not load fictional demonstration records into a production database.

## Technology stack

| Technology | Purpose |
| --- | --- |
| C++20 | Application and business logic |
| PostgreSQL 14+ | Relational database |
| libpqxx | C++ interface to PostgreSQL |
| CMake 3.20+ | Build configuration |
| pkg-config | Discover libpqxx compiler and linker flags |

## Architecture

The application separates responsibilities into layers:

- **Models** — supplier data structures and status values.
- **Database** — PostgreSQL connection management.
- **Repositories** — SQL queries and persistence.
- **Services** — input validation and business rules.
- **UI** — console menu, muted format hints, and repeated input validation.
- **Application** — creates and connects the layers.

Database writes use transactions. User values are passed as query parameters rather than concatenated into SQL statements. The console validates INN checksums and email syntax, normalizes Russian phone numbers to `+7 XXX XXX-XX-XX`, and repeats invalid required input prompts. Muted format hints are displayed before formatted fields.

## Database model

The schema is stored in [database/schema.sql](database/schema.sql) and creates ten related tables:

| Table | Purpose |
| --- | --- |
| `suppliers` | Supplier details and current status |
| `contact_persons` | Contact people associated with suppliers |
| `product_categories` | Product category directory |
| `products` | Product names, units, and category references |
| `supplier_products` | Supplier offers, prices, currencies, and lead times |
| `contracts` | Contract details, amounts, statuses, and validity periods |
| `purchase_requests` | Purchase request headers and initiators |
| `purchase_items` | Products, quantities, and expected prices in requests |
| `deliveries` | Delivery dates, status, and related contract or request |
| `supplier_ratings` | Supplier scores, comments, and rating timestamps |

The main relationships connect suppliers with their contacts, offers, contracts, and ratings. Products are linked to categories and supplier offers, while purchase requests contain individual purchase items. Deliveries can reference a contract and a purchase request. These relationships are implemented with foreign keys in the SQL schema.

### Data integrity

The database uses identity columns for generated primary keys and foreign keys to maintain references between related records. Unique constraints prevent duplicate supplier INNs, category names, request numbers, and contract numbers within the same supplier. Check constraints validate supplier and contract statuses, non-empty required names, rating scores from 1 to 5, non-negative prices, positive purchase quantities, and the order of contract dates.

Indexes are defined for fields used by common lookups and relationship navigation, including supplier names and statuses, contract supplier IDs, request statuses, rating supplier IDs, product categories, and delivery references. These database-level rules complement application validation and help keep stored data consistent.

### Demonstration data

The schema inserts three fictional supplier records and one sample rating for local demonstration. The email addresses use the reserved `example.com` domain and the records are not real organizations. Review and remove these rows before using the database for any non-demonstration purpose. Reapplying the schema does not recreate the tables when they already exist; the demonstration inserts are guarded against adding the same sample records repeatedly.

## Build requirements

The project requires:

- C++20-compatible compiler.
- CMake 3.21 or newer (the supplied presets use schema version 3).
- PostgreSQL 14 or newer.
- libpqxx development package.
- pkg-config and a working PostgreSQL client installation.

On Pop!_OS / Ubuntu, install the required packages:

```bash
sudo apt update
sudo apt install build-essential cmake pkg-config libpqxx-dev libpq-dev postgresql
```

Configure and build the Debug preset:

```bash
cmake --preset debug
cmake --build --preset debug
```

The executable is created at `build/debug/supplier_database`. A Release build can be configured with `cmake --preset release` and built with `cmake --build --preset release`.

## Database setup

Create a database role and database:

```bash
sudo -u postgres psql
```

Inside PostgreSQL:

```sql
CREATE ROLE supplier_app LOGIN;
\password supplier_app
CREATE DATABASE supplier_db OWNER supplier_app;
\q
```

For password authentication, store the password in PostgreSQL's password file instead of putting it into the repository or shell command history. Create `~/.pgpass` with this line:

```text
127.0.0.1:5432:supplier_db:supplier_app:YOUR_PASSWORD
```

Then restrict access:

```bash
chmod 600 ~/.pgpass
```

Create the tables and demonstration records:

```bash
psql "host=127.0.0.1 port=5432 dbname=supplier_db user=supplier_app" -f database/schema.sql
```

## Run

The application reads the PostgreSQL connection string from `SUPPLIER_DB_CONN`. If it is not set, it uses the local development connection:

```text
host=127.0.0.1 port=5432 dbname=supplier_db user=supplier_app
```

Set the variable and launch the application:

```bash
export SUPPLIER_DB_CONN="host=127.0.0.1 port=5432 dbname=supplier_db user=supplier_app"
./build/debug/supplier_database
```

When password authentication is configured, libpq can read the password from `~/.pgpass`. Keep credentials out of source files and version control.

In the interactive menu, choose **7 — Показать Nya Express** to open the optional terminal animation. Enter **0** and press Enter to return to the supplier menu; the regular supplier operations remain unchanged.

## Repository layout

```text
.
├── CMakeLists.txt
├── CMakePresets.json
├── README.md
├── database/
│   └── schema.sql
├── include/supplier_db/
│   ├── app/
│   ├── config/
│   ├── database/
│   ├── models/
│   ├── repositories/
│   ├── services/
│   └── ui/
├── src/
│   ├── app/
│   ├── config/
│   ├── database/
│   ├── models/
│   ├── repositories/
│   ├── services/
│   └── ui/
└── tests/
    ├── input_validation_test.cpp
    ├── supplier_model_test.cpp
    └── TEST_PLAN.md
```

## Testing

The project includes automated tests for supplier model behavior and console input validation. The manual functional test matrix is maintained in [tests/TEST_PLAN.md](tests/TEST_PLAN.md).

Run the automated checks with:

```bash
cmake --preset debug
cmake --build --preset debug
ctest --preset debug --output-on-failure
```

The test plan also contains database-backed manual checks. Perform those checks against a dedicated local test database, record the actual result separately from the expected result, and avoid using production data. The presence of a test case in the plan does not mean that the check has already been executed.

## Project status

The PostgreSQL backend and supplier console workflows are implemented. The console uses a dark-terminal-friendly presentation with green accents and retains the numbered supplier operations described by the practice report. An optional Nya Express animation is available separately through menu option 7. Automated model and input-validation tests are included; the complete manual verification matrix must be filled in after the corresponding checks are performed.

## Author

**Tihomir911** — project author and developer.

## License

No license has been selected yet. All rights are reserved by the author.
