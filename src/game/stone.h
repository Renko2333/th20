#pragma once

enum StoneSlot {
    STONE_MAIN, STONE_NORMAL, STONE_FOCUSED, STONE_ATTACK, STONE_SLOT_COUNT
};

enum StoneType {
    STONE_RED, STONE_RED2, STONE_BLUE, STONE_BLUE2, STONE_YELLOW, STONE_YELLOW2,
    STONE_GREEN, STONE_GREEN2, STONE_COMMON, STONE_TYPE_COUNT
};

// STONE_COMMON is available only in the other three slots.
constexpr int MAIN_STONE_COUNT = STONE_COMMON;

enum StoneColor : unsigned {
    STONE_COLOR_RED, STONE_COLOR_BLUE, STONE_COLOR_YELLOW, STONE_COLOR_GREEN
};

constexpr int STONE_COLOR_COUNT = STONE_COLOR_GREEN + 1;
constexpr int STONE_RANK_COUNT = 5;

enum CharacterType { REIMU, MARISA, CHARACTER_COUNT };

template<class T> constexpr int enumCount = 0;
template<> constexpr int enumCount<StoneSlot> = STONE_SLOT_COUNT;
template<> constexpr int enumCount<StoneType> = STONE_TYPE_COUNT;
template<> constexpr int enumCount<CharacterType> = CHARACTER_COUNT;

template<class T>
class StoneIterator {
    int index;
public:
    StoneIterator(int i) : index(i) {}
    T operator*() const { return T(index); }
    StoneIterator &operator++() { ++index; return *this; }
    bool operator!=(const StoneIterator &other) const { return index != other.index; }
};

template<class T> requires (enumCount<T> > 0)
inline StoneIterator<T> begin(T) { return StoneIterator<T>(0); }

template<class T> requires (enumCount<T> > 0)
inline StoneIterator<T> end(T) { return StoneIterator<T>(enumCount<T>); }
