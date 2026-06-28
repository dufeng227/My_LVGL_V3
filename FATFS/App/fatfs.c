/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file   fatfs.c
  * @brief  Code for fatfs applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
#include "fatfs.h"

uint8_t retSD;    /* Return value for SD */
char SDPath[4];   /* SD logical drive path */
FATFS SDFatFS;    /* File system object for SD logical drive */
FIL SDFile;       /* File object for SD */

/* USER CODE BEGIN Variables */

#include "usart.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "My_fft.h"
#include "MY_IQ_FFT.h"


/* 说明：
 * 在当前工程的 SDMMC DMA + DCache 组合下，为保证 FatFs 目录/文件管理稳定，
 * SDFatFS / SDFile / Signal_Data 统一放入 .dma_buffer（非缓存区）。
 * 这是优先保证“读写稳定性”的保守配置。 */
__attribute__((section(".dma_buffer"))) __attribute__((aligned(32))) FATFS SDFatFS;
__attribute__((section(".dma_buffer"))) __attribute__((aligned(32))) FIL SDFile;
__attribute__((section(".dma_buffer"))) __attribute__((aligned(32))) float Signal_Data[4096];

/* USER CODE END Variables */

void MX_FATFS_Init(void)
{
  /*## FatFS: Link the SD driver ###########################*/
  retSD = FATFS_LinkDriver(&SD_Driver, SDPath);

  /* USER CODE BEGIN Init */
  /* additional user code for init */
  /* USER CODE END Init */
}

/**
  * @brief  Gets Time from RTC
  * @param  None
  * @retval Time in DWORD
  */
DWORD get_fattime(void)
{
  /* USER CODE BEGIN get_fattime */
  return 0;
  /* USER CODE END get_fattime */
}

/* USER CODE BEGIN Application */

void test_write(void)
{
    UINT bw;
    FRESULT res;
    
    // 注意：不要直接把数据传给 f_write，要先放到 buffer 里
    char *my_data = "ok480M_ad\r\n"; 

    /* 2. 把数据搬运到“安全区” */
    // 清空 buffer (可选，但推荐)
    memset(Signal_Data, 0, 512);
    
    // 将字符串复制到 SD_DMA_Buffer 中
    // 此时 "123\r\n" 就存在了 0x24000000 这个无缓存区域里
    sprintf((char*)Signal_Data, "%s", my_data); 
    
    // 计算要写入的长度
    uint32_t bytes_to_write = strlen((char*)Signal_Data);

//    printf("Mounting...\r\n");
//    res = f_mount(&SDFatFS, (const TCHAR*)SDPath, 0); // 建议最后一个参数填1 (立即挂载)，方便立刻看到错误
//    if(res != FR_OK)
//    {
//        printf("Mount Failed! Error: %d\r\n", res);
//        return;
//    }

    printf("Opening...\r\n");
    res = f_open(&SDFile, "STM32.txt", FA_OPEN_ALWAYS | FA_OPEN_APPEND | FA_WRITE);
    if(res != FR_OK)
    {
        printf("Open Failed! Error: %d\r\n", res);
    }
    else
    {
        printf("Writing...\r\n");
        
        /* 3. 从“安全区”写入数据 */
        // 关键点：这里传入的是 SD_DMA_Buffer 的地址
        res = f_write(&SDFile, Signal_Data, bytes_to_write, &bw);
        
        if(res != FR_OK)
        {
            printf("Write Failed! Error: %d\r\n", res);
        }
        else
        {
            printf("Write OK! Bytes written: %d\r\n", bw);
        }
        
        // 记得关闭文件，这会将缓存彻底刷入SD卡
        f_close(&SDFile);
    }
    
    // 卸载文件系统（可选）
    // f_mount(NULL, (const TCHAR*)SDPath, 0);
}
	

void test_read(void)
{
    FRESULT res;
    UINT br; // bytes read (实际读到的字节数)
    
    // 假设你的 Buffer 大小是 512 字节 (根据你之前的 memset 判断)
    // 我们每次只读 511 字节，留 1 个字节给 '\0'，防止 printf 乱码
    const uint32_t CHUNK_SIZE = 511; 

//    printf("\r\n=== Start Reading ALL Content ===\r\n");

//    /* 1. 挂载 */
//    res = f_mount(&SDFatFS, (const TCHAR*)SDPath, 1);
//    if(res != FR_OK) {
//        printf("Mount Failed! Error: %d\r\n", res);
//        return;
//    }

    /* 2. 打开文件 */
    printf("Opening 'STM32.txt'...\r\n");
    res = f_open(&SDFile, "STM32.txt", FA_READ);
    if(res != FR_OK) {
        printf("Open Failed! Error: %d\r\n", res);
        return;
    }

    printf("--- File Content Start ---\r\n");

    /* 3. 循环读取的核心代码 */
    while (1)
    {
        // A. 清空缓冲区 (虽然不是必须，但方便调试，防止残影)
        // 注意：这里必须使用 SD_DMA_Buffer，因为它在无缓存区！
        memset(Signal_Data, 0, CHUNK_SIZE + 1);

        // B. 尝试读取一勺 (511字节)
        res = f_read(&SDFile, Signal_Data, CHUNK_SIZE, &br);

        // C. 检查错误
        if (res != FR_OK) {
            printf("\r\nRead Error: %d\r\n", res);
            break;
        }

        // D. 检查是否读到了数据
        if (br == 0) {
            // br=0 说明文件已经读到末尾了 (EOF)，结束循环
            break; 
        }

        // E. 关键步骤：添加字符串结束符
        // 你的 buffer 是 binary 的，printf 需要一个 \0 才知道在哪里停止
        ((char*)Signal_Data)[br] = '\0';

        // F. 打印这一勺的内容
        // 注意：不要加 \r\n，因为我们是在拼接长文，原文里有换行符它自己会换行
        printf("%s", (char*)Signal_Data);
    }

    printf("\r\n--- File Content End ---\r\n");

    /* 4. 关闭文件 */
    f_close(&SDFile);
    
    printf("=== Read Complete ===\r\n");
}


void show_sd_image(void)
{
		//lv_fs_fatfs_init(); 			//FatFS 的读写函数注册给了LVGL 初始化
    // ==========================================
    // 1. 挂载 SD 卡 (模块化封装)
    // ==========================================
    printf("Image Module: Mounting SD Card...\r\n");

    // ==========================================
    // 2. LVGL 显示图片逻辑
    // ==========================================
    
    /* 创建图片对象 */
    lv_obj_t * img = lv_img_create(lv_scr_act());
    
    if(img == NULL)
    {
        printf("ERROR: LVGL Create Image Object Failed!\r\n");
        return;
    }

    /* 设置图片源 */
    /* 关键点："S:" 必须对应 lv_conf.h 里的 #define LV_FS_FATFS_LETTER 'S'
       如果你的文件名是 nihao.bin，这里就写 "S:nihao.bin"
    */
    lv_img_set_src(img, "S:nihao.bin");

    /* 居中显示 */
    lv_obj_center(img);
    
    /* (可选) 如果你想稍微放大一点看 */
    // lv_img_set_zoom(img, 256 + 128); // 1.5倍放大
    
    printf("Image Set Src Done.\r\n");
}
//===============================txt======================================
void fatfs_adc_write_txt_data_test(void)
{
		UINT bw;
    FRESULT res;
    uint32_t i;
    
    // 定义一个小的字符串缓存，专门用来装“一行”数据
    char line_buf[32]; 

    printf("--- FATFS TXT Debug Start ---\r\n");

    // 1. 生成一点有小数点的测试数据
    for(i = 0; i < 4096; i++)
    {
        Signal_Data[i] = (float)(i + 1) * 2.0f; 
    }


    // 3. 创建并打开一个 TXT 文件
    res = f_open(&SDFile, "DEBUG.TXT", FA_CREATE_ALWAYS | FA_WRITE); //FA_CREATE_ALWAYS 从头开始写 FA_OPEN_APPEND追加
    if(res != FR_OK)
    {
        printf("ERROR: Open TXT Failed! Code: %d\r\n", res);
    }
    else
    {
        printf("Writing 4096 lines to DEBUG.TXT (This may take a second)...\r\n");        
        // ==========================================================
        // 4. 核心：用 for 循环，一行一行地把数字转成字符串并写入
        // ==========================================================
        for(i = 0; i < 4096; i++)
        {
            // %0.3f 表示保留 3 位小数
            // \r\n 是 Windows 系统的标准换行符，缺一不可！
            sprintf(line_buf, "%0.3f\r\n", Signal_Data[i]);            
            // 把转换好的这一行字符串写入 SD 卡
            f_write(&SDFile, line_buf, strlen(line_buf), &bw);            
            // 可选：加个简单的错误检查
            if(bw != strlen(line_buf)) {
                printf("Write Error at line %d!\r\n", i);
                break;
            }
        }        
        // 5. 必须关闭文件，把最后的缓存刷进物理 SD 卡
			
        f_close(&SDFile);
        printf("TXT Save Complete! You can check the SD card now.\r\n");
    }
}

void fatfs_adc_read_txt_data_test(void)
{
		FRESULT res;
    uint32_t i = 0;
    
    // 准备一个字符小桶，用来接“每一行”的文本数据
    char line_buf[32]; 
    printf("--- FATFS Read TXT Test Start ---\r\n");

    // 2. 打开文本文件 (FA_READ)
    res = f_open(&SDFile, "DEBUG.TXT", FA_READ);
    if(res != FR_OK)
    {
        printf("ERROR: Open TXT Failed! Code: %d\r\n", res);
    }
    else
    {
        printf("File Opened. Reading 4096 lines of text...\r\n");        
        // =========================================================================
        // 3. 核心读取：一行一行地读，并转换成 float
        // =========================================================================
        for(i = 0; i < 4096; i++)
        {
            // f_gets 每次遇到换行符 \n 就会停下，刚好读出完整的一行
            if (f_gets(line_buf, sizeof(line_buf), &SDFile) != NULL) 
            {
                // atof (ASCII to Float) 把 "1.250" 这样的字符串变成真的 float 数字
                Signal_Data[i] = atof(line_buf);
            }
            else
            {
                // 如果提前读到了文件末尾（比如文件里只有 1000 行），就跳出循环
                printf("Warning: Reached EOF early at line %d\r\n", i);
                break;
            }
        }
        
        printf("Read OK! Total lines parsed: %d\r\n", i);       
        // =========================================================================
        // 4. 串口验证（依然是抽样打印前10个和后5个，防卡死）
        // =========================================================================
        printf("\r\n=== TXT Data Preview ===\r\n");
        printf("First 10 points:\r\n");
        for(uint32_t j = 0; j < 10 && j < i; j++)
        {
            printf("Index [%04d]: %.3f\r\n", j, Signal_Data[j]);
        }

        printf("...\r\nLast 5 points:\r\n");
        // 算出最后 5 个点的起始位置（处理不够5个点的情况）
        uint32_t start_idx = (i > 5) ? (i - 5) : 0; 
        for(uint32_t j = start_idx; j < i; j++)
        {
            printf("Index [%04d]: %.3f\r\n", j, Signal_Data[j]);
        }
        printf("========================\r\n");
        
        // 5. 关闭文件
        f_close(&SDFile);
    }
    
    printf("--- Test Finished ---\r\n\r\n");
}
//===============================txt======================================

//====================bin====================================
void fatfs_save_bin_test(void)
{
    UINT bw;
    FRESULT res;
    uint32_t i;

    printf("--- FATFS Save BIN Test Start ---\r\n");
		
    // 1. 生成测试数据
    for(i = 0; i < 4096; i++)
    {
        Signal_Data[i] = (float)(i + 1) * 4.0f; 
    }
    
    // ⛔ 把原来的 return 换成精确的报错打印！
    if(res != FR_OK) {
        printf("ERROR: Save f_mount Failed! Code: %d\r\n", res);
        return; 
    }

    // 3. 创建并打开一个 BIN 文件
    res = f_open(&SDFile, "SIGNAL_F.BIN", FA_CREATE_ALWAYS | FA_WRITE);
    if(res == FR_OK)
    {
        printf("Writing 16KB of BIN data...\r\n");
        
        // 4. 核心：一句代码搞定
        res = f_write(&SDFile, Signal_Data, sizeof(Signal_Data), &bw);
        
        if(res == FR_OK && bw == sizeof(Signal_Data)) 
        {
            printf("BIN Save Complete! Bytes written: %d\r\n", bw);
        }
        else 
        {
            printf("ERROR: Write Failed! Code: %d\r\n", res);
        }
        
        // 5. 关闭文件
        f_close(&SDFile);
    }
    else
    {
        // ⛔ 同样加上 open 失败的打印
        printf("ERROR: Save f_open Failed! Code: %d\r\n", res);
    }
}

void fatfs_read_bin_test(void)
{
    UINT br;
    FRESULT res;
    uint32_t i;
    
    printf("--- FATFS Read BIN Test Start ---\r\n");


    // 1. 直接去打开文件！
    res = f_open(&SDFile, "SIGNAL_F.BIN", FA_READ);
    if(res == FR_OK)
    {
        printf("Reading 16KB of BIN data into RAM...\r\n");        
        
        memset(Signal_Data, 0, sizeof(Signal_Data));
        
        // 2. 核心读取
        res = f_read(&SDFile, Signal_Data, sizeof(Signal_Data), &br);        
        
        if(res == FR_OK && br == sizeof(Signal_Data)) 
        {
            printf("BIN Read Complete! Bytes read: %d\r\n", br);            
            
            // 3. 串口验证
            printf("\r\n=== BIN Data Preview ===\r\n");
            printf("First 10 points:\r\n");
            for(i = 0; i < 10; i++) {
                printf("Index [%04d]: %.3f\r\n", i, Signal_Data[i]);
            }
            printf("...\r\nLast 5 points:\r\n");
            for(i = 4091; i < 4096; i++) {
                printf("Index [%04d]: %.3f\r\n", i, Signal_Data[i]);
            }
            printf("========================\r\n");
        }
        else 
        {
            printf("ERROR: Read Failed! Code: %d, Bytes: %d\r\n", res, br);
        }        
        
        // 4. 关闭文件
        f_close(&SDFile);
    }
    else
    {
        // 加上错误打印，防止死得不明不白
        printf("ERROR: Open File Failed! Code: %d\r\n", res);
    }
}

//============================test======================================

/**
 * @brief  float 数组 BIN 保存函数（支持任意点数）
 * @param  src      需要保存的 float 数组首地址（不能为 NULL）
 * @param  count    需要保存的 float 点数（必须 > 0）
 * @param  filename TF 卡中的目标文件名（如 "ADC1.BIN"，不能为 NULL/空串）
 * @retval FRESULT  FR_OK 表示成功，其它值表示 FatFs 错误码
 *
 * @note   设计说明（简单直接、便于维护）：
 *         1) 不新建大数组，统一复用 Signal_Data 作为中转缓存。
 *         2) 对外接口用“点数 count”，内部统一换算为字节数后分块写入。
 *         3) 每个块都严格检查 f_write 的返回值和实际写入字节数，防止“写一半”不报错。
 */
FRESULT fatfs_save_bin(const float *src, uint32_t count, const char *filename)
{
    FRESULT res;
    UINT bw = 0;
    uint32_t offset = 0;
    uint32_t total_bytes;
    const uint8_t *src_u8 = (const uint8_t *)src;
    const UINT chunk_max = (UINT)sizeof(Signal_Data);

    /* 参数保护：这里直接返回 FatFs 的参数错误码，调用方可立即定位问题。 */
    if ((src == NULL) || (filename == NULL) || (filename[0] == '\0') || (count == 0U))
    {
        return FR_INVALID_PARAMETER;
    }

    /* 防溢出保护：count * sizeof(float) 必须在 uint32_t 可表达范围内。 */
    if (count > (UINT32_MAX / (uint32_t)sizeof(float)))
    {
        return FR_INVALID_PARAMETER;
    }
    total_bytes = count * (uint32_t)sizeof(float);

    /* 覆盖写模式：每次保存都创建新文件（同名会覆盖）。 */
    res = f_open(&SDFile, filename, FA_CREATE_ALWAYS | FA_WRITE);
    if (res != FR_OK)
    {
        return res;
    }

    while (offset < total_bytes)
    {
        const uint32_t remain = total_bytes - offset;  // 剩余待处理字节数
        const UINT chunk = (remain > (uint32_t)chunk_max) ? chunk_max : (UINT)remain;

        /* 先把本块数据搬到 .dma_buffer 缓存，再交给 FatFs 写卡。 */
        memcpy(Signal_Data, src_u8 + offset, chunk);

        res = f_write(&SDFile, Signal_Data, chunk, &bw);
        if ((res != FR_OK) || (bw != chunk))
        {
            (void)f_close(&SDFile);
            return (res != FR_OK) ? res : FR_DISK_ERR;
        }

        offset += chunk;
    }

    res = f_close(&SDFile);
    return res;
}

/**
 * @brief  float 数组 BIN 读取函数（支持任意点数，允许部分读取）
 * @param  dst             目标 float 数组首地址（读出的数据写到这里，不能为 NULL）
 * @param  max_count       期望最多读取的 float 点数（必须 > 0）
 * @param  filename        TF 卡文件名（不能为 NULL/空串）
 * @param  out_count       实际读取到的 float 点数输出（可为 NULL；不为 NULL 时会回填）
 * @retval FRESULT         FR_OK 表示读流程完成；其它值表示 FatFs 错误码
 *
 * @note   读取策略：
 *         1) 若文件小于请求长度，函数返回 FR_OK，但 out_count < max_count。
 *         2) 调用方可通过 out_count 判断是否“完整读满”。
 *         3) 若读取总字节数不是 sizeof(float) 的整数倍，返回 FR_INT_ERR，避免半个 float 污染数据。
 */
FRESULT fatfs_read_bin(float *dst, uint32_t max_count, const char *filename, uint32_t *out_count)
{
    FRESULT res;
    UINT br = 0;
    uint32_t offset = 0;
    uint32_t total_bytes;
    uint8_t *dst_u8 = (uint8_t *)dst;
    const UINT chunk_max = (UINT)sizeof(Signal_Data);

    /* 先清零输出，保证调用方在失败或提前 EOF 时也能拿到可信点数。 */
    if (out_count != NULL)
    {
        *out_count = 0U;
    }

    /* 参数保护：与写函数一致，保持接口行为统一。 */
    if ((dst == NULL) || (filename == NULL) || (filename[0] == '\0') || (max_count == 0U))
    {
        return FR_INVALID_PARAMETER;
    }

    /* 防溢出保护：max_count * sizeof(float) 必须在 uint32_t 可表达范围内。 */
    if (max_count > (UINT32_MAX / (uint32_t)sizeof(float)))
    {
        return FR_INVALID_PARAMETER;
    }
    total_bytes = max_count * (uint32_t)sizeof(float);

    res = f_open(&SDFile, filename, FA_READ);
    if (res != FR_OK)
    {
        return res;
    }

    while (offset < total_bytes)
    {
        const uint32_t remain = total_bytes - offset;
        const UINT chunk = (remain > (uint32_t)chunk_max) ? chunk_max : (UINT)remain;

        res = f_read(&SDFile, Signal_Data, chunk, &br);
        if (res != FR_OK)
        {
            (void)f_close(&SDFile);
            return res;
        }

        /* br == 0 代表到达文件末尾（EOF），允许部分读取并正常返回。 */
        if (br == 0U)
        {
            break;
        }

        memcpy(dst_u8 + offset, Signal_Data, br);
        offset += (uint32_t)br;

        /* 本块未读满通常说明已接近/到达 EOF，直接结束循环。 */
        if (br < chunk)
        {
            break;
        }
    }

    /* 对齐保护：float 必须按 4 字节完整读取。 */
    if ((offset % (uint32_t)sizeof(float)) != 0U)
    {
        if (out_count != NULL)
        {
            *out_count = offset / (uint32_t)sizeof(float);
        }
        (void)f_close(&SDFile);
        return FR_INT_ERR;
    }

    if (out_count != NULL)
    {
        *out_count = offset / (uint32_t)sizeof(float);
    }

    res = f_close(&SDFile);
    return res;
}

//============================real======================================
void fatfs_save_bin_ADC(void)
{
    UINT bw = 0;
    FRESULT res;
    uint32_t i;
    const UINT adc_bytes = (UINT)(ADCDataLength * sizeof(float));

    /* 功能目的：
     * 1) 采集一次双通道 ADC 数据（VOL_ADC1 / VOL_ADC2）。
     * 2) 分别保存到 TF 卡两个 BIN 文件：
     *    - ADC1.BIN：保存 ADC1 转换后的浮点电压数组
     *    - ADC2.BIN：保存 ADC2 转换后的浮点电压数组
     * 3) 采用最直接流程：拷贝到 Signal_Data -> f_open -> f_write -> f_close。 */
    printf("--- FATFS Save ADC1+ADC2 BIN Start ---\r\n");
    MY_Get_Vol_double_ADC();

    /* ---------------- 保存 ADC1 ---------------- */
    for(i = 0; i < ADCDataLength; i++)
    {
        Signal_Data[i] = VOL_ADC1[i];
    }

    res = f_open(&SDFile, "ADC1.BIN", FA_CREATE_ALWAYS | FA_WRITE);
    if(res != FR_OK)
    {
        printf("ERROR: Open ADC1.BIN Failed! Code: %d\r\n", res);
        return;
    }

    res = f_write(&SDFile, Signal_Data, adc_bytes, &bw);
    f_close(&SDFile);
    if((res != FR_OK) || (bw != adc_bytes))
    {
        printf("ERROR: Write ADC1.BIN Failed! Code: %d, Bytes: %u/%u\r\n", res, bw, adc_bytes);
        return;
    }
    printf("ADC1.BIN Save OK! Bytes: %u\r\n", bw);

    /* ---------------- 保存 ADC2 ---------------- */
    for(i = 0; i < ADCDataLength; i++)
    {
        Signal_Data[i] = VOL_ADC2[i];
    }

    res = f_open(&SDFile, "ADC2.BIN", FA_CREATE_ALWAYS | FA_WRITE);
    if(res != FR_OK)
    {
        printf("ERROR: Open ADC2.BIN Failed! Code: %d\r\n", res);
        return;
    }

    res = f_write(&SDFile, Signal_Data, adc_bytes, &bw);
    f_close(&SDFile);
    if((res != FR_OK) || (bw != adc_bytes))
    {
        printf("ERROR: Write ADC2.BIN Failed! Code: %d, Bytes: %u/%u\r\n", res, bw, adc_bytes);
        return;
    }
    printf("ADC2.BIN Save OK! Bytes: %u\r\n", bw);
    printf("--- FATFS Save ADC1+ADC2 BIN End ---\r\n");
}

void fatfs_read_bin_ADC(void)
{
    UINT br = 0;
    FRESULT res;
    uint32_t i;
    const UINT adc_bytes = (UINT)(ADCDataLength * sizeof(float));

    /* 功能目的：
     * 1) 从 TF 卡读取 ADC1.BIN 和 ADC2.BIN。
     * 2) 读取后的数据仍放入 Signal_Data（DMA 安全区）。
     * 3) 为了便于你调试，保持“直接打印全部点”的简单做法。 */
    printf("--- FATFS Read ADC1+ADC2 BIN Start ---\r\n");

    /* ---------------- 读取 ADC1 ---------------- */
    memset(Signal_Data, 0, adc_bytes);
    res = f_open(&SDFile, "ADC1.BIN", FA_READ);
    if(res != FR_OK)
    {
        printf("ERROR: Open ADC1.BIN Failed! Code: %d\r\n", res);
        return;
    }

    res = f_read(&SDFile, Signal_Data, adc_bytes, &br);
    f_close(&SDFile);
    if((res != FR_OK) || (br != adc_bytes))
    {
        printf("ERROR: Read ADC1.BIN Failed! Code: %d, Bytes: %u/%u\r\n", res, br, adc_bytes);
        return;
    }

    printf("ADC1.BIN Read OK! Bytes: %u\r\n", br);
    for(i = 0; i < ADCDataLength; i++)
    {
        printf("%.6f\r\n", (double)Signal_Data[i]);
    }

    /* ---------------- 读取 ADC2 ---------------- */
    memset(Signal_Data, 0, adc_bytes);
    res = f_open(&SDFile, "ADC2.BIN", FA_READ);
    if(res != FR_OK)
    {
        printf("ERROR: Open ADC2.BIN Failed! Code: %d\r\n", res);
        return;
    }

    res = f_read(&SDFile, Signal_Data, adc_bytes, &br);
    f_close(&SDFile);
    if((res != FR_OK) || (br != adc_bytes))
    {
        printf("ERROR: Read ADC2.BIN Failed! Code: %d, Bytes: %u/%u\r\n", res, br, adc_bytes);
        return;
    }

    printf("ADC2.BIN Read OK! Bytes: %u\r\n", br);
    for(i = 0; i < ADCDataLength; i++)
    {
        printf("%.6f\r\n",(double)Signal_Data[i]);
    }

    printf("--- FATFS Read ADC1+ADC2 BIN End ---\r\n");
}
/* USER CODE END Application */
