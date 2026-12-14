/**
 * @file Include/Memory.h
 * @author LinhengXilan
 * @version 0.0.0.6
 * @date 2026-12-14
 */

#ifndef MEMORY_H
#define MEMORY_H

#include <Uefi.h>

struct MemoryDescriptor
{
	UINT32 Type; ///< 内存区域的类型。
				 ///< EFI_MEMORY_TYPE类型在AllocatePages()函数说明中定义。
	UINT32 Reserved0;
	EFI_PHYSICAL_ADDRESS PhysicalStart; ///< 内存区域中第一个字节的物理地址。\n
										///< PhysicalStart必须对齐到4KB边界，且不得高于0xFFFFFFFFFFFFF000。\n
										///< EFI_PHYSICAL_ADDRESS类型在AllocatePages()函数说明中定义。
	EFI_VIRTUAL_ADDRESS VirtualStart; ///< 内存区域中第一个字节的虚拟地址。\n
									  ///< VirtualStart必须在4KiB边界上对齐，并且不得高于0xFFFFFFFFFFFFF000。
	UINT64 NumberOfPages; ///< 内存区域中4 KiB页的数量。\n
						  ///< NumberOfPages不得为0，也不得为任何表示起始地址（物理或虚拟）高于0xFFFFFFFFFFFFF000的内存页的值。
	UINT64 Attribute; ///< 内存区域的属性，描述该内存区域的能力位掩码，而不一定是该内存区域当前的设置。
	UINT64 Reserved1;
};

struct MemoryInfo
{
	MemoryDescriptor* map;
	UINTN mapSize;
	UINTN mapKey;
	UINTN descSize;
	UINT32 descVersion;
};

/**
 * @brief 获取内存信息。
 * 
 * @param [out] info 内存信息
 * 
 * @retval EFI_INVALID_PARAMETER 函数参数为空。
 * @retval EFI_OUT_OF_RESOURCES  内存不足，无法分配空间。
 */
EFI_STATUS GetMemoryInfo(OUT MemoryInfo* info);

/**
 * @brief 打印内存信息。
 *
 * @param [in] info 内存信息
 */
VOID PrintMemoryInfo(IN const MemoryInfo& info);

#endif