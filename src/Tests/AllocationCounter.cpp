/*
  ==============================================================================

    AllocationCounter.cpp
    Created: 19 Aug 2026
    Author:  projektor-music

  ==============================================================================
*/

#include "AllocationCounter.h"

#include <cstdlib>
#include <new>

//==============================================================================

/**
    Counts one allocation if a ScopedCounter is active, then allocates.

    Throws std::bad_alloc on failure rather than returning nullptr, because that is what the
    throwing forms of operator new are required to do.
*/
static void* countedAllocate(std::size_t size)
{
    if (AllocationCounting::enabled.load(std::memory_order_relaxed))
        AllocationCounting::count.fetch_add(1, std::memory_order_relaxed);

    // malloc is permitted to return nullptr for a zero-sized request, but operator new must
    // return a distinct non-null pointer, so ask for one byte instead.
    if (void* pointer = std::malloc(size == 0 ? 1 : size))
        return pointer;

    throw std::bad_alloc();
}

// Replacing the global operator new/delete is image-wide at link time, which is exactly why this
// lives in src/Tests/: CMakeLists.txt excludes that folder from the Addictive target, so these
// definitions reach Addictive_Tests and can never be compiled into the shipping VST3 or
// Standalone binary.
//
// All six unaligned forms are replaced together on purpose. Replacing only the scalar pair would
// let MSVC pair a replaced new with a non-replaced delete -- notably the sized delete, which the
// compiler emits in preference to the unsized one wherever it knows the type's size, and the
// array forms, which are separate operators rather than wrappers around the scalar ones.

void* operator new (std::size_t size) { return countedAllocate(size); }
void* operator new[] (std::size_t size) { return countedAllocate(size); }

void operator delete (void* pointer) noexcept { std::free(pointer); }
void operator delete[] (void* pointer) noexcept { std::free(pointer); }
void operator delete (void* pointer, std::size_t) noexcept { std::free(pointer); }
void operator delete[] (void* pointer, std::size_t) noexcept { std::free(pointer); }

#ifdef _MSC_VER

/**
    Counts one allocation if a ScopedCounter is active, then allocates with the given alignment.

    Separate from countedAllocate() because an over-aligned block has to be released through
    _aligned_free(), so the two families cannot share an allocator.
*/
static void* countedAlignedAllocate(std::size_t size, std::align_val_t alignment)
{
    if (AllocationCounting::enabled.load(std::memory_order_relaxed))
        AllocationCounting::count.fetch_add(1, std::memory_order_relaxed);

    if (void* pointer = _aligned_malloc(size == 0 ? 1 : size, static_cast<std::size_t>(alignment)))
        return pointer;

    throw std::bad_alloc();
}

// The over-aligned forms, so a type with an alignas -- juce::dsp::SIMDRegister, for one -- is
// counted rather than slipping past the guard and letting a test claim zero allocations while one
// happened. MSVC-only because _aligned_malloc/_aligned_free are its spelling of this pair; on any
// other toolchain these operators keep their default implementations and over-aligned allocations
// go uncounted. That is a blind spot rather than a bug, and this project builds MSVC-only.

void* operator new (std::size_t size, std::align_val_t alignment) { return countedAlignedAllocate(size, alignment); }
void* operator new[] (std::size_t size, std::align_val_t alignment) { return countedAlignedAllocate(size, alignment); }

void operator delete (void* pointer, std::align_val_t) noexcept { _aligned_free(pointer); }
void operator delete[] (void* pointer, std::align_val_t) noexcept { _aligned_free(pointer); }
void operator delete (void* pointer, std::size_t, std::align_val_t) noexcept { _aligned_free(pointer); }
void operator delete[] (void* pointer, std::size_t, std::align_val_t) noexcept { _aligned_free(pointer); }

#endif
