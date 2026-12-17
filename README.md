# Supplier Database

<div align="center">

  **A C++20 and PostgreSQL application for managing suppliers and procurement activities.**

  ![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square&logo=cplusplus&logoColor=white)
  ![PostgreSQL](https://img.shields.io/badge/PostgreSQL-database-4169E1?style=flat-square&logo=postgresql&logoColor=white)
  ![CMake](https://img.shields.io/badge/CMake-build-064F8C?style=flat-square&logo=cmake&logoColor=white)
  ![Status](https://img.shields.io/badge/status-in%20development-orange?style=flat-square)

</div>

---

## About

**Supplier Database** is a software project focused on organizing supplier information and supporting the procurement workflow.

The application is being developed in **C++20** with **PostgreSQL** as its database management system. The project is structured around a separation of responsibilities: data models, database access, business logic, and the user interface.

The initial scope follows the approved parts of the practical-training project. Additional features and database entities will be incorporated after the requirements have been reviewed and confirmed.

> **Project status:** Development has not yet reached a feature-complete release. The functionality described below represents the planned scope, not a claim that every feature is already implemented.

## Planned functionality

- Supplier registration, search, and profile management
- Contact-person records
- Product catalogue and supplier product offers
- Supplier ratings
- Procurement requests and request items
- Contracts and purchase orders
- Delivery tracking and goods receipt
- Role-based access for procurement specialists, suppliers, and administrators
- Validation of user input and database relationships
- Audit log for important user actions

The exact feature set and data model may evolve as the project requirements are reviewed.

## Technology stack

| Technology | Purpose |
| --- | --- |
| C++20 | Application logic |
| PostgreSQL | Relational database |
| libpqxx | C++ interface to PostgreSQL |
| CMake | Build configuration |
| CTest | Automated testing |

## Architecture

The codebase is intended to keep the main application responsibilities separate:

- **Models** — representations of domain entities.
- **Repositories** — database queries and persistence.
- **Services** — business rules and validation.
- **Database** — connection management and transactions.
- **UI** — user interaction and presentation.

This structure should make the application easier to test, maintain, and extend.

## Planned repository structure

```text
supplier-database/
├── CMakeLists.txt
├── CMakePresets.json
├── README.md
├── .gitignore
├── docs/
│   ├── architecture.md
│   └── database-schema.md
├── database/
│   ├── migrations/
│   ├── seeds/
│   └── schema.sql
├── include/
│   └── supplier_db/
│       ├── database/
│       ├── models/
│       ├── repositories/
│       ├── services/
│       └── ui/
├── src/
│   ├── main.cpp
│   ├── database/
│   ├── repositories/
│   ├── services/
│   └── ui/
└── tests/
```

The directory tree describes the intended layout and will be introduced incrementally as development progresses.

## Development

The project is currently being set up. Build and database instructions will be added after the initial CMake configuration, application entry point, and PostgreSQL schema are in place.

Planned development workflow:

1. Establish the project structure and build configuration.
2. Design and create the PostgreSQL schema.
3. Implement database connectivity using libpqxx.
4. Add domain models, repositories, and services.
5. Implement the user interface and application workflows.
6. Add automated tests and document the setup process.

## Requirements

The planned development environment includes:

- A C++20-compatible compiler
- CMake
- PostgreSQL
- libpqxx
- Git

Exact versions and installation commands will be documented once the initial build is verified.

## Author

**Tihomir911** — project author and developer.

## License

No license has been selected yet. Until a license is added, all rights are reserved by the author.
