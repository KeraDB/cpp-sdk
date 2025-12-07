#include "nosqlite.h"
#include <stdio.h>
#include <stdlib.h>

int main() {
    // Create database
    printf("Creating database...\n");
    NoSQLiteDB db = nosqlite_create("example_c.ndb");
    if (!db) {
        char* err = nosqlite_last_error();
        fprintf(stderr, "Failed to create database: %s\n", err);
        nosqlite_free_string(err);
        return 1;
    }
    
    // Insert documents
    printf("\nInserting documents...\n");
    
    const char* json1 = "{\"name\":\"Alice\",\"age\":30,\"email\":\"alice@example.com\",\"city\":\"New York\"}";
    char* id1 = nosqlite_insert(db, "users", json1);
    if (id1) {
        printf("Inserted user with ID: %s\n", id1);
    } else {
        char* err = nosqlite_last_error();
        fprintf(stderr, "Insert failed: %s\n", err);
        nosqlite_free_string(err);
    }
    
    const char* json2 = "{\"name\":\"Bob\",\"age\":25,\"email\":\"bob@example.com\",\"city\":\"San Francisco\"}";
    char* id2 = nosqlite_insert(db, "users", json2);
    if (id2) {
        printf("Inserted user with ID: %s\n", id2);
    }
    
    // Find by ID
    printf("\nFinding user by ID...\n");
    char* user = nosqlite_find_by_id(db, "users", id1);
    if (user) {
        printf("Found: %s\n", user);
        nosqlite_free_string(user);
    }
    
    // Update
    printf("\nUpdating user...\n");
    const char* updateJson = "{\"name\":\"Alice Smith\",\"age\":31,\"email\":\"alice.smith@example.com\",\"city\":\"New York\"}";
    char* updated = nosqlite_update(db, "users", id1, updateJson);
    if (updated) {
        printf("Updated: %s\n", updated);
        nosqlite_free_string(updated);
    }
    
    // Count
    int count = nosqlite_count(db, "users");
    printf("\nTotal users: %d\n", count);
    
    // Find all
    printf("\nAll users:\n");
    char* users = nosqlite_find_all(db, "users", -1, 0);
    if (users) {
        printf("%s\n", users);
        nosqlite_free_string(users);
    }
    
    // List collections
    printf("\nCollections:\n");
    char* collections = nosqlite_list_collections(db);
    if (collections) {
        printf("%s\n", collections);
        nosqlite_free_string(collections);
    }
    
    // Delete
    printf("\nDeleting user...\n");
    if (nosqlite_delete(db, "users", id2)) {
        printf("Deleted user with ID: %s\n", id2);
    }
    
    // Sync
    printf("\nSyncing to disk...\n");
    if (nosqlite_sync(db)) {
        printf("Synced!\n");
    }
    
    // Free string IDs
    nosqlite_free_string(id1);
    nosqlite_free_string(id2);
    
    // Close
    nosqlite_close(db);
    printf("\nDatabase closed.\n");
    
    return 0;
}
