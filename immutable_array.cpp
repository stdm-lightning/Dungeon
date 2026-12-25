#include "immutable_array.h"
#include <stdexcept>

size_t ImmutableArray::copy_count_ = 0;

ImmutableArray::SharedBuffer::SharedBuffer(size_t cap, size_t sz)
    : data(nullptr), size(sz), capacity(cap == 0 ? 1 : cap), ref_count(1) {
    data = new int[capacity];
}

ImmutableArray::SharedBuffer::~SharedBuffer() {
    delete[] data;
    data = nullptr;
    size = 0;
    capacity = 0;
    ref_count = 0;
}

ImmutableArray::ImmutableArray(SharedBuffer* buf)
    : buf_(buf) {}

void ImmutableArray::retain() {
    if (buf_) {
        ++buf_->ref_count;
    }
}

void ImmutableArray::release() {
    if (buf_) {
        --buf_->ref_count;
        if (buf_->ref_count == 0) {
            delete buf_;
        }
        buf_ = nullptr;
    }
}

ImmutableArray::ImmutableArray()
    : buf_(nullptr) {}

ImmutableArray::ImmutableArray(size_t count, int fill_value)
    : buf_(nullptr) {
    if (count > 0) {
        buf_ = new SharedBuffer(count, count);
        for (size_t i = 0; i < count; ++i) {
            buf_->data[i] = fill_value;
        }
        ++copy_count_;
    }
}

ImmutableArray::ImmutableArray(const int* items, size_t count)
    : buf_(nullptr) {
    if (count > 0 && items == nullptr) {
        throw std::invalid_argument("ImmutableArray: нулевой указатель при ненулевом размере");
    }
    if (count > 0) {
        buf_ = new SharedBuffer(count, count);
        for (size_t i = 0; i < count; ++i) {
            buf_->data[i] = items[i];
        }
        ++copy_count_;
    }
}

ImmutableArray::~ImmutableArray() {
    release();
}

ImmutableArray::ImmutableArray(const ImmutableArray& other)
    : buf_(other.buf_) {
    retain();
}

ImmutableArray& ImmutableArray::operator=(const ImmutableArray& other) {
    if (this == &other || buf_ == other.buf_) {
        return *this;
    }
    release();
    buf_ = other.buf_;
    retain();
    return *this;
}

ImmutableArray ImmutableArray::push_back(int value) const {
    size_t old_size = buf_ ? buf_->size : 0;
    size_t new_size = old_size + 1;

    SharedBuffer* new_buf = new SharedBuffer(new_size, new_size);
    for (size_t i = 0; i < old_size; ++i) {
        new_buf->data[i] = buf_->data[i];
    }
    new_buf->data[old_size] = value;

    ++copy_count_;
    return ImmutableArray(new_buf);
}

ImmutableArray ImmutableArray::insert(size_t pos, int value) const {
    size_t old_size = buf_ ? buf_->size : 0;
    if (pos > old_size) {
        throw std::out_of_range("ImmutableArray::insert: позиция выходит за пределы массива");
    }

    size_t new_size = old_size + 1;
    SharedBuffer* new_buf = new SharedBuffer(new_size, new_size);

    for (size_t i = 0; i < pos; ++i) {
        new_buf->data[i] = buf_->data[i];
    }
    new_buf->data[pos] = value;
    for (size_t i = pos; i < old_size; ++i) {
        new_buf->data[i + 1] = buf_->data[i];
    }

    ++copy_count_;
    return ImmutableArray(new_buf);
}

ImmutableArray ImmutableArray::erase(size_t pos) const {
    size_t old_size = buf_ ? buf_->size : 0;
    if (pos >= old_size) {
        throw std::out_of_range("ImmutableArray::erase: позиция выходит за пределы массива");
    }

    size_t new_size = old_size - 1;
    if (new_size == 0) {
        return ImmutableArray();
    }

    SharedBuffer* new_buf = new SharedBuffer(new_size, new_size);
    for (size_t i = 0; i < pos; ++i) {
        new_buf->data[i] = buf_->data[i];
    }
    for (size_t i = pos + 1; i < old_size; ++i) {
        new_buf->data[i - 1] = buf_->data[i];
    }

    ++copy_count_;
    return ImmutableArray(new_buf);
}

ImmutableArray ImmutableArray::set(size_t index, int value) const {
    size_t old_size = buf_ ? buf_->size : 0;
    if (index >= old_size) {
        throw std::out_of_range("ImmutableArray::set: индекс выходит за пределы массива");
    }

    SharedBuffer* new_buf = new SharedBuffer(old_size, old_size);
    for (size_t i = 0; i < old_size; ++i) {
        new_buf->data[i] = buf_->data[i];
    }
    new_buf->data[index] = value;

    ++copy_count_;
    return ImmutableArray(new_buf);
}

bool ImmutableArray::get(size_t index, int& out_value) const {
    if (!buf_ || index >= buf_->size) {
        return false;
    }
    out_value = buf_->data[index];
    return true;
}

const int& ImmutableArray::at(size_t index) const {
    if (!buf_ || index >= buf_->size) {
        throw std::out_of_range("ImmutableArray::at: индекс выходит за пределы массива");
    }
    return buf_->data[index];
}

const int& ImmutableArray::operator[](size_t index) const {
    return buf_->data[index];
}

size_t ImmutableArray::size() const {
    return buf_ ? buf_->size : 0;
}

bool ImmutableArray::empty() const {
    return size() == 0;
}

size_t ImmutableArray::ref_count() const {
    return buf_ ? buf_->ref_count : 0;
}

bool ImmutableArray::same_storage(const ImmutableArray& other) const {
    return buf_ == other.buf_;
}

size_t ImmutableArray::copy_count() {
    return copy_count_;
}

void ImmutableArray::reset_copy_count() {
    copy_count_ = 0;
}
