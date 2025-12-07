#include "nosqlite.hpp"
#include <iostream>

int main() {
    try {
        // Create a new database
        std::cout << "Creating database..." << std::endl;
        auto db = nosqlite::Database::create("example.ndb");
        
        // Insert documents
        std::cout << "\nInserting documents..." << std::endl;
        
        auto id1 = db.insert("users", R"({
            "name": "Alice",
            "age": 30,
            "email": "alice@example.com",
            "city": "New York"
        })");
        std::cout << "Inserted user with ID: " << id1 << std::endl;
        
        auto id2 = db.insert("users", R"({
            "name": "Bob",
            "age": 25,
            "email": "bob@example.com",
            "city": "San Francisco"
        })");
        std::cout << "Inserted user with ID: " << id2 << std::endl;
        
        auto id3 = db.insert("users", R"({
            "name": "Charlie",
            "age": 35,
            "email": "charlie@example.com",
            "city": "Boston"
        })");
        std::cout << "Inserted user with ID: " << id3 << std::endl;
        
        // Find by ID
        std::cout << "\nFinding user by ID..." << std::endl;
        auto user = db.findById("users", id1);
        std::cout << "Found: " << user << std::endl;
        
        // Update
        std::cout << "\nUpdating user..." << std::endl;
        auto updated = db.update("users", id1, R"({
            "name": "Alice Smith",
            "age": 31,
            "email": "alice.smith@example.com",
            "city": "New York"
        })");
        std::cout << "Updated: " << updated << std::endl;
        
        // Count documents
        int count = db.count("users");
        std::cout << "\nTotal users: " << count << std::endl;
        
        // Find all
        std::cout << "\nAll users:" << std::endl;
        auto users = db.findAll("users");
        std::cout << users << std::endl;
        
        // List collections
        std::cout << "\nCollections:" << std::endl;
        auto collections = db.listCollections();
        std::cout << collections << std::endl;
        
        // Delete
        std::cout << "\nDeleting user..." << std::endl;
        db.remove("users", id2);
        std::cout << "Deleted user with ID: " << id2 << std::endl;
        
        // Count again
        count = db.count("users");
        std::cout << "Total users after delete: " << count << std::endl;
        
        // Sync
        std::cout << "\nSyncing to disk..." << std::endl;
        db.sync();
        std::cout << "Synced!" << std::endl;
        
        // Close
        db.close();
        std::cout << "\nDatabase closed." << std::endl;
        
    } catch (const nosqlite::Exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
