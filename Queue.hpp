#ifndef QUEUE_HPP
#define QUEUE_HPP

#include <iostream>

class Queue {
private:
    int* data;
    int capacity;
    int frontIndex;
    int rearIndex;
    int count;

    void resize() {
        int newCapacity = capacity * 2;
        int* newData = new int[newCapacity];
        for (int i = 0; i < count; i++) {
            newData[i] = data[(frontIndex + i) % capacity];
        }
        delete[] data;
        data = newData;
        capacity = newCapacity;
        frontIndex = 0;
        rearIndex = count;
    }

public:
    Queue(int cap = 10) {
        capacity = cap;
        data = new int[capacity];
        frontIndex = 0;
        rearIndex = 0;
        count = 0;
    }

    ~Queue() {
        delete[] data;
    }

    void push(int item) {
        if (count == capacity) {
            resize();
        }
        data[rearIndex] = item;
        rearIndex = (rearIndex + 1) % capacity;
        count++;
    }

    void pop() {
        if (isEmpty()) return;
        frontIndex = (frontIndex + 1) % capacity;
        count--;
    }

    int front() const {
        return data[frontIndex];
    }

    bool isEmpty() const {
        return count == 0;
    }

    int size() const {
        return count;
    }
};

#endif