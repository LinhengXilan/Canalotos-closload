/**
 * @file Include/Pe.h
 * @author LinhengXilan
 * @version 0.0.1.9
 * @date 2026-12-20
 */

#ifndef PE_H
#define PE_H

#include <Uefi.h>
#include <IndustryStandard/PeImage.h>

constexpr UINTN IMAGE_SIZE_MAX = 32u * 1024u; // image的最大加载大小
constexpr UINT16 IMAGE_ALIGN_SIZE = 0x1000; ///< 文件对齐大小为4KB。

struct PeImageInfo
{
	UINT64 imageBase;
	UINT32 imageSize;
	UINT32 relocOffset;
	UINT32 relocSize;
	UINT32 headerSize;
	UINT32 numOfSections;
	UINT32 entryPoint;
	const EFI_IMAGE_SECTION_HEADER* sectionBase;
	const CHAR16* reason; ///< PE文件头不符合boot要求的原因。
	BOOLEAN status; ///< PE文件头是否符合boot要求，1为符合，0为不符合。
};

/**
 * @brief 检查PE文件头是否符合boot要求。
 * 
 * @param [in]  fileBuffer 存储内核文件的缓冲区
 * @param [in]  fileSize 文件大小
 * @param [out] info 内核映像信息
 * 
 * @retval EFI_INVALID_PARAMETER fileBuffer或info为空。
 * @retval EFI_LOAD_ERROR        见info->reason。
 * @retval EFI_UNSUPPORTED       不支持的内核格式。
 */
EFI_STATUS CheckPeImage(IN const VOID* fileBuffer, IN UINTN fileSize, OUT PeImageInfo* info);

/**
 * @brief 把检查通过的 PE 映像映射到内存并完成重定位。
 *
 * 优先装到首选基址；失败则分配任意页并重定位，没有重定位表就拒绝。
 * 成功后 info->loadedImageBase 是实际地址，入口 = loadedImageBase + entryPointRva。
 */



/**
 * @brief 重定位并获取内核基址。
 *
 * @param [in]      fileBuffer 存储内核文件的缓冲区
 * @param [in, out] info       内核映像信息
 * @param [out]     address    内核加载的地址
 *
 * @retval EFI_INVALID_PARAMETER 函数参数为空。
 * @retval EFI_LOAD_ERROR        见info->reason。
 * @retval EFI_UNSUPPORTED       不支持的内核格式。
 */
EFI_STATUS LoadPeImage(IN VOID* fileBuffer, IN OUT PeImageInfo* info, OUT EFI_PHYSICAL_ADDRESS* address);

#endif