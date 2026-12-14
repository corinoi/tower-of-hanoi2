#ifndef TOWER_GAME_H
#define TOWER_GAME_H

#include <vector>
#include <stdexcept>

class CustomStack {
private:
    int* data;
    int capacity;
    int topIndex;

    void resize(int newCapacity) {
        int* newData = new int[newCapacity];
        for (int i = 0; i <= topIndex; ++i) {
            newData[i] = data[i];
        }
        delete[] data;
        data = newData;
        capacity = newCapacity;
    }

public:
    explicit CustomStack(int initialCapacity = 8)
        : capacity(initialCapacity > 0 ? initialCapacity : 8), topIndex(-1) {
        data = new int[capacity];
    }

    CustomStack(const CustomStack& other)
        : capacity(other.capacity), topIndex(other.topIndex) {
        data = new int[capacity];
        for (int i = 0; i <= topIndex; ++i) {
            data[i] = other.data[i];
        }
    }

    CustomStack& operator=(const CustomStack& other) {
        if (this != &other) {
            delete[] data;
            capacity = other.capacity;
            topIndex = other.topIndex;
            data = new int[capacity];
            for (int i = 0; i <= topIndex; ++i) {
                data[i] = other.data[i];
            }
        }
        return *this;
    }

    ~CustomStack() {
        delete[] data;
    }

    bool isEmpty() const {
        return topIndex < 0;
    }

    int size() const {
        return topIndex + 1;
    }

    void push(int value) {
        if (topIndex + 1 >= capacity) {
            resize(capacity * 2);
        }
        data[++topIndex] = value;
    }

    int pop() {
        if (isEmpty()) {
            throw std::underflow_error("Cannot pop from an empty stack");
        }
        return data[topIndex--];
    }

    int peek() const {
        if (isEmpty()) {
            throw std::underflow_error("Cannot peek an empty stack");
        }
        return data[topIndex];
    }

    // إرجاع العناصر من القاع إلى القمة ليسهل على الـ UI رسمها
    std::vector<int> getElementsBottomToTop() const {
        std::vector<int> result;
        result.reserve(size());
        for (int i = 0; i <= topIndex; ++i) {
            result.push_back(data[i]);
        }
        return result;
    }
};

class TowerGame {
private:
    int numDisks;
    int moveCount;
    CustomStack rods[3];

    bool isValidRodIndex(int rod) const {
        return rod >= 0 && rod < 3;
    }

public:
    explicit TowerGame(int disks = 3) : numDisks(0), moveCount(0) {
        reset(disks);
    }

    void reset(int disks) {
        if (disks < 1) {
            disks = 1;
        }
        numDisks = disks;
        moveCount = 0;

        for (int i = 0; i < 3; ++i) {
            rods[i] = CustomStack(numDisks);
        }

        // وضع الأقراص على العمود الأول (0) من الأكبر (numDisks) إلى الأصغر (1)
        for (int disk = numDisks; disk >= 1; --disk) {
            rods[0].push(disk);
        }
    }

    bool canMove(int fromRod, int toRod) const {
        if (!isValidRodIndex(fromRod) || !isValidRodIndex(toRod)) {
            return false;
        }
        if (fromRod == toRod) {
            return false;
        }
        if (rods[fromRod].isEmpty()) {
            return false;
        }
        if (rods[toRod].isEmpty()) {
            return true;
        }
        // لا يُسمح بوضع قرص أكبر فوق قرص أصغر
        return rods[fromRod].peek() < rods[toRod].peek();
    }

    bool makeMove(int fromRod, int toRod) {
        if (!canMove(fromRod, toRod)) {
            return false;
        }
        int disk = rods[fromRod].pop();
        rods[toRod].push(disk);
        ++moveCount;
        return true;
    }

    bool isWon() const {
        // الفوز يتحقق بانتقال جميع الأقراص إلى العمود الثالث (2)
        return rods[2].size() == numDisks && numDisks > 0;
    }

    int getMoveCount() const {
        return moveCount;
    }

    int getNumDisks() const {
        return numDisks;
    }

    int getMinMoves() const {
        int minMoves = 1;
        for (int i = 0; i < numDisks; ++i) {
            minMoves *= 2;
        }
        return minMoves - 1;
    }

    std::vector<int> getRodState(int rod) const {
        if (!isValidRodIndex(rod)) {
            return {};
        }
        return rods[rod].getElementsBottomToTop();
    }
};

#endif