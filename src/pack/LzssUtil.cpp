#include "core/stdafx.h"
#include "LzssUtil.h"
#include "../core/memory.h"
#include <cstring>

namespace Pbg
{

namespace
{
enum
{
    IndexBits = 13,
    LengthBits = 4,
    WindowSize = 1 << IndexBits,
    WindowMask = WindowSize - 1,
    Threshold = (1 + IndexBits + LengthBits) / 9,
    LookAhead = (1 << LengthBits) + Threshold,
    Root = WindowSize,
    Nil = 0
};

struct Node
{
    int parent;
    int smaller;
    int larger;
};

BYTE window[WindowSize];
Node tree[WindowSize + 1];

void InitNodes();
void InitTree(int pos);
int AddString(int pos, int *matchPos);
void DeleteString(int pos);
void ReplaceNode(int oldNode, int newNode);
void ContractNode(int oldNode, int newNode);
int FindNextNode(int pos);
}

#define NEXT_INPUT()                                                           \
    if (input - src >= size)                                                   \
        ch = -1;                                                               \
    else                                                                       \
    {                                                                          \
        ch = *input;                                                           \
        ++input;                                                               \
    }

BYTE *Encode(const BYTE *src, int size, int *compressedSize)
{
    BYTE mask = 0x80;
    int value = 0;
    unsigned bit;
    int sum = 0;
    BYTE *data = ALLOCATE(BYTE, size * 2);

    if (!data)
    {
        return nullptr;
    }

    const BYTE *input = src;
    BYTE *output = data;
    *compressedSize = 0;

#define ADVANCE_OUTPUT()                                                       \
    mask >>= 1;                                                                \
    if (!mask)                                                                 \
    {                                                                          \
        *output++ = BYTE(value);                                               \
        sum += value;                                                          \
        value = 0;                                                             \
        mask = 0x80;                                                           \
    }

#define PUT_BITS(bits, data)                                                   \
    bit = 1u << ((bits)-1);                                                    \
    while (bit)                                                                \
    {                                                                          \
        if (bit & (data))                                                      \
            value |= mask;                                                     \
        ADVANCE_OUTPUT()                                                       \
        bit >>= 1;                                                             \
    }

    InitNodes();
    int current = 1;
    int i, ch;

    for (i = 0; i < LookAhead; ++i)
    {
        NEXT_INPUT();

        if (ch == -1)
        {
            break;
        }

        window[current + i] = BYTE(ch);
    }

    int remaining = i;
    InitTree(current);
    int length = 0;
    int match = 0;

    while (remaining > 0)
    {
        if (length > remaining)
        {
            length = remaining;
        }

        int count;

        if (length <= Threshold)
        {
            count = 1;
            value |= mask;
            ADVANCE_OUTPUT()
            PUT_BITS(8, window[current])
        }
        else
        {
            ADVANCE_OUTPUT()
            PUT_BITS(IndexBits, match)
            PUT_BITS(LengthBits, length - Threshold - 1)
            count = length;
        }
        for (i = 0; i < count; ++i)
        {
            DeleteString((current + LookAhead) & WindowMask);
            NEXT_INPUT();

            if (ch == -1)
            {
                --remaining;
            }
            else
            {
                window[(current + LookAhead) & WindowMask] = BYTE(ch);
            }

            current = (current + 1) & WindowMask;

            if (remaining)
            {
                length = AddString(current, &match);
            }
        }
    }

    ADVANCE_OUTPUT()
    PUT_BITS(IndexBits, Nil)
    *compressedSize = int(output - data);
    return data;
}

#undef NEXT_INPUT
#undef ADVANCE_OUTPUT
#undef PUT_BITS

#define INPUT_BYTE()                                                           \
    if (mask == 0x80)                                                          \
    {                                                                          \
        value = *input;                                                        \
        if (input - src >= inputSize)                                          \
            value = 0;                                                         \
        else                                                                   \
            ++input;                                                           \
    }

#define ADVANCE_INPUT()                                                        \
    mask >>= 1;                                                                \
    if (!mask)                                                                 \
    mask = 0x80

#define GET_BITS(bits)                                                         \
    bit = 1u << ((bits)-1);                                                    \
    result = 0;                                                                \
    while (bit)                                                                \
    {                                                                          \
        INPUT_BYTE()                                                           \
        if (mask & value)                                                      \
            result |= bit;                                                     \
        bit >>= 1;                                                             \
        ADVANCE_INPUT();                                                       \
    }

BYTE *Decode(const BYTE *src, int size, BYTE *dest, int originalSize)
{
    BYTE mask = 0x80;
    int value = 0;
    unsigned bit;
    int result;
    int inputSize = size;

    if (!dest)
    {
        dest = ALLOCATE(BYTE, originalSize);

        if (!dest)
        {
            return nullptr;
        }
    }

    const BYTE *input = src;
    BYTE *output = dest;
    int current = 1;

    for (;;)
    {
        INPUT_BYTE()
        result = mask & value;
        ADVANCE_INPUT();

        if (result)
        {
            GET_BITS(8)
            *output++ = BYTE(result);
            window[current] = BYTE(result);
            current = (current + 1) & WindowMask;
        }
        else
        {
            GET_BITS(IndexBits)
            int match = result;

            if (match == Nil)
            {
                break;
            }

            GET_BITS(LengthBits)
            int length = result + Threshold;

            for (int i = 0; i <= length; ++i)
            {
                int ch = window[(match + i) & WindowMask];
                *output++ = BYTE(ch);
                window[current] = BYTE(ch);
                current = (current + 1) & WindowMask;
            }
        }
    }

    return dest;
}

#undef INPUT_BYTE
#undef ADVANCE_INPUT
#undef GET_BITS

namespace
{

void InitNodes()
{
    memset(window, 0, sizeof(window));
    memset(tree, 0, sizeof(tree));
}

void InitTree(int pos)
{
    tree[Root].larger = pos;
    tree[pos].parent = Root;
    tree[pos].larger = Nil;
    tree[pos].smaller = Nil;
}

void ContractNode(int oldNode, int newNode)
{
    tree[newNode].parent = tree[oldNode].parent;

    if (tree[tree[oldNode].parent].larger == oldNode)
    {
        tree[tree[oldNode].parent].larger = newNode;
    }
    else
    {
        tree[tree[oldNode].parent].smaller = newNode;
    }

    tree[oldNode].parent = Nil;
}

int FindNextNode(int pos)
{
    int next = tree[pos].smaller;

    while (tree[next].larger != Nil)
    {
        next = tree[next].larger;
    }

    return next;
}

void ReplaceNode(int oldNode, int newNode)
{
    int parent = tree[oldNode].parent;

    if (tree[parent].smaller == oldNode)
    {
        tree[parent].smaller = newNode;
    }
    else
    {
        tree[parent].larger = newNode;
    }

    tree[newNode] = tree[oldNode];
    tree[tree[newNode].smaller].parent = newNode;
    tree[tree[newNode].larger].parent = newNode;
    tree[oldNode].parent = Nil;
}

void DeleteString(int pos)
{
    if (tree[pos].parent == Nil)
    {
        return;
    }
    if (tree[pos].larger == Nil)
    {
        ContractNode(pos, tree[pos].smaller);
    }
    else if (tree[pos].smaller == Nil)
    {
        ContractNode(pos, tree[pos].larger);
    }
    else
    {
        int next = FindNextNode(pos);
        DeleteString(next);
        ReplaceNode(pos, next);
    }
}

int AddString(int pos, int *matchPos)
{
    int delta = 0;

    if (pos == Nil)
    {
        return 0;
    }

    int node = tree[Root].larger;
    int best = 0;

    for (;;)
    {
        int i;

        for (i = 0; i < LookAhead; ++i)
        {
            delta = window[(pos + i) & WindowMask] -
                    window[(node + i) & WindowMask];
            if (delta)
            {
                break;
            }
        }
        if (i >= best)
        {
            best = i;
            *matchPos = node;

            if (best >= LookAhead)
            {
                ReplaceNode(node, pos);
                return best;
            }
        }

        int *child;

        if (delta >= 0)
        {
            child = &tree[node].larger;
        }
        else
        {
            child = &tree[node].smaller;
        }
        if (*child == Nil)
        {
            *child = pos;
            tree[pos].parent = node;
            tree[pos].larger = Nil;
            tree[pos].smaller = Nil;
            return best;
        }

        node = *child;
    }
}

}

}
