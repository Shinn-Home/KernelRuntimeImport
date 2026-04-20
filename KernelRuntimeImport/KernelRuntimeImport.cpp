#include "KernelRuntimeImport.h"

#include <intrin.h>
#include <ntimage.h>

PVOID
GetKernelBaseWithoutAPI(
	VOID
	)
{
	static ULONG64 KernelBase = 0;
	if (KernelBase != 0)
	{
		return (PVOID)KernelBase;
	}

	ULONG64 AddrAligned = __readmsr(0xC0000082) & ~(0xFFFull);
	while (AddrAligned > 0)
	{
		PIMAGE_DOS_HEADER Dos = (PIMAGE_DOS_HEADER)AddrAligned;
		if (Dos->e_magic == IMAGE_DOS_SIGNATURE)
		{
			LONG e_lfanew = Dos->e_lfanew;
			if (e_lfanew > 0 && e_lfanew <= 0x1000)
			{
				PIMAGE_NT_HEADERS64 Nt = (PIMAGE_NT_HEADERS64)(AddrAligned + (ULONG64)e_lfanew);
				if (Nt->Signature == IMAGE_NT_SIGNATURE &&
					Nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC &&
					Nt->OptionalHeader.ImageBase == AddrAligned &&
					Nt->OptionalHeader.SizeOfImage != 0)
				{
					KernelBase = AddrAligned;
					return (PVOID)KernelBase;
				}
			}
		}

		AddrAligned -= PAGE_SIZE;
	}

	return NULL;
}

PVOID
GetntoskrnlExportAddressByHash(
	_In_ ULONG FunctionHash
	)
{
	if (FunctionHash == 0)
	{
		return NULL;
	}

	ULONG64 ModuleBase = (ULONG64)GetKernelBaseWithoutAPI();
	if (ModuleBase == NULL)
	{
		return NULL;
	}

	PIMAGE_DOS_HEADER DosHeader = (PIMAGE_DOS_HEADER)ModuleBase;
	PIMAGE_NT_HEADERS NtHeader = (PIMAGE_NT_HEADERS)(ModuleBase + (ULONG)DosHeader->e_lfanew);
	IMAGE_DATA_DIRECTORY ExportDataDirectory = NtHeader->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
	if (ExportDataDirectory.VirtualAddress == 0 ||
		ExportDataDirectory.Size < sizeof(IMAGE_EXPORT_DIRECTORY))
	{
		return NULL;
	}

	PIMAGE_EXPORT_DIRECTORY ExportDirectory = (PIMAGE_EXPORT_DIRECTORY)(ModuleBase + ExportDataDirectory.VirtualAddress);
	PULONG AddressOfFunctions = (PULONG)(ModuleBase + ExportDirectory->AddressOfFunctions);
	PULONG AddressOfNames = (PULONG)(ModuleBase + ExportDirectory->AddressOfNames);
	PUSHORT AddressOfNameOrdinals = (PUSHORT)(ModuleBase + ExportDirectory->AddressOfNameOrdinals);

	for (ULONG i = 0; i < ExportDirectory->NumberOfNames; i++)
	{
		ULONG AddrOfName = AddressOfNames[i];
		PCHAR ExportName = (PCHAR)(ModuleBase + AddrOfName);
		if (KernelRuntimeImport::detail::StringHashConstexpr(ExportName) == FunctionHash)
		{
			USHORT OrdinalIndex = AddressOfNameOrdinals[i];
			return (PVOID)(ModuleBase + AddressOfFunctions[OrdinalIndex]);
		}
	}

	return NULL;
}
