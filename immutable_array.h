#ifndef IMMUTABLE_ARRAY_H
#define IMMUTABLE_ARRAY_H

#include <cstddef>

class ImmutableArray {
private:
    struct SharedBuffer {
        int* data;
        size_t size;
        size_t capacity;
        size_t ref_count;

        SharedBuffer(size_t cap, size_t sz);
        ~SharedBuffer();
    };

    SharedBuffer* buf_;
    static size_t copy_count_;

    explicit ImmutableArray(SharedBuffer* buf);
    void retain();
    void release();

public:
    ImmutableArray();
    explicit ImmutableArray(size_t count, int fill_value = 0);
    ImmutableArray(const int* items, size_t count);

    ~ImmutableArray();
    ImmutableArray(const ImmutableArray& other);
    ImmutableArray& operator=(const ImmutableArray& other);

    ImmutableArray push_back(int value) const;
    ImmutableArray insert(size_t pos, int value) const;
    ImmutableArray erase(size_t pos) const;
    ImmutableArray set(size_t index, int value) const;

    bool get(size_t index, int& out_value) const;
    const int& at(size_t index) const;
    const int& operator[](size_t index) const;

    template <typename Func>
    ImmutableArray map(Func fn) const;

    template <typename Pred>
    ImmutableArray filter(Pred pred) const;

    template <typename Acc, typename Func>
    Acc reduce(Acc init, Func fn) const;

    size_t size() const;
    bool empty() const;
    size_t ref_count() const;
    bool same_storage(const ImmutableArray& other) const;

    static size_t copy_count();
    static void reset_copy_count();
};

template <typename Func>
ImmutableArray ImmutableArray::map(Func fn) const {
    if (!buf_ || buf_->size == 0) {
        return ImmutableArray();
    }

    SharedBuffer* new_buf = new SharedBuffer(buf_->size, buf_->size);
    for (size_t i = 0; i < buf_->size; ++i) {
        new_buf->data[i] = fn(buf_->data[i]);
    }
    ++copy_count_;
    return ImmutableArray(new_buf);
}

template <typename Pred>
ImmutableArray ImmutableArray::filter(Pred pred) const {
    if (!buf_ || buf_->size == 0) {
        return ImmutableArray();
    }

    size_t match_count = 0;
    for (size_t i = 0; i < buf_->size; ++i) {
        if (pred(buf_->data[i])) {
            ++match_count;
        }
    }

    if (match_count == 0) {
        return ImmutableArray();
    }

    SharedBuffer* new_buf = new SharedBuffer(match_count, match_count);
    size_t write_idx = 0;
    for (size_t i = 0; i < buf_->size; ++i) {
        if (pred(buf_->data[i])) {
            new_buf->data[write_idx++] = buf_->data[i];
        }
    }
    ++copy_count_;
    return ImmutableArray(new_buf);
}

template <typename Acc, typename Func>
Acc ImmutableArray::reduce(Acc init, Func fn) const {
    Acc acc = init;
    if (!buf_) {
        return acc;
    }
    for (size_t i = 0; i < buf_->size; ++i) {
        acc = fn(acc, buf_->data[i]);
    }
    return acc;
}

#endif // IMMUTABLE_ARRAY_H
