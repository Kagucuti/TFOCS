#include "HashTable.h"

#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

using std::cout;
using std::left;
using std::size_t;
using std::string;
using std::uint64_t;
using std::setw;
using std::vector;

HashTable::HashTable(size_t size)
    : table(size, nullptr), tableSize(size), elementCount(0)
{
}

HashTable::~HashTable()
{
    for (size_t i = 0; i < tableSize; ++i)
    {
        Node* node = table[i];
        while (node != nullptr)
        {
            Node* next = node->next;
            delete node;
            node = next;
        }
        table[i] = nullptr;
    }
}

size_t HashTable::hash(const string& key) const
{
    constexpr uint64_t kBase = 131;

    uint64_t value = 0;
    size_t i = 0;
    while (i < key.size())
    {
        uint64_t code = static_cast<unsigned char>(key[i]);

        if ((code & 0x80U) == 0)
            i += 1;
        else if ((code & 0xE0U) == 0xC0U && i + 1 < key.size())
        {
            const uint64_t b1 = static_cast<unsigned char>(key[i + 1]) & 0x3FU;
            code = ((code & 0x1FU) << 6) | b1;
            i += 2;
        }
        else if ((code & 0xF0U) == 0xE0U && i + 2 < key.size())
        {
            const uint64_t b1 = static_cast<unsigned char>(key[i + 1]) & 0x3FU;
            const uint64_t b2 = static_cast<unsigned char>(key[i + 2]) & 0x3FU;
            code = ((code & 0x0FU) << 12) | (b1 << 6) | b2;
            i += 3;
        }
        else if ((code & 0xF8U) == 0xF0U && i + 3 < key.size())
        {
            const uint64_t b1 = static_cast<unsigned char>(key[i + 1]) & 0x3FU;
            const uint64_t b2 = static_cast<unsigned char>(key[i + 2]) & 0x3FU;
            const uint64_t b3 = static_cast<unsigned char>(key[i + 3]) & 0x3FU;
            code = ((code & 0x07U) << 18) | (b1 << 12) | (b2 << 6) | b3;
            i += 4;
        }
        else
            i += 1;

        value = (value * kBase + code) % tableSize;
    }

    return static_cast<size_t>(value);
}

InsertResult HashTable::insert(const Student& student)
{
    InsertResult result;

    if (student.surname.empty())
    {
        result.message = "empty surname";
        return result;
    }

    const size_t primaryIndex = hash(student.surname);
    result.primaryIndex = primaryIndex;

    Node** link = &table[primaryIndex];
    size_t collisions = 0;

    while (*link != nullptr)
    {
        if ((*link)->student.surname == student.surname)
        {
            result.actualIndex = collisions;
            result.collisions = collisions;
            result.message = "duplicate key";
            return result;
        }

        ++collisions;
        link = &((*link)->next);
    }

    *link = new Node{ student, nullptr };
    ++elementCount;

    result.inserted = true;
    result.actualIndex = collisions;
    result.collisions = collisions;
    result.message = "inserted";
    return result;
}

SearchResult HashTable::find(const string& surname) const
{
    SearchResult result;

    if (surname.empty())
        return result;

    const size_t primaryIndex = hash(surname);
    result.primaryIndex = primaryIndex;

    size_t collisions = 0;
    const Node* node = table[primaryIndex];

    while (node != nullptr)
    {
        if (node->student.surname == surname)
        {
            result.found = true;
            result.actualIndex = collisions;
            result.collisions = collisions;
            result.number = node->student.number;
            result.surname = node->student.surname;
            return result;
        }

        ++collisions;
        node = node->next;
    }

    result.collisions = collisions;
    return result;
}

void HashTable::print() const
{
    cout << left
         << setw(8) << "Index"
         << setw(8) << "Chain"
         << setw(8) << "No"
         << "Surname" << '\n';

    for (size_t i = 0; i < tableSize; ++i)
    {
        const Node* node = table[i];
        size_t chainLength = 0;
        for (const Node* p = node; p != nullptr; p = p->next)
            ++chainLength;

        if (node == nullptr)
        {
            cout << left << setw(8) << i
                 << setw(8) << 0
                 << setw(8) << "-"
                 << "-" << '\n';
        }
        else
        {
            size_t position = 0;
            while (node != nullptr)
            {
                cout << left << setw(8) << i
                     << setw(8) << chainLength
                     << setw(8) << node->student.number
                     << node->student.surname;

                if (position + 1 < chainLength)
                    cout << "  (position " << position << " in chain)";

                cout << '\n';
                ++position;
                node = node->next;
            }
        }
    }
}

size_t HashTable::size() const
{
    return tableSize;
}

size_t HashTable::count() const
{
    return elementCount;
}
