#include "AD9959.h"
#include "si5351.h"
#include "lcd_rgb.h"
#include "PE43703.h"
#include "MY_IQ.h"
#include "MY_FFT.h"
#include "adc.h"
#include "stdlib.h"
#include "tim.h"
#include "My_S_Analy.h"

/* 扫频 AD9959 基准幅值配置：
 * 1. 这里保存 set_frequency() 每个扫频点都会写入 AD9959 的幅值控制字。
 * 2. 默认值保持旧代码的 1015，避免没有进入打点页调节时改变原扫频输出习惯。
 * 3. 该值只表示 DDS 前级驱动幅度，不表示最终输出 mV；最终输出仍由 set_freq_amplitude() 的目标幅值和 PE43703 衰减表共同决定。 */
#define MY_S_ANALY_SWEEP_AMP_DEFAULT 1015u
#define MY_S_ANALY_AD9959_AMP_MAX    1023u

/* FM 频偏实测换算参数：
 * 1. 函数作用：把调制页显示的“真实目标频偏 kHz”换算成 RDA5820_FM_TX_Set2Gain() 当前工程实测可用的第二参数。
 * 2. 数据来源：最新现场打点结果为 CH1 幅值 845、CH3 幅值 500、ADC=0、PGA=3 时，Set2Gain 参数 45≈75kHz。
 * 3. 换算关系：当前按无偏置 0.6 比例处理，也就是 75kHz->45、70kHz->42、60kHz->36。
 * 4. 使用边界：该换算只服务当前 RDA5820 FM 调制链路，和 AM 深度表、扫频衰减表互不影响。 */
#define MY_S_ANALY_FM_DEV_MAX_KHZ        100u
#define MY_S_ANALY_FM_DEV_SCALE_NUM      6u
#define MY_S_ANALY_FM_DEV_SCALE_DEN      10u

static volatile uint16_t g_sweep_ad9959_amp = MY_S_ANALY_SWEEP_AMP_DEFAULT;

/* 设置扫频 AD9959 基准幅值：
 * 1. 函数作用：给打点页 CW 模式提供一个运行时入口，用 ta_3 替代原来写死的 1015。
 * 2. 输入输出：amp 是 AD9959 幅值控制字，合法范围为 0~1023；函数无返回值。
 * 3. 边界保护：超过 1023 时钳位到 1023，避免无效幅值进入 AD9959_Set_Amp()。 */
void MY_S_Analy_SetSweepAd9959Amp(uint16_t amp)
{
	/* 步骤1：先做上限钳位，确保 UI 或其它调用方传入异常值时不会越过 AD9959 幅值控制范围。 */
	if(amp > MY_S_ANALY_AD9959_AMP_MAX)
	{
		amp = MY_S_ANALY_AD9959_AMP_MAX;
	}

	/* 步骤2：更新扫频热路径使用的基准幅值；uint16_t 在当前 MCU 上写入很短，足够用于 UI 确认后的参数切换。 */
	g_sweep_ad9959_amp = amp;
}

/* 读取扫频 AD9959 基准幅值：
 * 1. 函数作用：提供调试或后续界面同步入口，便于确认当前扫频使用的 DDS 幅值。
 * 2. 输入输出：无输入参数；返回值为当前 set_frequency() 将写入 AD9959 的幅值控制字。
 * 3. 关键语义：返回的是 DDS 基准幅值，不是经过 PE43703 后的最终输出幅值。 */
uint16_t MY_S_Analy_GetSweepAd9959Amp(void)
{
	return (uint16_t)g_sweep_ad9959_amp;
}

// 已有的频率设置函数（单位Hz）
void set_frequency(uint8_t Channel,uint32_t freq)
{
	AD9959_Set_Fre(Channel,freq);
	AD9959_Set_Amp(Channel,(uint16_t)g_sweep_ad9959_amp); 
	//IO_Update();
}

// 已有的衰减设置函数（单位：PE43703 控制码，范围 0~127）
void set_attenuation(int value)
{
	/* 步骤1：扫频和打点页面都从这里下发 PE43703 衰减值。
	 * 1. 这里先把 int 输入钳位到 0~127，避免超过 uint8_t 范围时在函数传参前发生回绕。
	 * 2. PE43703_WriteDouble() 内部还会跳过“与上次相同”的控制码，避免扫频每个频点重复锁存衰减器。
	 * 3. 因此这里保持轻量封装，不再额外加入 delay_us()/osDelay() 这类热路径阻塞。 */
	if(value < 0)
	{
		value = 0;
	}
	if(value > 127)
	{
		value = 127;
	}
 	PE43703_WriteDouble((uint8_t)value);     
}

typedef enum
{
    MODE_SAO = 0,
    MODE_AM,
    MODE_FM,
    MODE_ASK,
    MODE_FSK,
    MODE_PSK
} SignalMode_t;

typedef struct {
    uint16_t amplitude;  // 目标幅度(mV)
    uint32_t freq_start; // 频率起始值(Hz)
    uint32_t freq_end;   // 频率结束值(Hz)
    uint8_t atten_value; // 衰减器控制值
} FreqAttnTable;


/* 频率-幅度对应表（可扩展） */
static const FreqAttnTable atten_table[] = {
    // 100mV段
    {100, 110000000, 111900000, 9},
    {100, 112000000, 114900000, 7},
    {100, 115000000, 119900000, 6},
		{100, 120000000, 128200000, 5},
		{100, 128300000, 129400000, 4},
		{100, 129400000, 130000000, 3},
    
    // 90mV段
    {90, 110000000, 111600000, 12},
    {90, 111700000, 115600000, 11},
    {90, 115700000, 119600000, 10},
    {90, 119700000, 123000000, 9 },
		{90, 123100000, 126000000, 8 },
		{90, 126100000, 128900000, 7 },
		{90, 129000000, 130000000, 6 },
        
    // 80mV段
    {80, 110000000, 115900000, 15},
    {80, 116000000, 119000000, 14},
		{80, 119100000, 121700000, 13},
    {80, 121800000, 125500000, 12},
    {80, 125600000, 126600000, 11},
    {80, 126700000, 130000000, 11},
   
    // 70mV段
    {70, 110000000, 114000000, 20},
    {70, 114100000, 116000000, 19},
    {70, 116100000, 120000000, 18},
    {70, 120100000, 123000000, 17},  
		{70, 123100000, 125500000, 16}, 
		{70, 125600000, 129000000, 15}, 
		{70, 129100000, 130000000, 14},
        
    // 60mV段
    {60, 110000000, 112000000, 25},
    {60, 112100000, 117000000, 24},
    {60, 117100000, 122500000, 23},
    {60, 122600000, 127000000, 22},
    {60, 127100000, 130000000, 21},
    
    // 50mV段
    {50, 110000000, 116000000, 31},
    {50, 116100000, 122000000, 29},
    {50, 122100000, 125000000, 28},
    {50, 125100000, 127500000, 27},
    {50, 127600000, 130000000, 26},
    
    // 40mV段
    {40, 110000000, 115000000, 39},
    {40, 115100000, 121000000, 37},
    {40, 121100000, 123000000, 36},
    {40, 123100000, 125000000, 35},
    {40, 125100000, 128000000, 34},
    {40, 128100000, 130000000, 33},
        
    // 30mV段
    {30, 110000000, 116000000, 48},
    {30, 116100000, 120000000, 46},
    {30, 120100000, 125000000, 45},
    {30, 125100000, 130000000, 43},    
    // 20mV段
    {20, 110000000, 115000000, 62},
    {20, 115100000, 121000000, 60},
    {20, 121100000, 126000000, 58},
    {20, 126100000, 130000000, 56},    
    // 10mV段
    {10, 110000000, 117000000, 85},
    {10, 117100000, 122000000, 83},  
    {10, 122100000, 128000000, 81},
    {10, 128100000, 130000000, 79},
    // 0mV段
    {0,  110000000, 130000000, 127}
};

/* AM 深度到 CH3 基带幅值的打点表：
 * 1. 函数用途：调制页 AM 的第三参数重新定义为“调制深度百分比”，这里负责把 0~100% 转成实测得到的 AD9959 CH3 幅值字。
 * 2. 数据来源：用户按当前 AM 硬件链路打点得到，单位是 AD9959_Set_Amp() 使用的 0~1023 幅值控制字。
 * 3. 使用约束：表下标等于 depth/10，所以输入必须先经过 MY_S_Analy_NormalizeAMDepth() 归一化到 10% 档位。 */
static const uint16_t am_depth_baseband_amp_table[] =
{
    0u,    /* 0%：无基带输入，作为关闭 AM 深度的安全档位。 */
    110u,  /* 10% */
    210u,  /* 20% */
    320u,  /* 30% */
    430u,  /* 40% */
    540u,  /* 50% */
    650u,  /* 60% */
    790u,  /* 70% */
    910u,  /* 80% */
    920u,  /* 90%：按实测表保留，不做强制平滑。 */
    930u   /* 100%：按实测表保留。 */
};

/* 归一化 AM 调制深度：
 * 1. 函数作用：把界面输入的任意百分比归一化到 0、10、20 ... 100 这些打点表档位。
 * 2. 输入输出：depth_percent 是界面百分比；返回值仍是百分比，但已经钳位并按最近 10% 档取整。
 * 3. 边界保护：大于 100 的输入先钳位到 100；5、15、55 这类中间值按四舍五入处理。 */
uint16_t MY_S_Analy_NormalizeAMDepth(uint16_t depth_percent)
{
    uint16_t normalized;

    /* 步骤1：先限制最大深度，避免后续计算出的表下标越界。 */
    if(depth_percent > 100u)
    {
        depth_percent = 100u;
    }

    /* 步骤2：按最近 10% 档四舍五入；例如 54->50，55->60。 */
    normalized = (uint16_t)(((uint32_t)depth_percent + 5u) / 10u);
    normalized = (uint16_t)(normalized * 10u);

    /* 步骤3：再次保护 100% 上限，处理 96~100 加 5 后可能产生的边界情况。 */
    if(normalized > 100u)
    {
        normalized = 100u;
    }

    return normalized;
}

/* AM 深度查表得到 CH3 基带幅值：
 * 1. 函数作用：把调制页 AM 深度百分比转换为 CH3 基带幅值控制字。
 * 2. 输入输出：depth_percent 是 0~100% 深度；返回值是 AD9959_Set_Amp() 可直接使用的 0~1023 幅值字。
 * 3. 边界保护：函数内部会先归一化百分比，因此调用方传入非 10 倍数也能得到稳定的最近档位。 */
uint16_t MY_S_Analy_AMDepthToBasebandAmp(uint16_t depth_percent)
{
    uint16_t normalized;
    uint16_t index;

    /* 步骤1：统一归一化，让所有 AM 深度入口都使用同一套钳位和取整规则。 */
    normalized = MY_S_Analy_NormalizeAMDepth(depth_percent);
    index = (uint16_t)(normalized / 10u);

    /* 步骤2：理论上 index 最大为 10；这里保留兜底保护，避免后续表结构调整时越界。 */
    if(index >= (sizeof(am_depth_baseband_amp_table) / sizeof(am_depth_baseband_amp_table[0])))
    {
        index = (uint16_t)((sizeof(am_depth_baseband_amp_table) / sizeof(am_depth_baseband_amp_table[0])) - 1u);
    }

    return am_depth_baseband_amp_table[index];
}

/* 归一化 FM 目标频偏：
 * 1. 函数作用：把调制页 FM 的 ta_6 输入限制到当前验收需要的真实频偏范围。
 * 2. 输入输出：deviation_khz 是用户希望看到的真实频偏，单位 kHz；返回值仍为真实频偏 kHz。
 * 3. 边界保护：超过 100kHz 时钳位到 100kHz，避免误输入过大后让 RDA5820 进入明显过调制状态。 */
uint16_t MY_S_Analy_NormalizeFMDeviation(uint16_t deviation_khz)
{
    /* 步骤1：只做上限保护，0kHz 允许保留，用于现场验证“无频偏/最小频偏”状态。 */
    if(deviation_khz > MY_S_ANALY_FM_DEV_MAX_KHZ)
    {
        deviation_khz = MY_S_ANALY_FM_DEV_MAX_KHZ;
    }

    return deviation_khz;
}

/* FM 目标频偏换算为 RDA5820 设置量：
 * 1. 函数作用：把界面里的真实目标频偏 kHz 换算为 RDA5820_FM_TX_Set2Gain() 当前实测可用的第二参数。
 * 2. 换算规则：使用 round(deviation_khz * 0.6)，不再添加旧版 +1 偏置。
 * 3. 关键示例：60kHz->36、70kHz->42、75kHz->45，和最新频谱仪打点结果保持一致。 */
uint16_t MY_S_Analy_FMDeviationToRdaSetValue(uint16_t deviation_khz)
{
    uint16_t normalized;
    uint32_t set_value;

    /* 步骤1：先复用统一钳位规则，保证调用方即使传入 200kHz 也不会继续放大。 */
    normalized = MY_S_Analy_NormalizeFMDeviation(deviation_khz);
    if(normalized == 0u)
    {
        return 0u;
    }

    /* 步骤2：用整数完成 round(deviation_khz*0.6)，避免在 UI 热路径和嵌入式编译环境里引入浮点依赖。 */
    set_value = (((uint32_t)normalized * MY_S_ANALY_FM_DEV_SCALE_NUM) +
                 (MY_S_ANALY_FM_DEV_SCALE_DEN / 2u)) /
                MY_S_ANALY_FM_DEV_SCALE_DEN;

    return (uint16_t)set_value;
}


void set_freq_amplitude(uint32_t freq, uint16_t amplitude)
{
    /* 函数作用：
     * 1. 扫频每到一个频点时，根据“目标幅值 + 当前频率”查 atten_table。
     * 2. 匹配成功后同时下发 AD9959 频率和 PE43703 衰减值，让扫频幅度按打点表校准。
     * 3. 扫频热路径禁止常态串口打印，否则容易导致界面卡顿或扫频变慢。 */
    // printf("%lu,%u\r\n", (unsigned long)freq, (unsigned int)amplitude);

    if(freq < AD9959_SAO_MIM || freq > AD9959_SAO_MAX) return; 
	  if(amplitude > 100 || amplitude % 10 != 0) return; //如果大于100或不能被10整除
		
    /* 步骤2：遍历查找对应衰减值。
     * 1. amplitude 匹配当前扫频页面设置的幅值档位。
     * 2. freq_start/freq_end 匹配当前扫频点所在频段。
     * 3. 找到后立刻下发频率和衰减值，本频点处理完成。 */
    for(uint16_t i = 0; i < sizeof(atten_table)/sizeof(atten_table[0]); i++)
		{
        if(atten_table[i].amplitude == amplitude && 
           freq >= atten_table[i].freq_start && 
           freq <= atten_table[i].freq_end)    
				{
						/* 步骤3：先准备衰减器，再准备 AD9959 频率和幅度。
						 * 1. PE43703 由自身 LE 脉冲立即锁存，且相同衰减码会在驱动层自动跳过。
						 * 2. AD9959 的频率/幅度寄存器先写影子寄存器，最后统一用 IO_Update() 生效。
						 * 3. 这里不加入 delay_us()/osDelay()，避免扫频热路径阻塞 UI 或拉慢扫频节奏。 */
						set_attenuation(atten_table[i].atten_value);    //衰减
            set_frequency(CH0,freq);                        //频率
						IO_Update(); //让前面写入的 AD9959 频率和幅度寄存器统一生效
            /* 扫频热路径禁止常态串口打印，避免阻塞。 */
            // printf("att=%u\r\n", (unsigned int)atten_table[i].atten_value);
            return;
        }
    }

    /* 未找到时的默认处理：
     * 1) 频率给一个安全占位值；
     * 2) 衰减器拉到 127（最大衰减），避免误输出过大。 */
    set_frequency(CH0,10000);
    set_attenuation(127);
		IO_Update();//让前面写入的 AD9959 频率和幅度寄存器统一生效
}




/* 使用示例：
set_freq_amplitude(28000000, 100); // 设置28MHz/100mV
*/

// 比较函数，用于qsort降序排序
int compare(const void *a, const void *b) 
{
    const float *pa = (const float *)a;
    const float *pb = (const float *)b;
    if (pa[0] > pb[0]) return -1;  //a 应该排在 b 前面
    if (pa[0] < pb[0]) return 1;   //a 应该排在 b 后面
    return 0;
}

/* 函数功能：
 * 1) 从 input 数组中筛选出“大于阈值 threshold”的元素（从下标 1 开始，不看下标 0）；
 * 2) 把筛选结果保存为二维数组，每行 2 列：
 *    - 第 0 列：元素值
 *    - 第 1 列：该元素在原数组中的下标（用 float 存）
 * 3) 按“元素值”从大到小排序；
 * 4) 返回筛选到的元素个数。
 * 参数说明：
 * - input：输入数组首地址
 * - size：输入数组长度
 * - threshold：筛选阈值（只保留 > threshold 的元素）
 * - result：输出参数，函数内部会 malloc 一块二维数组并把地址写到 *result
 * 返回值说明：
 * - >0：成功，返回符合条件的元素个数
 * -  0：没有元素超过阈值，*result 会被置为 NULL
 * - -1：内存分配失败（malloc 失败）
 */
int filter_and_sort(float *input, int size, float threshold, float (**result)[2]) 
{
    int count = 0;
    // 计算大于阈值的元素个数
    for (int i = 1; i < size; i++) 
		{
        if (input[i] > threshold) 
				{
            count++;               //大于阈值 ++
        }
    }
    if (count == 0) 
		{
        *result = NULL; ///* 没有符合条件的元素：返回 0，并把输出指针清空 */
        return 0;
    }
    // 分配二维数组内存：count行，每行2列（值、下标）
    *result = malloc(count * sizeof(float[2]));
    if (*result == NULL) 
		{
        return -1; // 内存分配失败
    }
    // 填充符合条件的值和下标
    int idx = 0;
    for (int i = 1; i < size; i++) 
		{
        if (input[i] > threshold) 
				{
            (*result)[idx][0] = input[i];     // 存储值
            (*result)[idx][1] = (float)i;     // 存储下标为float
            idx++;
        }
    }
    // 按值从大到小排序
    qsort(*result, count, sizeof(float[2]), compare);
		
    return count; // 返回符合条件的元素数量
}
//// 示例用法
//int main() {
//	  float array[10]={1,4,2,6,7,3,8,4,9,5};
//    // 假设array已填充数据...

//    float threshold = 2.0; // 设定阈值
//    float (*sorted_data)[2] = NULL; // 存储结果的二维数组
//    int count = filter_and_sort(array, 10, threshold, &sorted_data);

//    if (count > 0) {
//        printf("找到%d个大于%.2f的元素：\n", count, threshold);
//        for (int i = 0; i < count; i++) {
//            printf("值: %.2f, 下标: %d\n", sorted_data[i][0], (int)sorted_data[i][1]);
//        }
//        free(sorted_data); // 释放内存
//    } else {
//        printf("没有找到大于%.2f的元素。\n", threshold);
//    }

//    return 0;
//}

// 比较函数，用于降序排序（值相同则按索引升序）
int compare_elements(const void *a, const void *b) {
    const Element *ea = (const Element *)a;
    const Element *eb = (const Element *)b;
    
    // 优先按值降序排列
    if (ea->value > eb->value) return -1; //a 应该排在 b 前面 -1
    if (ea->value < eb->value) return 1;  //a 应该排在 b 后面  1
    
    // 值相等时按索引升序排列
    return (ea->index < eb->index) ? -1 : (ea->index > eb->index);
}

//对输入数组做“阈值筛选 + 排序 + 结果输出”：
ResultStruct process_array(const float *arr, int length, int n)
{
    ResultStruct result = {NULL, NULL, 0};

    // 检查输入合法性
    if (arr == NULL || length <= 0) {
        return result;
    }

    // 1. 查找最大值
    float max_val = arr[0];
    for (int i = 1; i < length; i++) {
        if (arr[i] > max_val) {
            max_val = arr[i];
        }
    }

    // 2. 计算阈值
    float threshold = max_val * (n / 100.0f);

    // 3. 收集符合条件的元素
    Element *temp = (Element *)malloc(length * sizeof(Element));
    if (!temp) {
        return result; // 内存分配失败
    }

    int count = 0;
    for (int i = 0; i < length; i++) {
        if (arr[i] >= threshold) {
            temp[count].value = arr[i];
            temp[count].index = i;
            count++;
        }
    }

    // 4. 排序元素（降序）
    qsort(temp, count, sizeof(Element), compare_elements);

    // 5. 分配结果内存
    result.values = (float *)malloc(count * sizeof(float));
    result.indices = (int *)malloc(count * sizeof(int));
    
    if (!result.values || !result.indices) {
        // 清理已分配的内存
        free(temp);
        free(result.values);
        free(result.indices);
        return (ResultStruct){NULL, NULL, 0};
    }

    // 6. 填充结果
    result.count = count;
    for (int i = 0; i < count; i++) {
        result.values[i] = temp[i].value;
        result.indices[i] = temp[i].index;
    }

    free(temp); // 释放临时数组
    return result;
}

// 示例用法
//int main() {
//    float arr[2048]; // 这里填入实际数据
//    int n = 50;      // 示例百分比

//    ResultStruct result = process_array(arr, 2048, n);

//    printf("Found %d elements:\n", result.count);
//    for (int i = 0; i < result.count; i++) {
//        printf("Value: %.2f, Index: %d\n", 
//               result.values[i], result.indices[i]);
//    }

//    // 释放内存
//    free(result.values);
//    free(result.indices);

//    return 0;
//}


/* S11 幅值校正函数
 * 作用：
 * 1) 对 203 个扫频点的 S11 幅值做校准修正（使用开/短/负载校准数组）
 * 2) 把修正后的线性幅值转换为 dB
 */
void S11_JS()
{
    uint16_t i;
    /* 遍历每个频点 */
    for (i = 0; i < 203; i++)
    {
        /* 当前启用的是“简化校正公式”：
         * S11_Module_Value[i] 先减去 LOAD 参考，再按 OPEN/SHORT 差异做归一化
         * 目标是尽量抵消系统误差，得到更接近真实反射幅值的结果
         */
        S11_Module_Value[i] = (S11_Module_Value[i] - S11_JZ_LOAD_Module_Value[i])
                            / ((S11_JZ_OPEN_Module_Value[i] + S11_JZ_SHORT_Module_Value[i]) / 2
                            + (S11_JZ_OPEN_Module_Value[i] - S11_JZ_SHORT_Module_Value[i]) *
                              (S11_Module_Value[i] - S11_JZ_LOAD_Module_Value[i]));

        /* 转换成 dB：
         * dB = 20 * log10(线性幅值)
         * 注意：如果 S11_Module_Value[i] <= 0，这里会出现无效值（后续可加保护）
         */
        S11_Module_Value_dB[i] = 20 * log10f(S11_Module_Value[i]);
    }
}//把原始测量值变成校准后的 S11 幅度，然后再转成 dB












