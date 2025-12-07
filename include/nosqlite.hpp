/**
 * NoSQLite C++ Wrapper
 * 
 * A modern C++ wrapper around the NoSQLite C library providing
 * RAII, exceptions, and type safety.
 */

#ifndef NOSQLITE_HPP
#define NOSQLITE_HPP

#include "nosqlite.h"
#include <string>
#include <memory>
#include <stdexcept>
#include <vector>

namespace nosqlite {

/**
 * NoSQLite exception class
 */
class Exception : public std::runtime_error {
public:
    explicit Exception(const std::string& message)
        : std::runtime_error(message) {}
};

/**
 * RAII wrapper for C strings returned by the library
 */
class StringPtr {
    char* ptr_;
    
public:
    explicit StringPtr(char* ptr) : ptr_(ptr) {}
    
    ~StringPtr() {
        if (ptr_) {
            nosqlite_free_string(ptr_);
        }
    }
    
    // Delete copy
    StringPtr(const StringPtr&) = delete;
    StringPtr& operator=(const StringPtr&) = delete;
    
    // Allow move
    StringPtr(StringPtr&& other) noexcept : ptr_(other.ptr_) {
        other.ptr_ = nullptr;
    }
    
    StringPtr& operator=(StringPtr&& other) noexcept {
        if (this != &other) {
            if (ptr_) {
                nosqlite_free_string(ptr_);
            }
            ptr_ = other.ptr_;
            other.ptr_ = nullptr;
        }
        return *this;
    }
    
    const char* get() const { return ptr_; }
    operator bool() const { return ptr_ != nullptr; }
    std::string toString() const {
        return ptr_ ? std::string(ptr_) : std::string();
    }
};

/**
 * Database class - RAII wrapper for NoSQLiteDB
 */
class Database {
    NoSQLiteDB db_;
    std::string path_;
    
    // Private constructor
    Database(NoSQLiteDB db, const std::string& path)
        : db_(db), path_(path) {
        if (!db_) {
            StringPtr err(nosqlite_last_error());
            throw Exception("Failed to open database: " + err.toString());
        }
    }
    
public:
    /**
     * Create a new database
     */
    static Database create(const std::string& path) {
        NoSQLiteDB db = nosqlite_create(path.c_str());
        return Database(db, path);
    }
    
    /**
     * Open an existing database
     */
    static Database open(const std::string& path) {
        NoSQLiteDB db = nosqlite_open(path.c_str());
        return Database(db, path);
    }
    
    /**
     * Destructor - closes database
     */
    ~Database() {
        if (db_) {
            nosqlite_close(db_);
        }
    }
    
    // Delete copy constructor/assignment
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    
    // Allow move
    Database(Database&& other) noexcept
        : db_(other.db_), path_(std::move(other.path_)) {
        other.db_ = nullptr;
    }
    
    Database& operator=(Database&& other) noexcept {
        if (this != &other) {
            if (db_) {
                nosqlite_close(db_);
            }
            db_ = other.db_;
            path_ = std::move(other.path_);
            other.db_ = nullptr;
        }
        return *this;
    }
    
    /**
     * Check if database is open
     */
    bool isOpen() const { return db_ != nullptr; }
    
    /**
     * Get database path
     */
    const std::string& path() const { return path_; }
    
    /**
     * Insert a document
     */
    std::string insert(const std::string& collection, const std::string& jsonData) {
        if (!db_) throw Exception("Database is closed");
        
        StringPtr idPtr(nosqlite_insert(db_, collection.c_str(), jsonData.c_str()));
        if (!idPtr) {
            StringPtr err(nosqlite_last_error());
            throw Exception("Insert failed: " + err.toString());
        }
        return idPtr.toString();
    }
    
    /**
     * Find a document by ID
     */
    std::string findById(const std::string& collection, const std::string& id) {
        if (!db_) throw Exception("Database is closed");
        
        StringPtr docPtr(nosqlite_find_by_id(db_, collection.c_str(), id.c_str()));
        if (!docPtr) {
            StringPtr err(nosqlite_last_error());
            throw Exception("Find failed: " + err.toString());
        }
        return docPtr.toString();
    }
    
    /**
     * Update a document
     */
    std::string update(const std::string& collection, const std::string& id,
                      const std::string& jsonData) {
        if (!db_) throw Exception("Database is closed");
        
        StringPtr docPtr(nosqlite_update(db_, collection.c_str(), id.c_str(),
                                        jsonData.c_str()));
        if (!docPtr) {
            StringPtr err(nosqlite_last_error());
            throw Exception("Update failed: " + err.toString());
        }
        return docPtr.toString();
    }
    
    /**
     * Delete a document (named remove to avoid keyword conflict)
     */
    void remove(const std::string& collection, const std::string& id) {
        if (!db_) throw Exception("Database is closed");
        
        int result = nosqlite_delete(db_, collection.c_str(), id.c_str());
        if (result == 0) {
            StringPtr err(nosqlite_last_error());
            throw Exception("Delete failed: " + err.toString());
        }
    }
    
    /**
     * Find all documents
     */
    std::string findAll(const std::string& collection, int limit = -1, int skip = 0) {
        if (!db_) throw Exception("Database is closed");
        
        StringPtr docsPtr(nosqlite_find_all(db_, collection.c_str(), limit, skip));
        if (!docsPtr) {
            StringPtr err(nosqlite_last_error());
            throw Exception("Find all failed: " + err.toString());
        }
        return docsPtr.toString();
    }
    
    /**
     * Count documents
     */
    int count(const std::string& collection) {
        if (!db_) throw Exception("Database is closed");
        return nosqlite_count(db_, collection.c_str());
    }
    
    /**
     * List collections
     */
    std::string listCollections() {
        if (!db_) throw Exception("Database is closed");
        
        StringPtr colsPtr(nosqlite_list_collections(db_));
        if (!colsPtr) {
            StringPtr err(nosqlite_last_error());
            throw Exception("List collections failed: " + err.toString());
        }
        return colsPtr.toString();
    }
    
    /**
     * Sync to disk
     */
    void sync() {
        if (!db_) throw Exception("Database is closed");
        
        int result = nosqlite_sync(db_);
        if (result == 0) {
            StringPtr err(nosqlite_last_error());
            throw Exception("Sync failed: " + err.toString());
        }
    }
    
    /**
     * Close the database explicitly
     */
    void close() {
        if (db_) {
            nosqlite_close(db_);
            db_ = nullptr;
        }
    }
};

} // namespace nosqlite

#endif // NOSQLITE_HPP
