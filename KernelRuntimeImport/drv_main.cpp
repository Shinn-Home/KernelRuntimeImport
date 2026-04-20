#include "KernelRuntimeImport.h"

EXTERN_C
NTSTATUS
DriverEntry(
	PDRIVER_OBJECT DrvObj,
	PUNICODE_STRING RegPath
	)
{
	UNREFERENCED_PARAMETER(DrvObj);
	UNREFERENCED_PARAMETER(RegPath);

	constexpr ULONG MmGetPhysicalAddressHash = STRING_HASH("MmGetPhysicalAddress");
	PVOID MmGetPhysicalAddressAddr = GetntoskrnlExportAddressByHash(MmGetPhysicalAddressHash);
	if (MmGetPhysicalAddressAddr == nullptr)
	{
		DbgBreakPoint();
		return STATUS_PROCEDURE_NOT_FOUND;
	}

	ULONG Num = 0x12345678;
	PHYSICAL_ADDRESS PhyAddr = CALL_ROUTINE(
		MmGetPhysicalAddressAddr,
		ROUTINE_TYPE(PHYSICAL_ADDRESS, _In_ PVOID),
		&Num);
	UNREFERENCED_PARAMETER(PhyAddr);

	return STATUS_UNSUCCESSFUL;
}
