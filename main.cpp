#include <iostream>
#include <stdexcept>
#include "dyn_array.h"

#ifdef _WIN32
#include <windows.h>
#endif

static void printConstArray(const char* label, const DynamicArray& arr) {
    std::cout << label << " [size=" << arr.size()
              << ", capacity=" << arr.capacity()
              << ", empty=" << (arr.empty() ? "true" : "false") << "]: {";
    for (size_t i = 0; i < arr.size(); ++i) {
        std::cout << arr[i];
        if (i + 1 < arr.size()) {
            std::cout << ", ";
        }
    }
    std::cout << "}\n";
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    std::cout << "=== Задача 2: Объектная реализация DynamicArray (C++17) ===\n\n";

    DynamicArray empty_arr;
    printConstArray("1. Пустой массив", empty_arr);

    DynamicArray arr(2);
    arr.push_back(42);
    printConstArray("2. Единственный элемент", arr);

    for (int i = 1; i <= 10; ++i) {
        arr.push_back(i * 10);
    }
    printConstArray("3. После добавления элементов", arr);

    size_t old_size = arr.size();
    arr.reserve(32);
    printConstArray("4. После reserve(32)", arr);
    if (arr.size() != old_size || arr.capacity() < 32) {
        std::cerr << "Ошибка резервирования!\n";
        return 1;
    }

    arr.insert(0, -100);
    arr.insert(arr.size(), 999);
    arr.erase(1);
    printConstArray("5. После insert/erase", arr);

    DynamicArray copy_arr(arr);
    copy_arr[0] = 77777;
    copy_arr.push_back(88888);

    printConstArray("6a. Оригинал после изменения копии", arr);
    printConstArray("6b. Изменённая копия", copy_arr);

    arr = arr;
    printConstArray("7. Оригинал после самоприсваивания (arr = arr)", arr);

    DynamicArray assigned_arr(1);
    assigned_arr = copy_arr;
    printConstArray("8. Присвоенный массив", assigned_arr);

    try {
        (void)arr.at(arr.size() + 10);
        std::cerr << "Ошибка: исключение at() не было выброшено!\n";
        return 1;
    } catch (const std::out_of_range& ex) {
        std::cout << "9. Перехвачено исключение at() за границей: " << ex.what() << "\n";
    }

    std::cout << "\nПрограмма завершена корректно.\n";
    return 0;
}