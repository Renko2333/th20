#pragma once
#include <type_traits>

enum class StoneSlot {
    STONE_MAIN, STONE_NORMAL, STONE_FOCUSED, STONE_ATTACK, COUNT
};

enum class StoneType {
    STONE_RED, STONE_RED2, STONE_BLUE, STONE_BLUE2, STONE_YELLOW, STONE_YELLOW2,
    STONE_GREEN, STONE_GREEN2, STONE_COMMON, COUNT
};

enum class CharacterType { REIMU, MARISA, COUNT };

class StoneIterator {
    int index;
public:
    StoneIterator(int i) : index(i) {}
    int operator*() const { return index; }
    StoneIterator &operator++() { ++index; return *this; }
    bool operator!=(const StoneIterator &other) const { return index != other.index; }
};

template<class T> requires std::is_enum_v<T>
inline StoneIterator begin(T) { return StoneIterator(0); }

template<class T> requires std::is_enum_v<T>
inline StoneIterator end(T) { return StoneIterator(int(T::COUNT)); }
