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
using std::uint8_t;
using std::uint64_t;
using std::setw;
using std::vector;

HashTable::HashTable(size_t size)
    : table(size), tableSize(size), elementCount(0)
{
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

    if (elementCount >= tableSize)
    {
        result.message = "table is full";
        return result;
    }

    const size_t primaryIndex = hash(student.surname);
    result.primaryIndex = primaryIndex;

    for (size_t i = 0; i < tableSize; ++i)
    {
        const size_t index = (primaryIndex + i) % tableSize;
        Slot& slot = table[index];

        if (!slot.occupied)
        {
            slot.occupied = true;
            slot.student = student;
            ++elementCount;

            result.inserted = true;
            result.actualIndex = index;
            result.collisions = i;
            result.message = "inserted";
            return result;
        }

        if (slot.student.surname == student.surname)
        {
            result.actualIndex = index;
            result.collisions = i;
            result.message = "duplicate key";
            return result;
        }
    }

    result.message = "no free slot";
    return result;
}

SearchResult HashTable::find(const string& surname) const
{
    SearchResult result;

    if (surname.empty())
        return result;

    const size_t primaryIndex = hash(surname);
    result.primaryIndex = primaryIndex;

    for (size_t i = 0; i < tableSize; ++i)
    {
        const size_t index = (primaryIndex + i) % tableSize;
        const Slot& slot = table[index];

        if (!slot.occupied)
        {
            result.actualIndex = index;
            result.collisions = i;
            return result;
        }

        if (slot.student.surname == surname)
        {
            result.found = true;
            result.actualIndex = index;
            result.collisions = i;
            result.number = slot.student.number;
            result.surname = slot.student.surname;
            return result;
        }
    }

    result.collisions = tableSize;
    return result;
}

void HashTable::print() const
{
    cout << left
         << setw(8) << "Index"
         << setw(8) << "State"
         << setw(8) << "No"
         << "Surname" << '\n';

    for (size_t i = 0; i < tableSize; ++i)
    {
        const Slot& slot = table[i];
        cout << left << setw(8) << i;

        if (!slot.occupied)
        {
            cout << setw(8) << "empty"
                 << setw(8) << "-"
                 << "-";
        }
        else
        {
            cout << setw(8) << "used"
                 << setw(8) << slot.student.number
                 << slot.student.surname;
        }

        cout << '\n';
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
