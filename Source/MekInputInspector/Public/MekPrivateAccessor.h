#pragma once

// Private member accessor using the "template friend exploit" — a well-known
// C++ technique (documented since ~2010) for accessing private members in
// contexts where no public API exists (e.g. UEnhancedPlayerInput::AppliedInputContexts).
//
// Usage:
//   DEFINE_PRIVATE_ACCESSOR_VARIABLE(AccessorName, ClassName, MemberType, MemberName);
//   auto* ptr = &PRIVATE_ACCESS_PTR(instance, AccessorName);

template <typename Tag, typename Tag::Type Value>
struct FMekPrivateAccessor
{
	friend typename Tag::Type GetPrivateMember(Tag) { return Value; }
};

#define DEFINE_PRIVATE_ACCESSOR_VARIABLE(AccessorName, ClassName, MemberType, MemberName) \
	struct AccessorName \
	{ \
		using Type = MemberType ClassName::*; \
		friend Type GetPrivateMember(AccessorName); \
	}; \
	template struct FMekPrivateAccessor<AccessorName, &ClassName::MemberName>;

#define PRIVATE_ACCESS_PTR(Instance, AccessorName) \
	((Instance)->*GetPrivateMember(AccessorName{}))
