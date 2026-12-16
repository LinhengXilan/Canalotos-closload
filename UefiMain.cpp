/**
 * @file UefiMain.cpp
 * @author LinhengXilan
 * @version 0.0.0.7
 * @date 2026-12-16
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

EFI_STATUS EFIAPI UefiMain(EFI_HANDLE imageHandle, EFI_SYSTEM_TABLE* systemTable)
{
	EFI_STATUS status = EFI_SUCCESS;

    EFI_FILE_PROTOCOL* root = NULL;
    status = OpenBootVolume(imageHandle, &root);
    if (EFI_ERROR(status))
    {
	    Print(L"Failed to OpenBootVolume: %r\n", status);
    }
	Print(L"OpenBootVolume.\n");

    /* vvv 读取内核文件 vvv */
    VOID* kernelFile = NULL;
    UINTN kernelSize = 0;
	status = ReadFile(root, L"\\Canalotos\\closkrnl.exe", &kernelFile, &kernelSize);
    if (EFI_ERROR(status))
    {
        Print(L"Failed to ReadFile: %r\n", status);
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

    /* vvv 获取内存信息 vvv */
    MemoryInfo memoryInfo{};
    status = GetMemoryInfo(&memoryInfo);
    if (EFI_ERROR(status))
    {
        Print(L"Failed to GetMemoryInfo!\n");
        return status;
    }

    /* vvv 获取图形信息 vvv */
    GraphicsInfo graphicsInfo{};
    GetGraphicsInfo(&graphicsInfo);
    if (EFI_ERROR(status))
    {
        Print(L"Failed to GetGraphicsInfo!\n");
        return status;
    }

    KernelBootInfo bootInfo{};
    gBS->SetMem(&bootInfo, sizeof(KernelBootInfo), 0);
    gBS->CopyMem(&bootInfo.memory, &memoryInfo, sizeof(MemoryInfo)); 
    gBS->CopyMem(&bootInfo.graphics, &graphicsInfo, sizeof(GraphicsInfo));

    /* vvv 跳转至内核 vvv */
    KernelEntry kernelMain = reinterpret_cast<KernelEntry>(kernelEntryPoint);
    INT32 result = kernelMain(&bootInfo);

    /* vvv 无法到达 vvv */
	Print(L"Hello UEFI World!\n");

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