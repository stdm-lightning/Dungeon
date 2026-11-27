#ifndef DYNAMIC_MASSIV_PROJECT_DYN_ARRAY_H
#define DYNAMIC_MASSIV_PROJECT_DYN_ARRAY_H
#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

#include <cstddef>

class DynamicArray {
private:
    int* data_;
    size_t size_;
    size_t capacity_;

    void ensure_capacity(size_t min_capacity);

public:
    explicit DynamicArray(size_t initial_capacity = 8);
    ~DynamicArray();
    DynamicArray(const DynamicArray& other);
    DynamicArray& operator=(const DynamicArray& other);

    int& operator[](size_t index);
    const int& operator[](size_t index) const;

    int& at(size_t index);
    const int& at(size_t index) const;

    void push_back(int value);
    void insert(size_t pos, int value);
    void erase(size_t pos);
    void reserve(size_t new_capacity);

    size_t size() const;
    size_t capacity() const;
    bool empty() const;
};

#endif // DYNAMIC_ARRAY_H
#endif //DYNAMIC_MASSIV_PROJECT_DYN_ARRAY_H
