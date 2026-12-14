/**
 * @file Pe.cpp
 * @author LinhengXilan
 * @version 0.0.0.6
 * @date 2026-12-14
 */

#include <Pe.h>
#include <Library/UefiBootServicesTableLib.h>
#include <IndustryStandard/PeImage.h>
#include <File.h>

EFI_STATUS CheckPeImage(IN const VOID* fileBuffer, IN UINTN fileSize, OUT PeImageInfo* info)
{
	if (fileBuffer == NULL || info == NULL)
	{
		return EFI_INVALID_PARAMETER;
	}

	gBS->SetMem(info, sizeof(PeImageInfo), 0);
	info->status = FALSE;

	/* vvv DOS头 vvv */
	if (fileSize < sizeof(EFI_IMAGE_DOS_HEADER))
	{
		info->reason = L"The DOS header is corrupted!";
		return EFI_LOAD_ERROR;
	}

	const EFI_IMAGE_DOS_HEADER* dosHeader = static_cast<const EFI_IMAGE_DOS_HEADER*>(fileBuffer);

	if (dosHeader->e_magic != EFI_IMAGE_DOS_SIGNATURE)
	{
		info->reason = L"The DOS header is corrupted!";
		return EFI_LOAD_ERROR;
	}

	if (dosHeader->e_lfanew == 0 || dosHeader->e_lfanew + sizeof(EFI_IMAGE_NT_HEADERS64) > fileSize)
	{
		info->reason = L"The DOS header is corrupted!";
		return EFI_LOAD_ERROR;
	}

	/* vvv NT头 vvv */
	const EFI_IMAGE_NT_HEADERS64* ntHeaders = reinterpret_cast<const EFI_IMAGE_NT_HEADERS64*>(static_cast<const UINT8*>(fileBuffer) + dosHeader->e_lfanew);

	if (ntHeaders->Signature != EFI_IMAGE_NT_SIGNATURE)
	{
		info->reason = L"The NT header is corrupted!";
		return EFI_UNSUPPORTED;
	}

	if (ntHeaders->FileHeader.Machine != IMAGE_FILE_MACHINE_X64)
	{
		info->reason = L"The file is not an x64 PE image!";
		return EFI_UNSUPPORTED;
	}

	if ((ntHeaders->FileHeader.Characteristics & EFI_IMAGE_FILE_RELOCS_STRIPPED) != 0)
	{
		info->reason = L"The image must be relocatable or position-independent!";
		return EFI_UNSUPPORTED;
	}

	if (ntHeaders->FileHeader.SizeOfOptionalHeader < sizeof(EFI_IMAGE_OPTIONAL_HEADER64))
	{
		info->reason = L"The optional header is corrupted!";
		return EFI_LOAD_ERROR;
	}

	/* vvv 可选头 vvv */
	const EFI_IMAGE_OPTIONAL_HEADER64& optionalHeader = ntHeaders->OptionalHeader;
	if (optionalHeader.Magic != EFI_IMAGE_NT_OPTIONAL_HDR64_MAGIC)
	{
		info->reason = L"The file is not a PE32+ image!";
		return EFI_UNSUPPORTED;
	}

	if (optionalHeader.Subsystem != EFI_IMAGE_SUBSYSTEM_NATIVE)
	{
		info->reason = L"The file is not a valid kernel image!";
		return EFI_UNSUPPORTED;
	}

	if (optionalHeader.SizeOfImage == 0 || optionalHeader.SizeOfImage > MAX_FILE_SIZE)
	{
		info->reason = L"The optional header is corrupted!";
		return EFI_LOAD_ERROR;
	}

	if (optionalHeader.SizeOfHeaders == 0 || optionalHeader.SizeOfHeaders > optionalHeader.SizeOfImage || optionalHeader.SizeOfHeaders > fileSize)
	{
		info->reason = L"The optional header is corrupted!";
		return EFI_LOAD_ERROR;
	}


	if (optionalHeader.SectionAlignment != FILE_ALIGN_SIZE)
	{
		info->reason = L"Unsupported file alignment!";
		return EFI_UNSUPPORTED;
	}

	if (optionalHeader.AddressOfEntryPoint >= optionalHeader.SizeOfImage)
	{
		info->reason = L"The optional header is corrupted!";
		return EFI_LOAD_ERROR;
	}

	/* vvv 节表 vvv */
	UINT32 numOfSections = ntHeaders->FileHeader.NumberOfSections;
	if (numOfSections == 0 || numOfSections > 96)
	{
		info->reason = L"The NT header is corrupted!";
		return EFI_LOAD_ERROR;
	}

	UINT64 sectionOffset = static_cast<UINT64>(dosHeader->e_lfanew) + 4 + sizeof(EFI_IMAGE_FILE_HEADER) + ntHeaders->FileHeader.SizeOfOptionalHeader;
	UINT64 sectionSize = static_cast<UINT64>(numOfSections) * sizeof(EFI_IMAGE_SECTION_HEADER);

	if (sectionOffset + sectionSize > fileSize)
	{
		info->reason = L"The section is corrupted!";
		return EFI_LOAD_ERROR;
	}

	const EFI_IMAGE_SECTION_HEADER* sections = reinterpret_cast<const EFI_IMAGE_SECTION_HEADER*>(static_cast<const UINT8*>(fileBuffer) + sectionOffset);
	for (UINTN i = 0; i < numOfSections; i++)
	{
		const EFI_IMAGE_SECTION_HEADER& section = sections[i];
		UINT64 span = section.Misc.VirtualSize > section.SizeOfRawData ? section.Misc.VirtualSize : section.SizeOfRawData;

		if (section.VirtualAddress + span > optionalHeader.SizeOfImage)
		{
			info->reason = L"The section overflow!";
			return EFI_LOAD_ERROR;
		}

		if (section.SizeOfRawData != 0 && static_cast<UINT64>(section.PointerToRawData) + section.SizeOfRawData > fileSize)
		{
			info->reason = L"The section data is overflow!";
			return EFI_LOAD_ERROR;
		}
	}

	/* vvv 目录项 vvv */
	const UINT32 dirCount = optionalHeader.NumberOfRvaAndSizes;
	if (dirCount > EFI_IMAGE_NUMBER_OF_DIRECTORY_ENTRIES || dirCount <= EFI_IMAGE_DIRECTORY_ENTRY_BASERELOC)
	{
		info->reason = L"Directory entries is corrupted!";
		return EFI_UNSUPPORTED;
	}

	UINT32 importSize = optionalHeader.DataDirectory[EFI_IMAGE_DIRECTORY_ENTRY_IMPORT].Size;
	if (importSize != 0)
	{
		info->reason = L"The file is not a valid kernel image!";
		return EFI_UNSUPPORTED;
	}

	
	UINT32 relocRva = optionalHeader.DataDirectory[EFI_IMAGE_DIRECTORY_ENTRY_BASERELOC].VirtualAddress;
	UINT32 relocSize = optionalHeader.DataDirectory[EFI_IMAGE_DIRECTORY_ENTRY_BASERELOC].Size;
	if (relocSize != 0 && static_cast<UINT64>(relocRva) + relocSize > optionalHeader.SizeOfImage)
	{
		info->reason = L"The reallocation info is corrupted!";
		return EFI_LOAD_ERROR;
	}
	
	info->imageBase = optionalHeader.ImageBase;
	info->imageSize = optionalHeader.SizeOfImage;
	info->relocOffset = relocRva;
	info->relocSize = relocSize;
	info->headerSize = optionalHeader.SizeOfHeaders;
	info->numOfSections = numOfSections;
	info->sectionBase = sections;
	info->entryPoint = ntHeaders->OptionalHeader.AddressOfEntryPoint;
	info->status = TRUE;
	return EFI_SUCCESS;	
}

EFI_STATUS LoadPeImage(IN VOID* fileBuffer, IN OUT PeImageInfo* info, OUT EFI_PHYSICAL_ADDRESS* address)
{
	if (fileBuffer == NULL || info == NULL || address == NULL || info->status == FALSE)
	{
		return EFI_INVALID_PARAMETER;
	}

	EFI_STATUS status = EFI_SUCCESS;
	UINTN pages = (info->imageSize + 0xFFF) / 0x1000;

	EFI_PHYSICAL_ADDRESS baseAddr = 0;
	status = gBS->AllocatePages(AllocateAnyPages, EfiLoaderCode, pages, &baseAddr);
	if (EFI_ERROR(status))
	{
		info->reason = L"Failed to allocate pages for the image!";
		return status;
	}

	const UINT64 delta = baseAddr - info->imageBase;

	gBS->SetMem(reinterpret_cast<VOID*>(baseAddr), info->imageSize, 0); // 清空将要加载的内存区域。

	gBS->CopyMem(reinterpret_cast<VOID*>(baseAddr), fileBuffer, info->headerSize); // 复制头。

	for (UINTN i = 0; i < info->numOfSections; i++)
	{
		const EFI_IMAGE_SECTION_HEADER& section = info->sectionBase[i];
		if (section.SizeOfRawData == 0)
		{
			continue;
		}

		gBS->CopyMem(
			reinterpret_cast<VOID*>(baseAddr + section.VirtualAddress),
			reinterpret_cast<VOID*>(reinterpret_cast<UINTN>(fileBuffer) + section.PointerToRawData),
			section.SizeOfRawData
		);
	}

	/* vvv 重定位 vvv */
	UINT8* start = reinterpret_cast<UINT8*>(baseAddr + info->relocOffset);
	UINT8* end = start + info->relocSize;

	while (start + sizeof(EFI_IMAGE_BASE_RELOCATION) <= end)
	{
		EFI_IMAGE_BASE_RELOCATION* reloc = reinterpret_cast<EFI_IMAGE_BASE_RELOCATION*>(start);

		if (reloc->SizeOfBlock < sizeof(EFI_IMAGE_BASE_RELOCATION) || start + reloc->SizeOfBlock > end)
		{
			gBS->FreePages(baseAddr, pages);
			info->reason = L"The reloc block is corrupted!";
			return EFI_LOAD_ERROR;
		}

		UINTN count = (reloc->SizeOfBlock - sizeof(EFI_IMAGE_BASE_RELOCATION)) / sizeof(UINT16);
		UINT16* entries = reinterpret_cast<UINT16*>(reloc + 1);

		for (UINTN i = 0; i < count; i++)
		{
			UINT8 type = static_cast<UINT8>(entries[i] >> 12);
			UINT16 offset = static_cast<UINT16>(entries[i] & 0x0FFF);

			if (type == EFI_IMAGE_REL_BASED_ABSOLUTE)
			{
				continue;
			}
			if (type != EFI_IMAGE_REL_BASED_DIR64)
			{
				gBS->FreePages(baseAddr, pages);
				info->reason = L"Unsupported relocation type!";
				return EFI_UNSUPPORTED;
			}

			UINT64* fixup = reinterpret_cast<UINT64*>(baseAddr + reloc->VirtualAddress + offset);

			if (static_cast<UINT64>(reloc->VirtualAddress) + offset + sizeof(UINT64) > info->imageSize)
			{
				gBS->FreePages(baseAddr, pages);
				info->reason = L"The reloc entry is outside the image!";
				return EFI_LOAD_ERROR;
			}

			*fixup += delta;
		}

		start += reloc->SizeOfBlock;
	}

	*address = baseAddr;
	info->status = TRUE;
	return EFI_SUCCESS;
}