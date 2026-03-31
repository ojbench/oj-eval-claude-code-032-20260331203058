#ifndef PYLIST_H
#define PYLIST_H

#include <iostream>
#include <vector>
#include <memory>
#include <variant>

class pylist {
private:
    // Storage for list elements
    struct ListData {
        std::vector<std::variant<int, pylist>> elements;
        bool is_int_wrapper = false;  // Flag to indicate this pylist wraps a single int
        int wrapped_int = 0;  // The wrapped int value (only valid if is_int_wrapper is true)
    };

    // Shared pointer to enable reference semantics
    std::shared_ptr<ListData> data;

    // Helper class to allow returning int or pylist from operator[]
    class ElementProxy {
    private:
        std::variant<int, pylist>* elem_ptr;

    public:
        ElementProxy(std::variant<int, pylist>* ptr) : elem_ptr(ptr) {}

        // Allow assignment from int
        ElementProxy& operator=(int val) {
            *elem_ptr = val;
            return *this;
        }

        // Allow assignment from pylist
        ElementProxy& operator=(const pylist& ls) {
            *elem_ptr = ls;
            return *this;
        }

        // Allow assignment from ElementProxy
        ElementProxy& operator=(const ElementProxy& other) {
            *elem_ptr = *other.elem_ptr;
            return *this;
        }

        // Allow conversion to int (only when holding int)
        operator int() const {
            return std::get<int>(*elem_ptr);
        }

        // Allow getting pointer to underlying pylist
        pylist* operator&() {
            if (std::holds_alternative<pylist>(*elem_ptr)) {
                return &std::get<pylist>(*elem_ptr);
            }
            throw std::runtime_error("Cannot get address of int element");
        }

        // Support nested indexing: ls[0][0]
        ElementProxy operator[](size_t i) {
            pylist& nested = std::get<pylist>(*elem_ptr);
            return nested[i];
        }

        // Support append on nested lists
        void append(int x) {
            std::get<pylist>(*elem_ptr).append(x);
        }

        void append(const pylist& x) {
            std::get<pylist>(*elem_ptr).append(x);
        }

        void append(const ElementProxy& x) {
            if (std::holds_alternative<int>(*x.elem_ptr)) {
                std::get<pylist>(*elem_ptr).append(std::get<int>(*x.elem_ptr));
            } else {
                std::get<pylist>(*elem_ptr).append(std::get<pylist>(*x.elem_ptr));
            }
        }

        // Support pop on nested lists
        pylist pop() {
            return std::get<pylist>(*elem_ptr).pop();
        }

        // Support output
        friend std::ostream& operator<<(std::ostream& os, const ElementProxy& proxy) {
            if (std::holds_alternative<int>(*proxy.elem_ptr)) {
                os << std::get<int>(*proxy.elem_ptr);
            } else {
                os << std::get<pylist>(*proxy.elem_ptr);
            }
            return os;
        }

        // Support arithmetic operations for int
        int operator+(int other) const { return std::get<int>(*elem_ptr) + other; }
        int operator-(int other) const { return std::get<int>(*elem_ptr) - other; }
        int operator*(int other) const { return std::get<int>(*elem_ptr) * other; }
        int operator/(int other) const { return std::get<int>(*elem_ptr) / other; }
        int operator%(int other) const { return std::get<int>(*elem_ptr) % other; }
        int operator&(int other) const { return std::get<int>(*elem_ptr) & other; }
        int operator|(int other) const { return std::get<int>(*elem_ptr) | other; }
        int operator^(int other) const { return std::get<int>(*elem_ptr) ^ other; }
        int operator<<(int other) const { return std::get<int>(*elem_ptr) << other; }
        int operator>>(int other) const { return std::get<int>(*elem_ptr) >> other; }

        // Unary operators
        int operator+() const { return +std::get<int>(*elem_ptr); }
        int operator-() const { return -std::get<int>(*elem_ptr); }

        // Comparison operators
        bool operator<(int other) const { return std::get<int>(*elem_ptr) < other; }
        bool operator>(int other) const { return std::get<int>(*elem_ptr) > other; }
        bool operator<=(int other) const { return std::get<int>(*elem_ptr) <= other; }
        bool operator>=(int other) const { return std::get<int>(*elem_ptr) >= other; }
        bool operator==(int other) const { return std::get<int>(*elem_ptr) == other; }
        bool operator!=(int other) const { return std::get<int>(*elem_ptr) != other; }

        // Make pylist a friend so it can access elem_ptr
        friend class pylist;
    };

public:
    pylist() : data(std::make_shared<ListData>()) {}

    // Destructor to explicitly clear data
    ~pylist() {
        // Explicitly clear to help break any potential cycles
        if (data && data.use_count() == 1) {
            data->elements.clear();
        }
    }

    // Allow conversion to int when wrapping a single int
    operator int() const {
        if (data->is_int_wrapper) {
            return data->wrapped_int;
        }
        throw std::runtime_error("Cannot convert pylist to int");
    }

    // Append int
    void append(int x) {
        data->elements.push_back(x);
    }

    // Append pylist
    void append(const pylist& x) {
        data->elements.push_back(x);
    }

    // Append ElementProxy
    void append(const ElementProxy& x) {
        if (std::holds_alternative<int>(*x.elem_ptr)) {
            data->elements.push_back(std::get<int>(*x.elem_ptr));
        } else {
            data->elements.push_back(std::get<pylist>(*x.elem_ptr));
        }
    }

    // Pop and return
    pylist pop() {
        if (data->elements.empty()) {
            throw std::runtime_error("pop from empty list");
        }
        auto last = data->elements.back();
        data->elements.pop_back();

        if (std::holds_alternative<int>(last)) {
            // Return a pylist wrapping the int (without allocating vector elements)
            pylist result;
            result.data->is_int_wrapper = true;
            result.data->wrapped_int = std::get<int>(last);
            return result;
        } else {
            return std::get<pylist>(last);
        }
    }

    // Indexing operator
    ElementProxy operator[](size_t i) {
        return ElementProxy(&data->elements[i]);
    }

    // Output operator
    friend std::ostream& operator<<(std::ostream& os, const pylist& ls) {
        // Special case: if this is an int wrapper, just print the int
        if (ls.data->is_int_wrapper) {
            os << ls.data->wrapped_int;
            return os;
        }

        os << "[";
        for (size_t i = 0; i < ls.data->elements.size(); i++) {
            if (i > 0) os << ", ";

            const auto& elem = ls.data->elements[i];
            if (std::holds_alternative<int>(elem)) {
                os << std::get<int>(elem);
            } else {
                os << std::get<pylist>(elem);
            }
        }
        os << "]";
        return os;
    }
};

#endif //PYLIST_H
