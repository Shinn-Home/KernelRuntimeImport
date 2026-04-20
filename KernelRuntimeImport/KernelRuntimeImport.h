#pragma once

#include <ntifs.h>

namespace KernelRuntimeImport
{
namespace detail
{
	constexpr ULONG StringHashMix(
		_In_ ULONG Hash,
		_In_ UCHAR Value
		)
	{
		return static_cast<ULONG>(
			(static_cast<ULONGLONG>(Hash ^ Value) * 16777619ull) & 0xffffffffull);
	}

	constexpr ULONG StringHashConstexpr(
		_In_z_ const char* String,
		_In_ ULONG Hash = 215251764ul
		)
	{
		return (*String == '\0')
			? Hash
			: StringHashConstexpr(
				String + 1,
				StringHashMix(Hash, static_cast<UCHAR>(*String)));
	}

	template <SIZE_T N>
	constexpr ULONG StringHashLiteral(
		_In_ const char(&String)[N]
		)
	{
		return StringHashConstexpr(String);
	}
}
}

#define STRING_HASH(x) (KernelRuntimeImport::detail::StringHashLiteral(x))
#define ROUTINE_TYPE(ReturnType, ...) ReturnType (NTAPI*)(__VA_ARGS__)
#define CALL_ROUTINE(FuncAddr, RoutineType, ...) (reinterpret_cast<RoutineType>(FuncAddr)(__VA_ARGS__))

PVOID
GetKernelBaseWithoutAPI(
	VOID
	);

PVOID
GetntoskrnlExportAddressByHash(
	_In_ ULONG FunctionHash
	);
