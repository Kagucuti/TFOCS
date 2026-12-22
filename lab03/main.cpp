#include "HashTable.h"
#include "Student.h"

#include <cstddef>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

using std::cin;
using std::cout;
using std::getline;
using std::left;
using std::size_t;
using std::string;
using std::vector;
using std::setw;

namespace
{
    void printInsertHeader()
    {
        cout << left
             << setw(6) << "No"
             << setw(20) << "Surname"
             << setw(16) << "Primary index"
             << setw(20) << "Position in chain"
             << "Collisions" << '\n';
    }

    void printInsertRow(const Student& student, const InsertResult& result)
    {
        cout << left
             << setw(6) << student.number
             << setw(20) << student.surname
             << setw(16) << result.primaryIndex;

        if (result.inserted)
            cout << setw(20) << result.actualIndex;
        else
            cout << setw(20) << "-";

        cout << result.collisions;

        if (!result.inserted)
            cout << "  (" << result.message << ")";

        cout << '\n';
    }

    void printSearchResult(const string& surname, const SearchResult& result)
    {
        cout << "Search key: " << surname << '\n';
        cout << "Primary index: " << result.primaryIndex << '\n';
        cout << "Collisions: " << result.collisions << '\n';

        if (result.found)
        {
            cout << "Result: found\n";
            cout << "Surname: " << result.surname << '\n';
            cout << "Number: " << result.number << '\n';
            cout << "Position in chain: " << result.actualIndex << '\n';
        }
        else
            cout << "Result: not found\n";

        cout << '\n';
    }
}

int main()
{
    #ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
    #endif

    constexpr size_t kTableSize = 41;

    const vector<Student> students = {
        { "Шевченко", 1 },
        { "Бондаренко", 2 },
        { "Коваленко", 3 },
        { "Ткаченко", 4 },
        { "Кравченко", 5 },
        { "Олійник", 6 },
        { "Шевчук", 7 },
        { "Поліщук", 8 },
        { "Мельник", 9 },
        { "Гончаренко", 10 },
        { "Іванов", 11 },
        { "Петренко", 12 },
        { "Сидоренко", 13 },
        { "Лисенко", 14 },
        { "Мороз", 15 },
        { "Коваль", 16 },
        { "Савченко", 17 },
        { "Руденко", 18 },
        { "Бойко", 19 },
        { "Павленко", 20 },
        { "Клименко", 21 },
        { "Гриценко", 22 },
        { "Левченко", 23 },
        { "Харченко", 24 },
        { "Марченко", 25 }
    };

    HashTable table(kTableSize);

    cout << "Lab 3, variant 22\n";
    cout << "Hash table size m = " << table.size() << '\n';
    cout << "Hash function: Division Method, h(k) = hash(surname) % 41\n";
    cout << "Collision resolution: Separate chaining (linked lists)\n\n";

    cout << "Insertion results:\n";
    printInsertHeader();

    size_t totalCollisions = 0;
    for (const Student& student : students)
    {
        const InsertResult result = table.insert(student);

        if (result.inserted)
            totalCollisions += result.collisions;
        
        printInsertRow(student, result);
    }

    cout << "\nTotal collisions during insertion: " << totalCollisions << '\n';
    cout << "Elements in table: " << table.count() << " / " << table.size() << "\n\n";

    cout << "Hash table state:\n";
    table.print();
    cout << '\n';

    const vector<string> demoKeys = {
        students[10].surname,
        students[11].surname,
        "Остапин",
        "Неіснуючий"
    };

    for (const string& key : demoKeys)
        printSearchResult(key, table.find(key));

    cout << "Enter surname to search (or empty line to exit): ";
    string query;
    while (getline(cin, query))
    {
        if (query.empty())
            break;

        printSearchResult(query, table.find(query));
        cout << "Enter surname to search (or empty line to exit): ";
    }

    return 0;
}
