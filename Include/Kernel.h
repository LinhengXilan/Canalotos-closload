/**
 * @file Include/Kernel.h
 * @author LinhengXilan
 * @version 0.0.0.7
 * @date 2026-12-16
 */

#ifndef KERNEL_H
#define KERNEL_H

#include <Memory.h>
#include <Graphics.h>

struct KernelBootInfo
{
	MemoryInfo memory;
	GraphicsInfo graphics;
};

using KernelEntry = int(*)(const KernelBootInfo* bootInfo);


#endif