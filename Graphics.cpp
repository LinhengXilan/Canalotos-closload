/**
 * @file Graphics.cpp
 * @author LinhengXilan
 * @version 0.0.0.7
 * @date 2026-12-16
 */

#include <Graphics.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>

EFI_STATUS GetGraphicsInfo(OUT GraphicsInfo* info)
{
	if (info == NULL)
	{
		return EFI_INVALID_PARAMETER;
	}
	gBS->SetMem(info, sizeof(GraphicsInfo), 0);

	EFI_STATUS status = EFI_SUCCESS;
	EFI_GRAPHICS_OUTPUT_PROTOCOL* gop = NULL;
	status = gBS->LocateProtocol(&gEfiGraphicsOutputProtocolGuid, NULL, reinterpret_cast<VOID**>(&gop));
	if (EFI_ERROR(status))
	{
		return status;
	}
	if (gop == NULL || gop->Mode == NULL || gop->Mode->Info == NULL)
	{
		return EFI_NOT_FOUND;
	}

	const EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE* mode = gop->Mode;
	if (mode->FrameBufferBase == 0 || mode->Info->PixelFormat == PixelBltOnly)
	{
		return EFI_UNSUPPORTED;
	}

	info->frameBufferBase = mode->FrameBufferBase;
	info->width = mode->Info->HorizontalResolution;
	info->height = mode->Info->VerticalResolution;
	info->stride = mode->Info->PixelsPerScanLine;
	info->format = mode->Info->PixelFormat;

	return EFI_SUCCESS;
}

VOID PrintGraphicsInfo(IN const GraphicsInfo& info)
{
	Print(L"FrameBufferBase: 0x%llx\n", info.frameBufferBase);
	Print(L"HorizontalResolution: %d\n", info.width);
	Print(L"VerticalResolution: %d\n", info.height);
	Print(L"PixelsPerScanLine: %d\n", info.stride);
	Print(L"PixelFormat: 0x%llx\n", info.format);
}