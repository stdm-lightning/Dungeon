#include "dyn_array.h"
#include <stdexcept>

DynamicArray::DynamicArray(size_t initial_capacity)
    : data_(nullptr), size_(0), capacity_(initial_capacity == 0 ? 1 : initial_capacity) {
    data_ = new int[capacity_];
}

DynamicArray::~DynamicArray() {
    delete[] data_;
    data_ = nullptr;
    size_ = 0;
    capacity_ = 0;
}

DynamicArray::DynamicArray(const DynamicArray& other)
    : data_(nullptr), size_(other.size_), capacity_(other.capacity_) {
    data_ = new int[capacity_];
    for (size_t i = 0; i < size_; ++i) {
        data_[i] = other.data_[i];
    }
}

DynamicArray& DynamicArray::operator=(const DynamicArray& other) {
    if (this == &other) {
        return *this;
    }

    int* new_data = new int[other.capacity_];
    for (size_t i = 0; i < other.size_; ++i) {
        new_data[i] = other.data_[i];
    }

    delete[] data_;
    data_ = new_data;
    size_ = other.size_;
    capacity_ = other.capacity_;

    return *this;
}

void DynamicArray::ensure_capacity(size_t min_capacity) {
    if (min_capacity <= capacity_) {
        return;
    }

    size_t new_capacity = capacity_;
    while (new_capacity < min_capacity) {
        new_capacity *= 2;
    }

    int* new_data = new int[new_capacity];
    for (size_t i = 0; i < size_; ++i) {
        new_data[i] = data_[i];
    }

    delete[] data_;
    data_ = new_data;
    capacity_ = new_capacity;
}

int& DynamicArray::operator[](size_t index) {
    return data_[index];
}

const int& DynamicArray::operator[](size_t index) const {
    return data_[index];
}

int& DynamicArray::at(size_t index) {
    if (index >= size_) {
        throw std::out_of_range("DynamicArray::at: индекс выходит за пределы массива");
    }
    return data_[index];
}

const int& DynamicArray::at(size_t index) const {
    if (index >= size_) {
        throw std::out_of_range("DynamicArray::at (const): индекс выходит за пределы массива");
    }
    return data_[index];
}

void DynamicArray::push_back(int value) {
    ensure_capacity(size_ + 1);
    data_[size_] = value;
    ++size_;
}

void DynamicArray::insert(size_t pos, int value) {
    if (pos > size_) {
        throw std::out_of_range("DynamicArray::insert: позиция вставки выходит за пределы массива");
    }

    ensure_capacity(size_ + 1);

    for (size_t i = size_; i > pos; --i) {
        data_[i] = data_[i - 1];
    }

    data_[pos] = value;
    ++size_;
}

void DynamicArray::erase(size_t pos) {
    if (pos >= size_) {
        throw std::out_of_range("DynamicArray::erase: позиция удаления выходит за пределы массива");
    }

    for (size_t i = pos; i + 1 < size_; ++i) {
        data_[i] = data_[i + 1];
    }

    --size_;
}

void DynamicArray::reserve(size_t new_capacity) {
    if (new_capacity <= capacity_) {
        return;
    }

    int* new_data = new int[new_capacity];
    for (size_t i = 0; i < size_; ++i) {
        new_data[i] = data_[i];
    }

    delete[] data_;
    data_ = new_data;
    capacity_ = new_capacity;
}

size_t DynamicArray::size() const {
    return size_;
}

size_t DynamicArray::capacity() const {
    return capacity_;
}

bool DynamicArray::empty() const {
    return size_ == 0;
}