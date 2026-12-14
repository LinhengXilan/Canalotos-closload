/**
 * @file Memory.cpp
 * @author LinhengXilan
 * @version 0.0.0.6
 * @date 2026-12-14
 */

#include <Memory.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/UefiLib.h>

EFI_STATUS GetMemoryInfo(OUT MemoryInfo* info)
{
	if (info == NULL)
	{
		return EFI_INVALID_PARAMETER;
	}
	gBS->SetMem(info, sizeof(MemoryInfo), 0);

	/* vvv 获取内存信息大小 vvv */
	EFI_STATUS status = EFI_SUCCESS;
	UINTN mapSize = 0;
	UINTN mapKey = 0;
	UINTN descSize = 0;
	UINT32 descVersion = 0;
	status = gBS->GetMemoryMap(&mapSize, NULL, &mapKey, &descSize, &descVersion);
	if (status != EFI_BUFFER_TOO_SMALL)
	{
		return status;
	}
	mapSize += 4 * descSize;

	EFI_MEMORY_DESCRIPTOR* map = static_cast<EFI_MEMORY_DESCRIPTOR*>(AllocatePool(mapSize));
	if (map == NULL)
	{
		return EFI_OUT_OF_RESOURCES;
	}

	/* vvv 获取内存信息 vvv */
	status = gBS->GetMemoryMap(&mapSize, map, &mapKey, &descSize, &descVersion);
	if (EFI_ERROR(status))
	{
		FreePool(map);
		return status;
	}
	info->map = reinterpret_cast<MemoryDescriptor*>(map);
	info->mapSize = mapSize;
	info->mapKey = mapKey;
	info->descSize = descSize;
	info->descVersion = descVersion;

	return EFI_SUCCESS;
}

VOID PrintMemoryInfo(const MemoryInfo& info)
{
	Print(L"MemoryInfo\n");
	Print(L"   descVersion: %d\n", info.descVersion);
	Print(L"   descSize: 0x%llx\n", info.descSize);
	Print(L"   mapKey: 0x%llx\n", info.mapKey);
	Print(L"   mapSize: 0x%llx\n", info.mapSize);
	Print(L"       Type   PhysicalStart     NumberOfPages Attribute");
	Print(L"                   Type     PhysicalStart       NumberOfPages Attribute\n");
	for (UINTN i = 0; i < info.mapSize / info.descSize; i++)
	{
		Print(L"%3d  ", i);
		Print(L"  0x%x    ", info.map[i].Type);
		Print(L"0x%012llx    ", info.map[i].PhysicalStart);
		Print(L"0x%08llx    ", info.map[i].NumberOfPages);
		Print(L"0x%016llx", info.map[i].Attribute);
		if (i % 2)
		{
			Print(L"  ");
		}
		else
		{
			Print(L"\n");
		}
	}
}