#include "ArenaAllocator.h"
#include <cstdlib>
#include <algorithm>
#include <stdexcept>
#include <new>

ArenaAllocator::ArenaAllocator(size_t blockSize)
    : _blockSize(blockSize), _dtorList(nullptr)
{
}

ArenaAllocator::~ArenaAllocator()
{
    reset();
    for (auto &block : _blocks)
    {
        std::free(block.data);
    }
}

void *ArenaAllocator::allocateBytes(size_t size, size_t alignment)
{
    // Bump-pointer allocation algorithm

    if (_blocks.empty())
    {
        allocateNewBlock(std::max(size, _blockSize));
    }

    Block &currBlk = _blocks.back();

    size_t unalignedPtr = reinterpret_cast<size_t>(currBlk.data + currBlk.used);
    size_t offset = (alignment - (unalignedPtr % alignment)) % alignment;

    if (currBlk.used + offset + size > currBlk.size)
    {
        allocateNewBlock(std::max(size + offset, _blockSize));
        Block &newBlk = _blocks.back();
        unalignedPtr = reinterpret_cast<size_t>(newBlk.data + newBlk.used);
        offset = (alignment - (unalignedPtr % alignment)) % alignment;
    }

    Block &blkToUse = _blocks.back();
    blkToUse.used += offset;
    void *ptr = blkToUse.data + blkToUse.used;
    blkToUse.used += size;

    return ptr;
}

void ArenaAllocator::allocateNewBlock(size_t minSize)
{
    size_t size = std::max(minSize, _blockSize);
    char *data = static_cast<char *>(std::malloc(size));
    if (!data)
    {
        throw std::bad_alloc();
    }
    _blocks.push_back({data, size, 0});
}

void ArenaAllocator::registerDestructor(void *obj, void (*destroyFn)(void *))
{
    void *nodePtr = allocateBytes(sizeof(DestructorNode), alignof(DestructorNode));
    DestructorNode *node = new (nodePtr) DestructorNode{destroyFn, obj, _dtorList};
    _dtorList = node;
}

void ArenaAllocator::reset()
{
    DestructorNode *current = _dtorList;
    while (current)
    {
        current->destroyFn(current->obj);
        current = current->next;
    }
    _dtorList = nullptr;

    for (auto &block : _blocks)
    {
        block.used = 0;
    }
}