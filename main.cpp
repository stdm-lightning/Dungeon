#include <chrono>
#include <iostream>
#include <stdexcept>
#include "immutable_array.h"

#ifdef _WIN32
#include <windows.h>
#endif

static void printImmutable(const char* label, const ImmutableArray& arr) {
    std::cout << label << " [size=" << arr.size()
              << ", refs=" << arr.ref_count() << "]: {";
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

    std::cout << "=== Задача 3: Неизменяемая реализация ImmutableArray (C++17) ===\n\n";

    ImmutableArray::reset_copy_count();

    const ImmutableArray a0;
    printImmutable("1. Пустой массив a0", a0);

    const ImmutableArray a1 = a0.push_back(42);
    printImmutable("2. После push_back(42) -> a1", a1);
    printImmutable("   Исходный a0 не изменился", a0);

    size_t copies_before = ImmutableArray::copy_count();
    const ImmutableArray shared_a(a1);
    const ImmutableArray shared_b = shared_a;
    std::cout << "3. Проверка разделения хранилища:\n";
    std::cout << "   same_storage(a1, shared_a) = " << (a1.same_storage(shared_a) ? "true" : "false") << "\n";
    std::cout << "   same_storage(a1, shared_b) = " << (a1.same_storage(shared_b) ? "true" : "false") << "\n";
    std::cout << "   ref_count у a1 = " << a1.ref_count()
              << ", новых копирований блока = " << (ImmutableArray::copy_count() - copies_before) << "\n";

    const ImmutableArray a2 = a1.push_back(100).insert(0, 10).set(1, 50);
    printImmutable("4. После push_back/insert/set -> a2", a2);
    printImmutable("   Предыдущий shared_b не изменился", shared_b);

    const ImmutableArray erased1 = a2.erase(0);
    const ImmutableArray erased2 = erased1.erase(0);
    printImmutable("5. После двух erase(0) -> erased2", erased2);

    int val = 0;
    std::cout << "6. get(0) = " << (erased2.get(0, val) ? "ok" : "none") << ", value=" << val << "\n";
    std::cout << "   get(99) = " << (erased2.get(99, val) ? "ok" : "none") << "\n";
    try {
        (void)erased2.at(99);
    } catch (const std::out_of_range& ex) {
        std::cout << "   Перехвачено исключение at(99): " << ex.what() << "\n";
    }
    const ImmutableArray mapped = a2.map([](int x) { return x * 2; });
    const ImmutableArray filtered = mapped.filter([](int x) { return x >= 100; });
    const int sum = filtered.reduce(0, [](int acc, int x) { return acc + x; });
    printImmutable("7a. map(x * 2)", mapped);
    printImmutable("7b. filter(x >= 100)", filtered);
    std::cout << "7c. reduce(sum) = " << sum << "\n\n";

    const size_t N = 1000;
    ImmutableArray::reset_copy_count();

    auto t1 = std::chrono::steady_clock::now();
    ImmutableArray imm_bench;
    for (size_t i = 0; i < N; ++i) {
        imm_bench = imm_bench.push_back(static_cast<int>(i));
    }
    auto t2 = std::chrono::steady_clock::now();
    size_t imm_copies = ImmutableArray::copy_count();

    auto imm_us = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();

    std::cout << "8. Замер " << N << " последовательных добавлений (ImmutableArray):\n";
    std::cout << "   Время: " << imm_us << " мкс, копирований блока: " << imm_copies
              << ", size=" << imm_bench.size() << "\n";

    return 0;
}
