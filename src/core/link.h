#pragma once
#include <functional>

template<class T> class LinkListInf;
template<class T> class LinkIteratorInf;

// The node belongs to the object. Moving it between lists does not allocate.
template<class T>
class LinkInf {
    T data;
    LinkInf *next = nullptr;
    LinkInf *prev = nullptr;
    LinkListInf<T> *list = nullptr;
    LinkIteratorInf<T> *iterator = nullptr;

public:
    LinkInf() noexcept : data() {}
    LinkInf(T value) : data(value) {}

    void InitData(T value) {
        data = value;
        prev = nullptr;
        next = nullptr;
        list = nullptr;
        iterator = nullptr;
    }
    T getData() { return data; }
    T &Data() { return data; }
    T &operator*() { return Data(); }
    LinkInf *Next() { return next; }
    LinkInf *getLast() {
        auto item = this;
        while (item->Next())
            item = item->Next();
        return item;
    }
    void InsertTail(LinkInf *item) { getLast()->InsertAfter(item); }
    void InitLinks() {
        prev = nullptr;
        next = nullptr;
        list = nullptr;
        iterator = nullptr;
    }
    LinkInf *getPrev() { return prev; }
    LinkListInf<T> *GetList() { return list; }
    void setList(LinkListInf<T> *owner) { list = owner; }
    void setIterator(LinkIteratorInf<T> *it) { iterator = it; }

    void InsertAfter(LinkInf *item) {
        if (next) {
            item->next = next;
            next->prev = item;
        }
        next = item;
        item->list = list;
        item->prev = this;
    }

    void InsertBefore(LinkInf *item) {
        if (prev) {
            item->prev = prev;
            prev->next = item;
        }
        item->list = list;
        item->next = this;
        prev = item;
    }

    LinkInf *Find(T value) {
        LinkInf *p = this;
        while (p) {
            if (p->getData() == value)
                return p;
            p = p->Next();
        }
        return nullptr;
    }
    LinkInf *Find(std::function<bool(LinkInf &)> match) {
        LinkInf *item = this;
        while (item) {
            if (match(*item))
                return item;
            item = item->Next();
        }
        return nullptr;
    }
    LinkIteratorInf<T> begin() {
        return !getData() ? LinkIteratorInf<T>(nullptr, nullptr) : LinkIteratorInf<T>(this, Next());
    }
    LinkIteratorInf<T> *end() { return nullptr; }

    void Cut() {
        if (list)
            list->Cut(this);
        else
            CutLink();
    }

    void CutLink() {
        if (iterator) {
            if (iterator->current == this)
                iterator->current = nullptr;
            if (iterator->next == this && iterator->next) {
                iterator->next = next;
                if (iterator->next)
                    iterator->next->setIterator(iterator);
            }
            iterator = nullptr;
        }
        if (next)
            next->prev = prev;
        if (prev)
            prev->next = next;
        next = nullptr;
        prev = nullptr;
        list = nullptr;
    }
};

template<class T>
class LinkIteratorInf {
    friend class LinkInf<T>;
    LinkInf<T> *current;
    LinkInf<T> *next;

public:
    LinkIteratorInf(LinkInf<T> *first, LinkInf<T> *following) noexcept
        : current(first), next(following) {
        if (current)
            current->setIterator(this);
        next = first ? first->Next() : nullptr;
        if (next)
            next->setIterator(this);
    }

    ~LinkIteratorInf() {
        if (current)
            current->setIterator(nullptr);
        if (next)
            next->setIterator(nullptr);
    }

    LinkInf<T> *operator*() { return current; }
    bool operator!=(const LinkIteratorInf *end) {
        return end ? current != end->current : current != nullptr;
    }

    LinkIteratorInf &operator++() {
        if (current)
            current->setIterator(nullptr);
        current = next;
        next = current;
        if (next) {
            next = current->Next();
            if (next)
                next->setIterator(this);
        }
        return *this;
    }
};

template<class T>
class LinkListInf {
    LinkInf<T> head;
    LinkInf<T> *tail = &head;

public:
    LinkListInf() noexcept { tail = &head; }
    void Init(T value) { head.InitData(value); tail = &head; }
    T Owner() { return head.getData(); }
    LinkInf<T> *getTop() { return head.Next(); }
    LinkIteratorInf<T> begin() { return LinkIteratorInf<T>(head.Next(), nullptr); }
    LinkIteratorInf<T> *end() { return nullptr; }

    void Insert(LinkInf<T> *item) {
        tail->InsertAfter(item);
        item->setList(this);
        tail = item;
    }

    void InsertFirst(LinkInf<T> *item) {
        head.InsertAfter(item);
        item->setList(this);
        if (tail == &head)
            tail = item;
    }

    void Cut(LinkInf<T> *item) {
        if (tail == item)
            tail = item->getPrev();
        item->CutLink();
    }

    LinkInf<T> *Find(T value) { return head.Find(value); }
    LinkInf<T> *Find(std::function<bool(LinkInf<T> &)> match) {
        return head.Next() ? head.Next()->Find(match) : nullptr;
    }
};
