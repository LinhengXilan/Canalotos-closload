/**
 * @file Include/Graphics.h
 * @author LinhengXilan
 * @version 0.0.0.7
 * @date 2026-12-16
 */

#ifndef GRAPHICS_H
#define GRAPHICS_H

#include <Uefi.h>
#include <Protocol/GraphicsOutput.h>

struct GraphicsInfo
{
	EFI_PHYSICAL_ADDRESS frameBufferBase;
	UINT32 width;
	UINT32 height;
	UINT32 stride;
	EFI_GRAPHICS_PIXEL_FORMAT format;
};

/**
 * @brief 获取图形信息。
 * 
 * @param [out] info GraphicsInfo
 */
EFI_STATUS GetGraphicsInfo(OUT GraphicsInfo* info);

/**
 * @brief 打印图形信息。
 * 
 * @param [in] info GraphicsInfo
 */
VOID PrintGraphicsInfo(IN const GraphicsInfo& info);

#endif