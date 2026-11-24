#pragma once

#include "details/BasicSharedPtr.h"

/**
 * Defines the bitwise operators for an enum class that is used as a flags enum.
 */
#define CZ_DEFINE_ENUM_FLAGS_OPERATORS(Enum)                             \
	constexpr Enum operator|(Enum a, Enum b) noexcept                    \
	{                                                                    \
		using U = std::underlying_type_t<Enum>;                          \
		return static_cast<Enum>(static_cast<U>(a) | static_cast<U>(b)); \
	}                                                                    \
                                                                         \
	constexpr Enum operator&(Enum a, Enum b) noexcept                    \
	{                                                                    \
		using U = std::underlying_type_t<Enum>;                          \
		return static_cast<Enum>(static_cast<U>(a) & static_cast<U>(b)); \
	}                                                                    \
                                                                         \
	constexpr Enum& operator|=(Enum& a, Enum b) noexcept                 \
	{                                                                    \
		a = a | b;                                                       \
		return a;                                                        \
	}                                                                    \
                                                                         \
	constexpr Enum& operator&=(Enum& a, Enum b) noexcept                 \
	{                                                                    \
		a = a & b;                                                       \
		return a;                                                        \
	}                                                                    \
                                                                         \
	constexpr Enum operator~(Enum a) noexcept                            \
	{                                                                    \
		using U = std::underlying_type_t<Enum>;                          \
		a = static_cast<Enum>(~static_cast<U>(a));                       \
		return a;                                                        \
	}                                                                    \
                                                                         \
	constexpr bool any(Enum mask) noexcept                               \
	{                                                                    \
		using U = std::underlying_type_t<Enum>;                          \
		return static_cast<U>(mask) != 0;                                \
	}                                                                    \
	                                                                     \
	constexpr bool has(Enum value, Enum flags) noexcept                  \
	{                                                                    \
		return any(value & flags);                                       \
	}


namespace cz
{

/**
 * Utility template that is always false, but depends on a type. This is useful for static_asserts in templates, where you want to
 * fail the compilation if a certain condition is met, but only for certain types.
 */
template <typename T>
struct always_false : std::false_type {};


/**
 * Helper that allows searching a container of smart pointers of T by a raw pointer
 *
 * See: https://stackoverflow.com/questions/18939882/raw-pointer-lookup-for-sets-of-unique-ptrs
 */
template<class T>
struct pointer_comp
{
	typedef std::true_type is_transparent;

	// helper does some magic in order to reduce the number of
	// pairs of types we need to know how to compare: it turns
	// everything into a pointer, and then uses `std::less<T*>`
	// to do the comparison:
	struct helper
	{
		T* ptr;
		helper()
			: ptr(nullptr)
		{
		}

		helper(helper const&) = default;

		helper(T* p)
			: ptr(p)
		{
		}

		template <class U>
		helper(std::shared_ptr<U> const& sp)
			: ptr(sp.get())
		{
		}

		template <class U, class... Ts>
		helper(std::unique_ptr<U, Ts...> const& up)
			: ptr(up.get())
		{
		}

		template<class U, bool MT>
		helper(details::BasicSharedPtr<U, MT> const& sp)
			: ptr(sp.get())
		{
		}

		// && optional: enforces rvalue use only
		bool operator<(helper o) const
		{
			return std::less<T*>()(ptr, o.ptr);
		}
	};

	// without helper, we would need 2^n different overloads, where
	// n is the number of types we want to support (so, 8 with
	// raw pointers, unique pointers, and shared pointers).  That
	// seems silly:
	// && helps enforce rvalue use only
	bool operator()(helper const&& lhs, helper const&& rhs) const
	{
		return lhs < rhs;
	}
};


/**
 * Wrapper for std::aligned_alloc, because MSVC doesn't support it
 * If the platform supports, it calls std::aligned_alloc, if not then calls whatever the platform provides
 *
 * WARNING: `alignedFree` MUST be used to free the memory. Don't try to deallocate with something else (e.g: free or delete)
 *
 * \param alignment
 *		What should be the alignment of the allocated memory
 * \param size
 *		Minimum size required.
 *		Note that depending on the platform, the actual allocated size can be larger.
 * \param adjustedSize
 *		If not nulled and `size` had to be adjusted to satisfy requirements (e.g, the `std::aligned_alloc` requirements),
 *		then on exit this will contain the adjusted size. This can be useful information for the caller, if it is allocating
 *		memory for a container and the adjusted size will be the actual new capacity of the container.
 */
void* alignedAlloc(size_t alignment, size_t size, size_t* adjustedSize = nullptr);

/**
 * Counterpart to alignedAlloc.
 */
void alignedFree(void* ptr);

template<typename What>
constexpr bool isOneOf(What&& what)
{
	return false;
}

/**
 * Given a value and a list of possible values, checks if the value is equal to any of the possible values.
 */
template <typename What, typename First, typename... Rest>
constexpr inline bool isOneOf(What&& what, First&& first, Rest&&... rest)
{
	return what == first || isOneOf(std::forward<What>(what), std::forward<Rest>(rest)...);
}


}

