#pragma once
#include <algorithm>
#include <memory_resource>
#include <stack>
#include <vector>

class FVector;

class CursorInf {
public:
    int current = 0;
    int previous = 0;
    int count = 999;
    int first = 0;
    std::pmr::vector<int> disabled;
    std::stack<int> positions, counts;
    int loop = 1;

    CursorInf() noexcept {}
    void Draw(const FVector &pos, int index);
    int Get() { return current; }
    int GetPrevious() { return previous; }
    int operator+(int n) { return current + n; }
    int operator/(int n) { return current / n; }
    int operator%(int n) { return current % n; }
    int operator-(int n) { return current - n; }
    int Passed() { return previous != current; }
    int operator==(int index) { return current == index; }
    int operator!=(int index) { return current != index; }
    template<class Index> int operator=(Index index) {
        if (count) {
            current = index >= count ? count - 1 : index < 0 ? 0 : index;
            while (isDisabled(current)) {
                ++current;
                if (current >= count)
                    current = 0;
            }
        } else {
            current = index;
        }
        return current;
    }
    int operator<(int n) { return current < n; }
    int operator<=(int n) { return current <= n; }
    int operator>=(int n) { return current >= n; }
    int operator+=(int n) { return Move(n); }
    int operator-=(int n) { return Move(-n); }
    void operator++(int) { Move(1); }
    void operator--(int) { Move(-1); }
    void setLoop(int value) { loop = value; }
    void SetCount(int value) { count = value; }
    void setPrevious() { previous = current; }
    template<class Index> bool isDisabled(Index index) {
        return std::any_of(disabled.begin(), disabled.end(), [index](int i) { return i == index; });
    }
    void resetDisabled() { disabled.clear(); }
    template<class Index> void addDisabled(Index index) {
        if (isDisabled(index))
            return;
        disabled.push_back(index);
        while (isDisabled(current)) {
            ++current;
            if (current >= count)
                current = 0;
        }
    }
    int Move(int step) {
        if (count <= 0)
            return current;
        do {
            current += step;
            while (current >= count) {
                if (loop)
                    current -= count - first;
                else
                    current = count - 1;
            }
            while (current < first) {
                if (loop)
                    current += count - first;
                else
                    current = first;
            }
        } while (isDisabled(current));
        return current;
    }
    void push() {
        positions.push(current);
        counts.push(count);
        disabled.clear();
    }
    void pop() {
        if (positions.empty() != true) {
            current = positions.top();
            positions.pop();
            count = counts.top();
            counts.pop();
        }
        disabled.clear();
    }
};
