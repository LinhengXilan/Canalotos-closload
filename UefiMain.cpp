/**
 * @file UefiMain.cpp
 * @author LinhengXilan
 * @version 0.0.0.8
 * @date 2026-12-18
 */

#include <Library/UefiApplicationEntryPoint.h>
#include <Library/DebugLib.h>
#include <Library/UefiLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/SimpleFileSystem.h>
#include <File.h>
#include <Pe.h>
#include <Kernel.h>
#include <Memory.h>
#include <Library/MemoryAllocationLib.h>

EFI_STATUS EFIAPI UefiMain(EFI_HANDLE imageHandle, EFI_SYSTEM_TABLE* systemTable)
{
	EFI_STATUS status = EFI_SUCCESS;

    EFI_FILE_PROTOCOL* root = NULL;
    status = OpenBootVolume(imageHandle, &root);
    if (EFI_ERROR(status))
    {
	    Print(L"Failed to OpenBootVolume: %r\n", status);
        return status;
    }
	Print(L"OpenBootVolume.\n");

    /* vvv 读取内核文件 vvv */
    VOID* kernelFile = NULL;
    UINTN kernelSize = 0;
	status = ReadFile(root, L"\\Canalotos\\closkrnl.exe", &kernelFile, &kernelSize);
    if (EFI_ERROR(status))
    {
        Print(L"Failed to ReadFile: %r\n", status);
        return status;
    }
    Print(L"ReadFile.\n");
    Print(L"Kernel file size is %llu bytes\n", kernelSize);

    /* vvv 加载内核 vvv */
    PeImageInfo peImageInfo{};
    status = CheckPeImage(kernelFile, kernelSize, &peImageInfo);
    if (EFI_ERROR(status))
    {
	    Print(L"CheckPeImage: %r (%s)\n", status, peImageInfo.reason);
        return status;
    }

    EFI_PHYSICAL_ADDRESS kernelBase = 0;
    status = LoadPeImage(kernelFile, &peImageInfo, &kernelBase);
    if (EFI_ERROR(status))
    {
	    Print(L"LoadPeImage: %r (%s)\n", status, peImageInfo.reason);
        return status;
    }

    EFI_PHYSICAL_ADDRESS kernelEntryPoint = 0;
    kernelEntryPoint = kernelBase + peImageInfo.entryPoint;
    Print(L"Kernel base=0x%lx entry=0x%lx\n", kernelBase, kernelEntryPoint);

    /* vvv 获取图形信息 vvv */
    GraphicsInfo graphicsInfo{};
    status = GetGraphicsInfo(&graphicsInfo);
    if (EFI_ERROR(status))
    {
        Print(L"Failed to GetGraphicsInfo: %r\n", status);
        return status;
    }

    KernelBootInfo bootInfo{};
    gBS->CopyMem(&bootInfo.graphics, &graphicsInfo, sizeof(GraphicsInfo));

    /* vvv 退出BootServices vvv */
    status = gBS->SetWatchdogTimer(0, 0, 0, NULL);
    if (EFI_ERROR(status))
    {
        Print(L"Failed to SetWatchdogTimer: %r\n", status);
        return status;
    }

    for (UINTN i = 0; i < 10; i++)
    {
		MemoryInfo memoryInfo{};
        status = GetMemoryInfo(&memoryInfo);
        if (EFI_ERROR(status))
        {
            Print(L"Failed to GetMemoryInfo: %r\n", status);
            return status;
        }
        gBS->CopyMem(&bootInfo.memory, &memoryInfo, sizeof(MemoryInfo));
        status = gBS->ExitBootServices(imageHandle, memoryInfo.mapKey);
        if (!EFI_ERROR(status))
        {
            break;
        }
        FreePool(bootInfo.memory.map);
    }

    if (EFI_ERROR(status))
    {
        Print(L"Failed to ExitBootServices: %r\n", status);
        return status;
    }

    /* vvv 跳转至内核 vvv */
    KernelEntry kernelMain = reinterpret_cast<KernelEntry>(kernelEntryPoint);
    INT32 result = kernelMain(&bootInfo);
    (void)result;

    /* vvv 无法到达 vvv */
    gST->RuntimeServices->ResetSystem(EfiResetCold, EFI_SUCCESS, 0, NULL);

    while (true)
    {
        
    }
    return status;
}

VOID EFIAPI ProcessLibraryConstructorList(IN EFI_HANDLE ImageHandle, IN EFI_SYSTEM_TABLE* SystemTable)
{
    EFI_STATUS Status = UefiBootServicesTableLibConstructor(ImageHandle, SystemTable);
    ASSERT_EFI_ERROR(Status);

    // Status = UefiRuntimeServicesTableLibConstructor(ImageHandle, SystemTable);
    // ASSERT_EFI_ERROR(Status);
}

EFI_STATUS EFIAPI ProcessModuleEntryPointList(IN EFI_HANDLE ImageHandle, IN EFI_SYSTEM_TABLE* SystemTable)
{
    return UefiMain(ImageHandle, SystemTable);
}

VOID EFIAPI ProcessLibraryDestructorList(IN EFI_HANDLE ImageHandle, IN EFI_SYSTEM_TABLE* SystemTable)
{

}