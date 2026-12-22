#pragma once

#include "Student.h"

#include <cstddef>
#include <string>
#include <vector>

struct InsertResult
{
    bool inserted = false;
    std::size_t primaryIndex = 0;
    std::size_t actualIndex = 0;
    std::size_t collisions = 0;
    std::string message;
};

struct SearchResult
{
    bool found = false;
    std::size_t primaryIndex = 0;
    std::size_t actualIndex = 0;
    std::size_t collisions = 0;
    int number = 0;
    std::string surname;
};

class HashTable
{
public:
    explicit HashTable(std::size_t size);

    InsertResult insert(const Student& student);
    SearchResult find(const std::string& surname) const;
    void print() const;
    std::size_t size() const;
    std::size_t count() const;

private:
    struct Slot
    {
        bool occupied = false;
        Student student;
    };

    std::size_t hash(const std::string& key) const;

    std::vector<Slot> table;
    std::size_t tableSize = 0;
    std::size_t elementCount = 0;
};
