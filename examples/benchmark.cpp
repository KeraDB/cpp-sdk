/**
 * KeraDB vs SQLite Benchmark
 * 
 * This benchmark compares the performance of KeraDB (document-oriented)
 * vs SQLite (relational) for common operations.
 */

#include <iostream>
#include <chrono>
#include <vector>
#include <string>
#include <iomanip>
#include <sstream>
#include <cstdio>
#include <random>

// KeraDB header
#include "../../../include/keradb.h"

// SQLite header
#include <sqlite3.h>

using Clock = std::chrono::high_resolution_clock;
using Duration = std::chrono::duration<double, std::milli>;

// Configuration
const int SMALL_DATASET = 100;
const int MEDIUM_DATASET = 1000;
const int LARGE_DATASET = 10000;

// Utility to generate random data
class DataGenerator {
    std::mt19937 gen;
    std::uniform_int_distribution<> age_dist{18, 80};
    std::uniform_int_distribution<> city_idx{0, 9};
    
    std::vector<std::string> cities = {
        "New York", "Los Angeles", "Chicago", "Houston", "Phoenix",
        "Philadelphia", "San Antonio", "San Diego", "Dallas", "Austin"
    };
    
    std::vector<std::string> names = {
        "Alice", "Bob", "Charlie", "Diana", "Edward",
        "Fiona", "George", "Hannah", "Isaac", "Julia"
    };
    
public:
    DataGenerator() : gen(42) {} // Fixed seed for reproducibility
    
    std::string generateUserJson(int id) {
        std::ostringstream json;
        json << R"({"id":)" << id
             << R"(,"name":")" << names[id % names.size()] << id << R"(")"
             << R"(,"age":)" << age_dist(gen)
             << R"(,"email":"user)" << id << R"(@example.com")"
             << R"(,"city":")" << cities[city_idx(gen)] << R"(")"
             << R"(,"score":)" << (id * 1.5)
             << "}";
        return json.str();
    }
};

// Benchmark result structure
struct BenchmarkResult {
    std::string operation;
    int count;
    double keradb_ms;
    double sqlite_ms;
    
    double speedup() const {
        return sqlite_ms / keradb_ms;
    }
};

// Print results table
void printResults(const std::vector<BenchmarkResult>& results) {
    std::cout << "\n" << std::string(80, '=') << "\n";
    std::cout << "BENCHMARK RESULTS\n";
    std::cout << std::string(80, '=') << "\n\n";
    
    std::cout << std::left << std::setw(30) << "Operation"
              << std::right << std::setw(10) << "Count"
              << std::setw(15) << "KeraDB (ms)"
              << std::setw(15) << "SQLite (ms)"
              << std::setw(12) << "Speedup" << "\n";
    std::cout << std::string(80, '-') << "\n";
    
    for (const auto& r : results) {
        std::cout << std::left << std::setw(30) << r.operation
                  << std::right << std::setw(10) << r.count
                  << std::setw(15) << std::fixed << std::setprecision(2) << r.keradb_ms
                  << std::setw(15) << std::fixed << std::setprecision(2) << r.sqlite_ms
                  << std::setw(11) << std::fixed << std::setprecision(2) << r.speedup() << "x"
                  << "\n";
    }
    std::cout << std::string(80, '=') << "\n";
}

// ================= KERADB BENCHMARKS =================

class KeraDBBenchmark {
    KeraDB db = nullptr;
    std::vector<std::string> inserted_ids;
    
public:
    KeraDBBenchmark(const std::string& path) {
        // Clean up old file
        std::remove(path.c_str());
        db = keradb_create(path.c_str());
        if (!db) {
            throw std::runtime_error("Failed to create KeraDB database");
        }
    }
    
    ~KeraDBBenchmark() {
        if (db) keradb_close(db);
    }
    
    double benchmarkInserts(DataGenerator& gen, int count) {
        inserted_ids.clear();
        auto start = Clock::now();
        
        for (int i = 0; i < count; i++) {
            std::string json = gen.generateUserJson(i);
            char* id = keradb_insert(db, "users", json.c_str());
            if (id) {
                inserted_ids.push_back(id);
                keradb_free_string(id);
            }
        }
        
        auto end = Clock::now();
        return Duration(end - start).count();
    }
    
    double benchmarkReadById(int count) {
        if (inserted_ids.empty()) return 0;
        
        auto start = Clock::now();
        
        for (int i = 0; i < count; i++) {
            const std::string& id = inserted_ids[i % inserted_ids.size()];
            char* doc = keradb_find_by_id(db, "users", id.c_str());
            if (doc) {
                keradb_free_string(doc);
            }
        }
        
        auto end = Clock::now();
        return Duration(end - start).count();
    }
    
    double benchmarkReadAll() {
        auto start = Clock::now();
        
        char* docs = keradb_find_all(db, "users", -1, 0);
        if (docs) {
            keradb_free_string(docs);
        }
        
        auto end = Clock::now();
        return Duration(end - start).count();
    }
    
    double benchmarkCount() {
        auto start = Clock::now();
        
        for (int i = 0; i < 100; i++) {
            keradb_count(db, "users");
        }
        
        auto end = Clock::now();
        return Duration(end - start).count();
    }
    
    double benchmarkUpdates(DataGenerator& gen, int count) {
        if (inserted_ids.empty()) return 0;
        
        auto start = Clock::now();
        
        for (int i = 0; i < count; i++) {
            const std::string& id = inserted_ids[i % inserted_ids.size()];
            std::string json = gen.generateUserJson(i + 10000);
            char* updated = keradb_update(db, "users", id.c_str(), json.c_str());
            if (updated) {
                keradb_free_string(updated);
            }
        }
        
        auto end = Clock::now();
        return Duration(end - start).count();
    }
    
    double benchmarkDeletes(int count) {
        auto start = Clock::now();
        
        int deleted = 0;
        while (deleted < count && !inserted_ids.empty()) {
            const std::string& id = inserted_ids.back();
            keradb_delete(db, "users", id.c_str());
            inserted_ids.pop_back();
            deleted++;
        }
        
        auto end = Clock::now();
        return Duration(end - start).count();
    }
    
    double benchmarkSync() {
        auto start = Clock::now();
        
        keradb_sync(db);
        
        auto end = Clock::now();
        return Duration(end - start).count();
    }
};

// ================= SQLITE BENCHMARKS =================

class SQLiteBenchmark {
    sqlite3* db = nullptr;
    std::vector<int> inserted_ids;
    
    void exec(const std::string& sql) {
        char* err = nullptr;
        int rc = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &err);
        if (rc != SQLITE_OK) {
            std::string error = err ? err : "Unknown error";
            sqlite3_free(err);
            throw std::runtime_error("SQLite error: " + error);
        }
    }
    
public:
    SQLiteBenchmark(const std::string& path) {
        // Clean up old file
        std::remove(path.c_str());
        
        int rc = sqlite3_open(path.c_str(), &db);
        if (rc != SQLITE_OK) {
            throw std::runtime_error("Failed to create SQLite database");
        }
        
        // Create table with equivalent structure
        exec(R"(
            CREATE TABLE users (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name TEXT,
                age INTEGER,
                email TEXT,
                city TEXT,
                score REAL
            )
        )");
        
        // Create index on id for fair comparison
        exec("CREATE INDEX idx_users_id ON users(id)");
    }
    
    ~SQLiteBenchmark() {
        if (db) sqlite3_close(db);
    }
    
    double benchmarkInserts(DataGenerator& gen, int count) {
        inserted_ids.clear();
        
        // Prepare statement
        sqlite3_stmt* stmt;
        const char* sql = "INSERT INTO users (name, age, email, city, score) VALUES (?, ?, ?, ?, ?)";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        
        auto start = Clock::now();
        
        exec("BEGIN TRANSACTION");
        
        std::mt19937 rng(42);
        std::uniform_int_distribution<> age_dist{18, 80};
        std::uniform_int_distribution<> city_idx{0, 9};
        
        std::vector<std::string> cities = {
            "New York", "Los Angeles", "Chicago", "Houston", "Phoenix",
            "Philadelphia", "San Antonio", "San Diego", "Dallas", "Austin"
        };
        std::vector<std::string> names = {
            "Alice", "Bob", "Charlie", "Diana", "Edward",
            "Fiona", "George", "Hannah", "Isaac", "Julia"
        };
        
        for (int i = 0; i < count; i++) {
            std::string name = names[i % names.size()] + std::to_string(i);
            int age = age_dist(rng);
            std::string email = "user" + std::to_string(i) + "@example.com";
            std::string city = cities[city_idx(rng)];
            double score = i * 1.5;
            
            sqlite3_reset(stmt);
            sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int(stmt, 2, age);
            sqlite3_bind_text(stmt, 3, email.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 4, city.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_double(stmt, 5, score);
            
            sqlite3_step(stmt);
            inserted_ids.push_back(static_cast<int>(sqlite3_last_insert_rowid(db)));
        }
        
        exec("COMMIT");
        
        auto end = Clock::now();
        sqlite3_finalize(stmt);
        
        return Duration(end - start).count();
    }
    
    double benchmarkReadById(int count) {
        if (inserted_ids.empty()) return 0;
        
        sqlite3_stmt* stmt;
        const char* sql = "SELECT * FROM users WHERE id = ?";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        
        auto start = Clock::now();
        
        for (int i = 0; i < count; i++) {
            int id = inserted_ids[i % inserted_ids.size()];
            sqlite3_reset(stmt);
            sqlite3_bind_int(stmt, 1, id);
            sqlite3_step(stmt);
        }
        
        auto end = Clock::now();
        sqlite3_finalize(stmt);
        
        return Duration(end - start).count();
    }
    
    double benchmarkReadAll() {
        sqlite3_stmt* stmt;
        const char* sql = "SELECT * FROM users";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        
        auto start = Clock::now();
        
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            // Read all columns
            sqlite3_column_int(stmt, 0);
            sqlite3_column_text(stmt, 1);
            sqlite3_column_int(stmt, 2);
            sqlite3_column_text(stmt, 3);
            sqlite3_column_text(stmt, 4);
            sqlite3_column_double(stmt, 5);
        }
        
        auto end = Clock::now();
        sqlite3_finalize(stmt);
        
        return Duration(end - start).count();
    }
    
    double benchmarkCount() {
        sqlite3_stmt* stmt;
        const char* sql = "SELECT COUNT(*) FROM users";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        
        auto start = Clock::now();
        
        for (int i = 0; i < 100; i++) {
            sqlite3_reset(stmt);
            sqlite3_step(stmt);
            sqlite3_column_int(stmt, 0);
        }
        
        auto end = Clock::now();
        sqlite3_finalize(stmt);
        
        return Duration(end - start).count();
    }
    
    double benchmarkUpdates(DataGenerator& gen, int count) {
        if (inserted_ids.empty()) return 0;
        
        sqlite3_stmt* stmt;
        const char* sql = "UPDATE users SET name=?, age=?, email=?, city=?, score=? WHERE id=?";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        
        auto start = Clock::now();
        
        exec("BEGIN TRANSACTION");
        
        std::mt19937 rng(42);
        std::uniform_int_distribution<> age_dist{18, 80};
        std::uniform_int_distribution<> city_idx{0, 9};
        
        std::vector<std::string> cities = {
            "New York", "Los Angeles", "Chicago", "Houston", "Phoenix",
            "Philadelphia", "San Antonio", "San Diego", "Dallas", "Austin"
        };
        std::vector<std::string> names = {
            "Alice", "Bob", "Charlie", "Diana", "Edward",
            "Fiona", "George", "Hannah", "Isaac", "Julia"
        };
        
        for (int i = 0; i < count; i++) {
            int id = inserted_ids[i % inserted_ids.size()];
            int j = i + 10000;
            std::string name = names[j % names.size()] + std::to_string(j);
            int age = age_dist(rng);
            std::string email = "user" + std::to_string(j) + "@example.com";
            std::string city = cities[city_idx(rng)];
            double score = j * 1.5;
            
            sqlite3_reset(stmt);
            sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int(stmt, 2, age);
            sqlite3_bind_text(stmt, 3, email.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 4, city.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_double(stmt, 5, score);
            sqlite3_bind_int(stmt, 6, id);
            
            sqlite3_step(stmt);
        }
        
        exec("COMMIT");
        
        auto end = Clock::now();
        sqlite3_finalize(stmt);
        
        return Duration(end - start).count();
    }
    
    double benchmarkDeletes(int count) {
        sqlite3_stmt* stmt;
        const char* sql = "DELETE FROM users WHERE id = ?";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        
        auto start = Clock::now();
        
        exec("BEGIN TRANSACTION");
        
        int deleted = 0;
        while (deleted < count && !inserted_ids.empty()) {
            int id = inserted_ids.back();
            sqlite3_reset(stmt);
            sqlite3_bind_int(stmt, 1, id);
            sqlite3_step(stmt);
            inserted_ids.pop_back();
            deleted++;
        }
        
        exec("COMMIT");
        
        auto end = Clock::now();
        sqlite3_finalize(stmt);
        
        return Duration(end - start).count();
    }
    
    double benchmarkSync() {
        // SQLite WAL checkpoint / sync
        auto start = Clock::now();
        
        exec("PRAGMA wal_checkpoint(FULL)");
        
        auto end = Clock::now();
        return Duration(end - start).count();
    }
};

// ================= MAIN =================

void runBenchmark(const std::string& name, int datasetSize) {
    std::cout << "\n" << std::string(60, '-') << "\n";
    std::cout << "Running " << name << " benchmark with " << datasetSize << " records\n";
    std::cout << std::string(60, '-') << "\n";
    
    std::vector<BenchmarkResult> results;
    DataGenerator gen;
    
    // Create benchmark instances
    KeraDBBenchmark keradb("benchmark_keradb.ndb");
    SQLiteBenchmark sqlite("benchmark_sqlite.db");
    
    // INSERT benchmark
    std::cout << "  Benchmarking INSERTs..." << std::flush;
    double keradb_insert = keradb.benchmarkInserts(gen, datasetSize);
    double sqlite_insert = sqlite.benchmarkInserts(gen, datasetSize);
    results.push_back({"INSERT", datasetSize, keradb_insert, sqlite_insert});
    std::cout << " done\n";
    
    // READ BY ID benchmark
    int readCount = std::min(datasetSize, 1000);
    std::cout << "  Benchmarking READ BY ID..." << std::flush;
    double keradb_read = keradb.benchmarkReadById(readCount);
    double sqlite_read = sqlite.benchmarkReadById(readCount);
    results.push_back({"READ BY ID", readCount, keradb_read, sqlite_read});
    std::cout << " done\n";
    
    // READ ALL benchmark
    std::cout << "  Benchmarking READ ALL..." << std::flush;
    double keradb_readall = keradb.benchmarkReadAll();
    double sqlite_readall = sqlite.benchmarkReadAll();
    results.push_back({"READ ALL", datasetSize, keradb_readall, sqlite_readall});
    std::cout << " done\n";
    
    // COUNT benchmark
    std::cout << "  Benchmarking COUNT (100x)..." << std::flush;
    double keradb_count = keradb.benchmarkCount();
    double sqlite_count = sqlite.benchmarkCount();
    results.push_back({"COUNT (100 iterations)", 100, keradb_count, sqlite_count});
    std::cout << " done\n";
    
    // UPDATE benchmark
    int updateCount = std::min(datasetSize, 500);
    std::cout << "  Benchmarking UPDATEs..." << std::flush;
    double keradb_update = keradb.benchmarkUpdates(gen, updateCount);
    double sqlite_update = sqlite.benchmarkUpdates(gen, updateCount);
    results.push_back({"UPDATE", updateCount, keradb_update, sqlite_update});
    std::cout << " done\n";
    
    // SYNC benchmark
    std::cout << "  Benchmarking SYNC..." << std::flush;
    double keradb_sync = keradb.benchmarkSync();
    double sqlite_sync = sqlite.benchmarkSync();
    results.push_back({"SYNC/CHECKPOINT", 1, keradb_sync, sqlite_sync});
    std::cout << " done\n";
    
    // DELETE benchmark
    int deleteCount = std::min(datasetSize / 2, 500);
    std::cout << "  Benchmarking DELETEs..." << std::flush;
    double keradb_delete = keradb.benchmarkDeletes(deleteCount);
    double sqlite_delete = sqlite.benchmarkDeletes(deleteCount);
    results.push_back({"DELETE", deleteCount, keradb_delete, sqlite_delete});
    std::cout << " done\n";
    
    // Print results
    printResults(results);
    
    // Clean up benchmark files
    std::remove("benchmark_keradb.ndb");
    std::remove("benchmark_sqlite.db");
    std::remove("benchmark_sqlite.db-wal");
    std::remove("benchmark_sqlite.db-shm");
}

int main(int argc, char* argv[]) {
    std::cout << R"(
╔════════════════════════════════════════════════════════════════╗
║           KeraDB vs SQLite Performance Benchmark               ║
║                                                                ║
║  Comparing document-oriented (KeraDB) vs relational (SQLite)   ║
╚════════════════════════════════════════════════════════════════╝
)" << std::endl;

    try {
        // Run benchmarks with different dataset sizes
        runBenchmark("Small Dataset", SMALL_DATASET);
        runBenchmark("Medium Dataset", MEDIUM_DATASET);
        runBenchmark("Large Dataset", LARGE_DATASET);
        
        std::cout << "\n✓ All benchmarks completed successfully!\n\n";
        
    } catch (const std::exception& e) {
        std::cerr << "\n✗ Benchmark failed: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
