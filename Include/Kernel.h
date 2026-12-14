/**
 * @file Include/Kernel.h
 * @author LinhengXilan
 * @version 0.0.0.6
 * @date 2026-12-14
 */

#ifndef KERNEL_H
#define KERNEL_H

#include <Memory.h>

struct KernelBootInfo
{
	MemoryInfo memory;
};

using KernelEntry = int(*)(const KernelBootInfo* bootInfo);


#endif