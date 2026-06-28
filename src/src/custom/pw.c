#include "pw.h"
// #include "My_fft.h"

// 1. 定义全局标志位变量 (初始化为0)
volatile uint8_t Screen_Update_Flags = 0;
char PwStr[20];

// 定义一个全局指针指向这个调试标签
static lv_obj_t *debug_label = NULL; // 调试
static lv_timer_t *loading_timer = NULL;
static uint8_t loading_percent = 0;
static lv_timer_t *screen_1_3_tab_fix_timer = NULL;
/* 进入 screen_1_3 时仅强制一次默认 tab，离开后自动复位为 0。 */
static uint8_t screen_1_3_tab_forced_once = 0;
static lv_obj_t *loading_logo_mask = NULL;
static lv_obj_t *loading_logo_img = NULL;
static lv_coord_t loading_logo_x = 0;
static lv_coord_t loading_logo_y = 0;
static lv_coord_t loading_logo_w = 0;
static lv_coord_t loading_logo_h = 0;

/*
 * 下面这组常量专门用于“开机加载页”。
 * 你后面如果想让加载更快或更慢，优先改这里，不要直接去改函数内部的数字。
 */
#define LOADING_TIMER_PERIOD_MS 40
#define LOADING_STEP_PERCENT 4
#define LOADING_SCREEN_SWITCH_DELAY_MS 300
#define LOADING_SCREEN_FADE_TIME_MS 300

static void LoadingScreen_SwitchToMain(lv_timer_t *timer);
static void LoadingScreen_TimerCb(lv_timer_t *timer);
static void LoadingScreen_ResetRevealObjects(void);
static void LoadingScreen_InitRevealObjects(void);
static void LoadingScreen_UpdateReveal(uint8_t percent);
static void EnsureScreen13DefaultTabs(void);
#if LV_USE_TABVIEW
static void ApplyTabResetRecursive(lv_obj_t *root);
static void Screen13TabFixTimerCb(lv_timer_t *timer);
#endif

#define IMG_WIDTH 100
#define IMG_HEIGHT 100
#define IMG_GAP 50
#define IMG_COUNT 5 // picture count，扩展为 5 个图标
#define AniTime 300
#define ImgZoom 325
#define SCREEN1_SWIPE_THRESHOLD_PX 30                 // 轮播滑动判定阈值（像素）
#define SCREEN1_WRAP_OUT_MARGIN 24                    // 回环补位时，图标先放到容器外侧的额外距离（像素）
#define SCREEN1_WRAP_ENTER_OPA 120                    // 回环补位图标初始透明度（0~255，数值越小越透明）
#define SCREEN1_WRAP_OUT_TIME 110                     // 回环补位“先出界”动画时长（毫秒）
#define SCREEN1_WRAP_IN_TIME 180                      // 回环补位“再入界”动画时长（毫秒）
#define SCREEN1_CLICK_STEP_INTERVAL_MS (AniTime + 30) // 点击自动居中时，每一步轮播间隔（毫秒）
/* 开机“仅中间弹出”动画参数（单位：毫秒/像素） */
#define SCREEN1_BOOT_CENTER_POP_TIME_MS 150 // 中间图标弹出时长
#define SCREEN1_BOOT_CENTER_START_ZOOM 220  // 中间图标弹出前的初始缩放
#define SCREEN1_BOOT_SIDE_FADE_TIME_MS 210  // 两侧图标淡入+短位移时长
#define SCREEN1_BOOT_SIDE_BASE_DELAY_MS 70  // 两侧图标开始出现的基础延迟
#define SCREEN1_BOOT_SIDE_STEP_DELAY_MS 40  // 两侧图标按距离错峰延迟
#define SCREEN1_BOOT_SIDE_OFFSET_PX 16      // 两侧图标初始偏移（靠近中心）

static lv_obj_t *imgs[IMG_COUNT];       // img arrary
static uint8_t imgsName[IMG_COUNT][20]; // Picture name arrary

static int current_index = IMG_COUNT / 2; // current picture index

/* screen_1 轮播区滑动状态（按下-抬起判定） */
static lv_coord_t screen1_press_start_x = 0;
static lv_coord_t screen1_press_start_y = 0;
static uint8_t screen1_is_pressing = 0;
static uint8_t screen1_swipe_consumed = 0; // 置 1 表示刚发生滑动，本次点击应忽略
static int screen1_prev_offsets[IMG_COUNT];
static uint8_t screen1_prev_offsets_valid = 0;
static lv_timer_t *screen1_click_move_timer = NULL; // 点击非中间图标后，逐步居中的定时器
static uint8_t screen1_click_move_active = 0;       // 1=正在自动居中，期间忽略新的点击/滑动
static uint8_t screen1_click_move_dir = 0;          // 逐步移动方向：0=右移（index--），1=左移（index++）
static uint8_t screen1_click_move_steps = 0;        // 剩余自动移动步数
static int8_t screen1_last_label_index = -1;        // 记录上次标签对应的中间图标索引，避免重复刷新标签动画
static uint8_t screen1_boot_scatter_pending = 0;    // 0=普通渲染，1=开机入场，2=返回页统一右侧滑入
static uint8_t screen1_boot_scatter_done = 0;       // 1=开机散开已经完成，后续回主页不重复播放
static uint8_t screen1_boot_scatter_animating = 0;  // 1=散开动画进行中，临时禁用触摸交互
static lv_timer_t *screen1_boot_scatter_finish_timer = NULL;

/* 本次轮播方向（按“图标移动方向”定义）：
 * SCREEN1_DIR_RIGHT：图标整体向右移动（右出左入）
 * SCREEN1_DIR_LEFT ：图标整体向左移动（左出右入） */
typedef enum
{
   SCREEN1_DIR_NONE = 0,
   SCREEN1_DIR_RIGHT = 1,
   SCREEN1_DIR_LEFT = 2
} screen1_move_dir_t;

static screen1_move_dir_t screen1_last_move_dir = SCREEN1_DIR_NONE;

static void Screen1_StartClickMoveToIndex(uint8_t target_index);
static void Screen1_StopClickMove(void);
static void Screen1_ClickMoveTimerCb(lv_timer_t *timer);
static void Screen1_StartBootScatterAnimation(void);
static void Screen1_StartReturnSlideInAnimation(void);
static void Screen1_StopBootScatterFinishTimer(void);
static void Screen1_BootScatterFinishTimerCb(lv_timer_t *timer);
static void Screen1_ApplyCarouselByCurrentIndex(void);
static void Screen1_CleanupBeforeLeave(void);

/*
 * 计算“环形最短偏移”。
 *
 * 作用：
 * - 把线性偏移 delta（i - current_index）折算到 [-IMG_COUNT/2, IMG_COUNT/2] 范围。
 * - 这样轮播时最左移出的图标会立刻从最右补入（右滑同理），形成真正回环视觉。
 *
 * 示例（5 个图标）：
 * - 原始 delta = +3，会被折算成 -2（表示“向左两格”更近）
 * - 原始 delta = -3，会被折算成 +2（表示“向右两格”更近）
 */
static int Screen1_NormalizeCircularOffset(int delta)
{
   int half = IMG_COUNT / 2;

   while (delta > half)
   {
      delta -= IMG_COUNT;
   }

   while (delta < -half)
   {
      delta += IMG_COUNT;
   }

   return delta;
}

/*
 * 专门给 ui_animation 用的透明度执行函数。
 *
 * 作用：
 * - 把“整数动画值”写到对象主样式透明度，便于做淡入效果；
 * - 这样我们就能在“回环补位”时让图标从半透明滑入，看起来像从背后绕出来。
 */
static void Screen1_SetObjOpa(void *obj, int32_t value)
{
   if ((obj == NULL) || (value < 0))
   {
      return;
   }

   if (value > 255)
   {
      value = 255;
   }

   lv_obj_set_style_opa((lv_obj_t *)obj, (lv_opa_t)value, LV_PART_MAIN | LV_STATE_DEFAULT);
}

/*
 * 仅在“中间图标变化”时刷新 label。
 *
 * 这样做的原因：
 * - 轮播渲染函数可能会被频繁调用；
 * - 如果中间项没变，就没必要重复 set_text + y 动画。
 */
static void Screen1_UpdateCenterLabelIfNeeded(void)
{
   if (screen1_last_label_index == (int8_t)current_index)
   {
      return;
   }

   lv_obj_align(guider_ui.screen_1_img_label, LV_ALIGN_BOTTOM_MID, 0, -20);
   lv_label_set_text(guider_ui.screen_1_img_label, (char *)imgsName[current_index]);
   ui_animation(guider_ui.screen_1_img_label, AniTime, 0, lv_obj_get_y(guider_ui.screen_1_img_label), -20, &lv_anim_path_linear, 0, 0, 0, 0, (lv_anim_exec_xcb_t)lv_obj_set_y, NULL, NULL, NULL);
   screen1_last_label_index = (int8_t)current_index;
}

/*
 * 停止“开机散开完成定时器”。
 *
 * 这一步用于兜底清理：
 * - 避免重复进入 screen_1 时残留旧定时器；
 * - 避免回调重复触发导致状态错乱。
 */
static void Screen1_StopBootScatterFinishTimer(void)
{
   if (screen1_boot_scatter_finish_timer != NULL)
   {
      lv_timer_del(screen1_boot_scatter_finish_timer);
      screen1_boot_scatter_finish_timer = NULL;
   }
}

/*
 * 开机散开收尾回调。
 *
 * 作用：
 * - 动画结束后解除交互锁；
 * - 标记开机散开已完成，后续返回主页不再重复播放；
 * - 最后再走一次统一渲染，确保终态位置/缩放和现有轮播逻辑完全一致。
 */
static void Screen1_BootScatterFinishTimerCb(lv_timer_t *timer)
{
   (void)timer;

   Screen1_StopBootScatterFinishTimer();
   screen1_boot_scatter_animating = 0;
   screen1_boot_scatter_pending = 0;
   screen1_boot_scatter_done = 1;
   screen1_prev_offsets_valid = 0;
   screen1_last_move_dir = SCREEN1_DIR_NONE;

   Screen1_ApplyCarouselByCurrentIndex();
}

/*
 * 启动“从中心向左右散开”开机动画。
 *
 * 步骤：
 * 1) 把所有图标先摆到中心起点（同一个 x）；
 * 2) 根据最终槽位做左右散开动画（支持对称延时）；
 * 3) 动画期间上锁，避免误触导致状态跳变；
 * 4) 到时统一解锁并进入正常轮播模式。
 */
static void Screen1_StartBootScatterAnimation(void)
{
   lv_coord_t cont_w = lv_obj_get_width(guider_ui.screen_1_cont_1);
   lv_coord_t cont_center_x = cont_w / 2;
   uint32_t max_end_ms = 0;

   /* 1) 动画开始时锁住交互，避免滑动/点击打断入场动画 */
   screen1_boot_scatter_animating = 1;
   screen1_swipe_consumed = 0;
   screen1_is_pressing = 0;
   screen1_last_label_index = -1;
   Screen1_UpdateCenterLabelIfNeeded();
   Screen1_StopBootScatterFinishTimer();
   Screen1_StopClickMove();

   for (uint8_t i = 0; i < IMG_COUNT; i++)
   {
      int raw_offset = i - current_index;
      int offset = Screen1_NormalizeCircularOffset(raw_offset);
      lv_coord_t target_x = cont_center_x + offset * (IMG_WIDTH + IMG_GAP) - (IMG_WIDTH / 2);
      uint16_t target_zoom = (i == current_index) ? ImgZoom : 255;
      uint16_t abs_offset = (offset >= 0) ? (uint16_t)offset : (uint16_t)(-offset);
      uint32_t delay_ms;
      uint32_t end_ms;

      if (i == (uint8_t)current_index)
      {
         /* 2) 只有中间图标弹出：不移动位置，只做缩放动画 */
         delay_ms = 0;
         end_ms = SCREEN1_BOOT_CENTER_POP_TIME_MS;

         lv_obj_set_x(imgs[i], target_x);
         lv_obj_set_style_opa(imgs[i], LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
         lv_img_set_zoom(imgs[i], SCREEN1_BOOT_CENTER_START_ZOOM);

         ui_animation(imgs[i], SCREEN1_BOOT_CENTER_POP_TIME_MS, 0,
                      SCREEN1_BOOT_CENTER_START_ZOOM, target_zoom,
                      &lv_anim_path_linear, 0, 0, 0, 0,
                      (lv_anim_exec_xcb_t)lv_img_set_zoom, NULL, NULL, NULL);
      }
      else
      {
         lv_coord_t start_x = target_x + ((offset < 0) ? SCREEN1_BOOT_SIDE_OFFSET_PX : -SCREEN1_BOOT_SIDE_OFFSET_PX);

         /* 3) 其余图标从“目标位附近”轻量淡入，避免全部堆在中心 */
         delay_ms = SCREEN1_BOOT_SIDE_BASE_DELAY_MS + ((uint32_t)(abs_offset - 1u) * SCREEN1_BOOT_SIDE_STEP_DELAY_MS);
         end_ms = delay_ms + SCREEN1_BOOT_SIDE_FADE_TIME_MS;

         lv_obj_set_x(imgs[i], start_x);
         lv_img_set_zoom(imgs[i], target_zoom);
         lv_obj_set_style_opa(imgs[i], LV_OPA_TRANSP, LV_PART_MAIN | LV_STATE_DEFAULT);

         ui_animation(imgs[i], SCREEN1_BOOT_SIDE_FADE_TIME_MS, delay_ms,
                      start_x, target_x, &lv_anim_path_linear, 0, 0, 0, 0,
                      (lv_anim_exec_xcb_t)lv_obj_set_x, NULL, NULL, NULL);

         ui_animation(imgs[i], SCREEN1_BOOT_SIDE_FADE_TIME_MS, delay_ms,
                      0, 255, &lv_anim_path_linear, 0, 0, 0, 0,
                      (lv_anim_exec_xcb_t)Screen1_SetObjOpa, NULL, NULL, NULL);
      }

      if (end_ms > max_end_ms)
      {
         max_end_ms = end_ms;
      }
   }

   screen1_boot_scatter_finish_timer = lv_timer_create(Screen1_BootScatterFinishTimerCb, (uint32_t)(max_end_ms + 20u), NULL);
   if (screen1_boot_scatter_finish_timer != NULL)
   {
      lv_timer_set_repeat_count(screen1_boot_scatter_finish_timer, 1);
   }
}

/*
 * 返回 screen_1 时的统一入场动画：
 * 1) 5 个图标先放到右侧边缘外；
 * 2) 再一起滑入“当前 current_index 对应的目标槽位”；
 * 3) 动画结束后回到普通轮播状态。
 *
 * 说明：
 * - 这里不新增任何状态变量，只复用 screen1_boot_scatter_pending=2 这一路径。
 * - 这样可以保证“返回页”视觉统一，不会出现只有某一个图标先跑位的观感。
 */
static void Screen1_StartReturnSlideInAnimation(void)
{
   lv_coord_t cont_w = lv_obj_get_width(guider_ui.screen_1_cont_1);
   lv_coord_t cont_center_x = cont_w / 2;
   lv_coord_t right_out_x = cont_w + SCREEN1_WRAP_OUT_MARGIN;

   /* 动画开始前先收口状态，避免旧定时器/旧手势残留影响本轮入场。 */
   screen1_boot_scatter_animating = 1;
   screen1_swipe_consumed = 0;
   screen1_is_pressing = 0;
   screen1_last_label_index = -1;
   screen1_prev_offsets_valid = 0;
   screen1_last_move_dir = SCREEN1_DIR_NONE;
   Screen1_StopBootScatterFinishTimer();
   Screen1_StopClickMove();

   for (uint8_t i = 0; i < IMG_COUNT; i++)
   {
      int raw_offset = i - current_index;
      int offset = Screen1_NormalizeCircularOffset(raw_offset);
      lv_coord_t target_x = cont_center_x + offset * (IMG_WIDTH + IMG_GAP) - (IMG_WIDTH / 2);
      uint16_t target_zoom = (i == current_index) ? ImgZoom : 255;

      /* 第一步：所有图标先放到右边界外，形成“统一从右侧进入”的起始态。 */
      lv_obj_set_x(imgs[i], right_out_x);
      lv_img_set_zoom(imgs[i], target_zoom);
      lv_obj_set_style_opa(imgs[i], LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);

      /* 第二步：统一滑入各自目标槽位。 */
      ui_animation(imgs[i], AniTime, 0,
                   right_out_x, target_x,
                   &lv_anim_path_linear, 0, 0, 0, 0,
                   (lv_anim_exec_xcb_t)lv_obj_set_x, NULL, NULL, NULL);
   }

   /* 让标签和中间图标同步到当前索引。 */
   Screen1_UpdateCenterLabelIfNeeded();

   /* 动画结束后沿用统一收尾回调，解锁交互并清 pending。 */
   screen1_boot_scatter_finish_timer = lv_timer_create(Screen1_BootScatterFinishTimerCb, (uint32_t)(AniTime + 20u), NULL);
   if (screen1_boot_scatter_finish_timer != NULL)
   {
      lv_timer_set_repeat_count(screen1_boot_scatter_finish_timer, 1);
   }
}

/*
 * 统一按照 current_index 刷新轮播视觉效果。
 * 这个函数只负责三件事：
 * 1) 根据 current_index 计算每个图标的目标位置；
 * 2) 中间图标放大，非中间图标恢复正常缩放；
 * 3) 更新底部 img_label 文本，始终与中间图标同步。
 *
 * 这样做的目的：
 * - 左右按钮、手势滑动、图标点击都走同一套渲染逻辑，避免行为不一致。
 */
static void Screen1_ApplyCarouselByCurrentIndex(void)
{
   int half = IMG_COUNT / 2;
   lv_coord_t cont_w = lv_obj_get_width(guider_ui.screen_1_cont_1);
   lv_coord_t cont_center_x = cont_w / 2;
   lv_coord_t left_out_x = -(IMG_WIDTH + SCREEN1_WRAP_OUT_MARGIN);
   lv_coord_t right_out_x = cont_w + SCREEN1_WRAP_OUT_MARGIN;

   for (uint8_t i = 0; i < IMG_COUNT; i++)
   {
      int raw_offset = i - current_index;
      int offset = Screen1_NormalizeCircularOffset(raw_offset);
      lv_coord_t target_x = cont_center_x + offset * (IMG_WIDTH + IMG_GAP) - (IMG_WIDTH / 2);
      lv_coord_t current_x = lv_obj_get_x(imgs[i]);
      uint16_t target_zoom = (i == current_index) ? ImgZoom : 255;
      uint16_t current_zoom = lv_img_get_zoom(imgs[i]);
      uint8_t is_wrap_reenter = 0;
      int prev_offset = 0;

      /*
       * 这一步是“跨边界识别（带方向约束）”：
       * - 右移时：只接受 prev=+2 且 now=-2（右出左入）；
       * - 左移时：只接受 prev=-2 且 now=+2（左出右入）；
       * 这样可以严格符合你定义的视觉路径，不会出现反向绕场。
       */
      if (screen1_prev_offsets_valid != 0)
      {
         prev_offset = screen1_prev_offsets[i];
         if ((screen1_last_move_dir == SCREEN1_DIR_RIGHT) &&
             (prev_offset == half) && (offset == -half))
         {
            is_wrap_reenter = 1;
         }
         else if ((screen1_last_move_dir == SCREEN1_DIR_LEFT) &&
                  (prev_offset == -half) && (offset == half))
         {
            is_wrap_reenter = 1;
         }
      }

      if (current_zoom != target_zoom)
      {
         ui_animation(imgs[i], AniTime, 0, current_zoom, target_zoom, &lv_anim_path_linear, 0, 0, 0, 0, (lv_anim_exec_xcb_t)lv_img_set_zoom, NULL, NULL, NULL);
      }

      if (is_wrap_reenter != 0)
      {
         /*
          * 回环补位的核心视觉：
          * 1) 先从“当前边缘槽位”滑出到同侧屏幕外；
          * 2) 然后从另一侧屏幕外再滑入目标槽位；
          * 3) 入场阶段带轻微淡入，观感像“从背后绕回来”。
          *
          * 右移时（你定义）：
          * - 最右图标先从右边滑出，再从左边滑入。
          * 左移时同理镜像处理。
          */
         if (screen1_last_move_dir == SCREEN1_DIR_RIGHT)
         {
            ui_animation(imgs[i], SCREEN1_WRAP_OUT_TIME, 0, current_x, right_out_x, &lv_anim_path_linear, 0, 0, 0, 0, (lv_anim_exec_xcb_t)lv_obj_set_x, NULL, NULL, NULL);
            ui_animation(imgs[i], SCREEN1_WRAP_IN_TIME, SCREEN1_WRAP_OUT_TIME, left_out_x, target_x, &lv_anim_path_linear, 0, 0, 0, 0, (lv_anim_exec_xcb_t)lv_obj_set_x, NULL, NULL, NULL);
         }
         else
         {
            ui_animation(imgs[i], SCREEN1_WRAP_OUT_TIME, 0, current_x, left_out_x, &lv_anim_path_linear, 0, 0, 0, 0, (lv_anim_exec_xcb_t)lv_obj_set_x, NULL, NULL, NULL);
            ui_animation(imgs[i], SCREEN1_WRAP_IN_TIME, SCREEN1_WRAP_OUT_TIME, right_out_x, target_x, &lv_anim_path_linear, 0, 0, 0, 0, (lv_anim_exec_xcb_t)lv_obj_set_x, NULL, NULL, NULL);
         }

         lv_obj_set_style_opa(imgs[i], (lv_opa_t)SCREEN1_WRAP_ENTER_OPA, LV_PART_MAIN | LV_STATE_DEFAULT);
         ui_animation(imgs[i], SCREEN1_WRAP_IN_TIME, SCREEN1_WRAP_OUT_TIME, SCREEN1_WRAP_ENTER_OPA, 255, &lv_anim_path_linear, 0, 0, 0, 0, (lv_anim_exec_xcb_t)Screen1_SetObjOpa, NULL, NULL, NULL);
      }
      else
      {
         if (lv_obj_get_style_opa(imgs[i], LV_PART_MAIN) != LV_OPA_COVER)
         {
            lv_obj_set_style_opa(imgs[i], LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
         }

         if (current_x != target_x)
         {
            ui_animation(imgs[i], AniTime, 0, current_x, target_x, &lv_anim_path_linear, 0, 0, 0, 0, (lv_anim_exec_xcb_t)lv_obj_set_x, NULL, NULL, NULL);
         }
      }

      /* 记录本帧 offset，供下一帧判定是否“跨边界补位”。 */
      screen1_prev_offsets[i] = offset;
   }

   screen1_prev_offsets_valid = 1;

   Screen1_UpdateCenterLabelIfNeeded();
}

/*
 * 根据图标对象指针，返回它在 imgs[] 里的索引。
 * 返回 0xFF 表示未找到（防御分支，正常不会进入）。
 */
static uint8_t Screen1_GetImageIndex(const lv_obj_t *img_obj)
{
   for (uint8_t i = 0; i < IMG_COUNT; i++)
   {
      if (imgs[i] == img_obj)
      {
         return i;
      }
   }
   return 0xFFu;
}

/*
 * 停止“点击后自动居中”流程。
 *
 * 这一步负责清理所有自动居中状态，避免旧状态影响下一次点击或滑动。
 */
static void Screen1_StopClickMove(void)
{
   if (screen1_click_move_timer != NULL)
   {
      lv_timer_del(screen1_click_move_timer);
      screen1_click_move_timer = NULL;
   }

   screen1_click_move_active = 0;
   screen1_click_move_dir = 0;
   screen1_click_move_steps = 0;
}

/*
 * 离开 screen_1 前统一清理瞬态状态。
 * 作用：
 * 1) 停止“点击自动居中”定时器，避免切页后继续驱动旧对象；
 * 2) 停止“开机入场完成”定时器，避免回调跨页触发；
 * 3) 清除按压/滑动状态，防止返回后残留手势状态导致索引错乱。
 */
static void Screen1_CleanupBeforeLeave(void)
{
   Screen1_StopClickMove();
   Screen1_StopBootScatterFinishTimer();

   screen1_is_pressing = 0;
   screen1_swipe_consumed = 0;
   screen1_prev_offsets_valid = 0;
   screen1_boot_scatter_animating = 0;
}

/*
 * 点击自动居中定时器回调。
 *
 * 作用：
 * - 每次回调只移动一步（调用一次 update_images）；
 * - 等本步动画基本结束后，再执行下一步；
 * - 直到剩余步数为 0 时自动停止。
 */
static void Screen1_ClickMoveTimerCb(lv_timer_t *timer)
{
   (void)timer;

   /* 仅允许在 screen_1 活动时运行自动居中。离页后立刻停表。 */
   if (lv_scr_act() != guider_ui.screen_1)
   {
      Screen1_StopClickMove();
      return;
   }

   if ((screen1_boot_scatter_animating != 0) ||
       (screen1_click_move_active == 0) ||
       (screen1_click_move_steps == 0))
   {
      Screen1_StopClickMove();
      return;
   }

   update_images(screen1_click_move_dir);
   if (screen1_click_move_steps > 0)
   {
      screen1_click_move_steps--;
   }

   if (screen1_click_move_steps == 0)
   {
      Screen1_StopClickMove();
   }
}

/*
 * 点击非中间图标后，启动“逐步居中”流程。
 *
 * 设计目的：
 * - 不再直接 current_index = target_index（这会绕过你现在最好的回环动效）；
 * - 而是按最短路径，一步一步调用 update_images()，让点击效果和滑动/按钮完全一致。
 */
static void Screen1_StartClickMoveToIndex(uint8_t target_index)
{
   uint8_t current_u8;
   uint8_t step_left_dir;
   uint8_t step_right_dir;

   if (target_index >= IMG_COUNT)
   {
      return;
   }

   if (screen1_boot_scatter_animating != 0)
   {
      return;
   }

   current_u8 = (uint8_t)current_index;
   if (target_index == current_u8)
   {
      return;
   }

   /* 计算两条路径步数：
    * step_left_dir : index 递增路径（MoveDir=1，视觉向左）
    * step_right_dir: index 递减路径（MoveDir=0，视觉向右） */
   step_left_dir = (uint8_t)((target_index + IMG_COUNT - current_u8) % IMG_COUNT);
   step_right_dir = (uint8_t)((current_u8 + IMG_COUNT - target_index) % IMG_COUNT);

   if (step_left_dir <= step_right_dir)
   {
      screen1_click_move_dir = 1;
      screen1_click_move_steps = step_left_dir;
   }
   else
   {
      screen1_click_move_dir = 0;
      screen1_click_move_steps = step_right_dir;
   }

   if (screen1_click_move_steps == 0)
   {
      return;
   }

   screen1_click_move_active = 1;

   if (screen1_click_move_timer != NULL)
   {
      lv_timer_del(screen1_click_move_timer);
      screen1_click_move_timer = NULL;
   }

   /* 点击后先立即走一步，让反馈更跟手。 */
   update_images(screen1_click_move_dir);
   screen1_click_move_steps--;

   if (screen1_click_move_steps == 0)
   {
      Screen1_StopClickMove();
      return;
   }

   screen1_click_move_timer = lv_timer_create(Screen1_ClickMoveTimerCb, SCREEN1_CLICK_STEP_INTERVAL_MS, NULL);
}

/*
 * screen_1 轮播区滑动回调（不依赖 LV_EVENT_GESTURE）：
 * 1) PRESSED：记录按下起点坐标；
 * 2) RELEASED / PRESS_LOST：计算位移，判断是否是有效水平滑动；
 * 3) 有效滑动只触发一步轮播，并标记 swipe_consumed，防止同次触摸误触发点击进入。
 */
static void Screen1_ContSwipeEventCb(lv_event_t *e)
{
   lv_event_code_t code;
   lv_indev_t *indev;
   lv_point_t point;
   lv_coord_t dx;
   lv_coord_t dy;
   lv_coord_t abs_dx;
   lv_coord_t abs_dy;

   if (e == NULL)
   {
      return;
   }

   /* 只有 screen_1 活动时才接收轮播区滑动。 */
   if (lv_scr_act() != guider_ui.screen_1)
   {
      return;
   }

   if ((screen1_click_move_active != 0) || (screen1_boot_scatter_animating != 0))
   {
      /* 自动居中或开机散开过程中，忽略新的滑动输入，避免动画状态冲突。 */
      return;
   }

   code = lv_event_get_code(e);
   indev = lv_indev_get_act();
   if (indev == NULL)
   {
      return;
   }

   if (code == LV_EVENT_PRESSED)
   {
      lv_indev_get_point(indev, &point);
      screen1_press_start_x = point.x;
      screen1_press_start_y = point.y;
      screen1_is_pressing = 1;
      screen1_swipe_consumed = 0;
      return;
   }

   if ((code != LV_EVENT_RELEASED) && (code != LV_EVENT_PRESS_LOST))
   {
      return;
   }

   if (screen1_is_pressing == 0)
   {
      return;
   }

   screen1_is_pressing = 0;
   lv_indev_get_point(indev, &point);

   dx = point.x - screen1_press_start_x;
   dy = point.y - screen1_press_start_y;
   abs_dx = (dx >= 0) ? dx : (lv_coord_t)(-dx);
   abs_dy = (dy >= 0) ? dy : (lv_coord_t)(-dy);

   /* 只接受“明显的水平滑动”，过滤掉点击和竖向拖动。 */
   if ((abs_dx >= SCREEN1_SWIPE_THRESHOLD_PX) && (abs_dx > abs_dy))
   {
      if (dx < 0)
      {
         update_images(1); // 左滑 -> 下一项
      }
      else
      {
         update_images(0); // 右滑 -> 上一项
      }

      screen1_swipe_consumed = 1;
      lv_indev_wait_release(indev);
      return;
   }

   screen1_swipe_consumed = 0;
}

/*
 * 图标点击回调：
 * - 点击中间图标：直接进入对应页面；
 * - 点击非中间图标：先居中，不立即进入页面。
 */
static void Screen1_ImageClickEventCb(lv_event_t *e)
{
   lv_obj_t *target;
   uint8_t target_index;

   if ((e == NULL) || (lv_event_get_code(e) != LV_EVENT_CLICKED))
   {
      return;
   }

   if (lv_scr_act() != guider_ui.screen_1)
   {
      return;
   }

   if ((screen1_click_move_active != 0) || (screen1_boot_scatter_animating != 0))
   {
      /* 自动居中或开机散开进行中，丢弃新点击，避免路径错乱。 */
      return;
   }

   if (screen1_swipe_consumed != 0)
   {
      /* 刚执行过滑动：本次点击事件忽略，避免“滑动后误进入页面”。 */
      screen1_swipe_consumed = 0;
      return;
   }

   target = lv_event_get_target(e);
   target_index = Screen1_GetImageIndex(target);
   if (target_index >= IMG_COUNT)
   {
      return;
   }

   if (target_index == (uint8_t)current_index)
   {
      UpdateScreen(1);
      return;
   }

   Screen1_StartClickMoveToIndex(target_index);
}

/*
 * 启动加载页动画。
 *
 * 这里不修改 GUI Guider 生成文件，而是直接操作 GUI Guider 已经创建好的对象：
 * 1. 将进度条归零
 * 2. 将百分比标签归零
 * 3. 构造“中心向两侧展开”的 logo 显现结构
 * 4. 启动定时器，定时推进加载进度
 *
 * 这样做的好处是：
 * - GUI Guider 仿真时可以直接看到加载过程
 * - 后面重新导出 generated 文件时，这段逻辑不会被覆盖
 */
void StartLoadingScreen(void)
{
   if ((guider_ui.screen == NULL) ||
       (guider_ui.screen_bar_1 == NULL) ||
       (guider_ui.screen_label_1 == NULL))
   {
      return;
   }

   /* 如果之前已经启动过加载定时器，先删除，避免重复运行。 */
   if (loading_timer != NULL)
   {
      lv_timer_del(loading_timer);
      loading_timer = NULL;
   }

   loading_percent = 0;

   Screen_Update_Flags = 0;
   screen1_boot_scatter_pending = 0;
   screen1_boot_scatter_done = 0;
   screen1_boot_scatter_animating = 0;
   Screen1_StopBootScatterFinishTimer();
   Screen1_StopClickMove();

   /* 这里刻意使用 LV_ANIM_OFF，让进度条、百分比文本和 logo 显现严格同步。
    * 如果这里用 LV_ANIM_ON，条形会因为 GUI Guider 设置的动画时间而略微滞后。 */
   lv_bar_set_value(guider_ui.screen_bar_1, 0, LV_ANIM_OFF);
   lv_label_set_text(guider_ui.screen_label_1, "0%");
   LoadingScreen_InitRevealObjects();
   LoadingScreen_UpdateReveal(loading_percent);

   /* 周期性推进进度条，推进到 100% 后再自动切到 screen_1。 */
   loading_timer = lv_timer_create(LoadingScreen_TimerCb, LOADING_TIMER_PERIOD_MS, NULL);
}

/*
 * 删除上一次创建的“logo 裁剪容器”和“logo 子图”。
 * 这么做是为了保证重复进入加载页时，不会把旧对象残留在界面上。
 */
static void LoadingScreen_ResetRevealObjects(void)
{
   if ((loading_logo_mask != NULL) && lv_obj_is_valid(loading_logo_mask))
   {
      lv_obj_del(loading_logo_mask);
   }

   loading_logo_mask = NULL;
   loading_logo_img = NULL;
   loading_logo_x = 0;
   loading_logo_y = 0;
   loading_logo_w = 0;
   loading_logo_h = 0;
}

/*
 * 初始化“从中心向两侧展开”的 logo 显现结构。
 *
 * 实现思路：
 * 1. 先把 GUI Guider 原始的 logo 隐藏掉，它只作为最终位置和图片资源的参考
 * 2. 再创建一个透明裁剪容器 loading_logo_mask
 * 3. 在容器里创建真正显示的 logo 图片 loading_logo_img
 *
 * 之后我们只需要动态改变容器宽度和位置，就能得到“从中心向外展开”的视觉效果。
 */
static void LoadingScreen_InitRevealObjects(void)
{
   const void *logo_src = NULL;

   LoadingScreen_ResetRevealObjects();

   if ((guider_ui.screen == NULL) || (guider_ui.screen_img_1 == NULL))
   {
      return;
   }

   logo_src = lv_img_get_src(guider_ui.screen_img_1);
   if (logo_src == NULL)
   {
      return;
   }

   /* 记录 GUI Guider 中 logo 的最终完整位置和尺寸。
    * 后面 reveal 容器的变化都以这组数据为基准。 */
   loading_logo_x = lv_obj_get_x(guider_ui.screen_img_1);
   loading_logo_y = lv_obj_get_y(guider_ui.screen_img_1);
   loading_logo_w = lv_obj_get_width(guider_ui.screen_img_1);
   loading_logo_h = lv_obj_get_height(guider_ui.screen_img_1);

   /* 移除原始 logo 上可能存在的动画，并将其隐藏。
    * 这样屏幕上只会看到我们自定义的 reveal 效果。 */
   lv_anim_del(guider_ui.screen_img_1, NULL);
   lv_obj_add_flag(guider_ui.screen_img_1, LV_OBJ_FLAG_HIDDEN);

   loading_logo_mask = lv_obj_create(guider_ui.screen);
   lv_obj_clear_flag(loading_logo_mask, LV_OBJ_FLAG_SCROLLABLE);
   lv_obj_set_pos(loading_logo_mask, loading_logo_x + (loading_logo_w / 2), loading_logo_y);
   lv_obj_set_size(loading_logo_mask, 1, loading_logo_h);
   lv_obj_set_style_border_width(loading_logo_mask, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
   lv_obj_set_style_radius(loading_logo_mask, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
   lv_obj_set_style_bg_opa(loading_logo_mask, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
   lv_obj_set_style_pad_top(loading_logo_mask, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
   lv_obj_set_style_pad_bottom(loading_logo_mask, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
   lv_obj_set_style_pad_left(loading_logo_mask, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
   lv_obj_set_style_pad_right(loading_logo_mask, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
   lv_obj_set_style_shadow_width(loading_logo_mask, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
   lv_obj_set_style_clip_corner(loading_logo_mask, true, LV_PART_MAIN | LV_STATE_DEFAULT);

   loading_logo_img = lv_img_create(loading_logo_mask);
   lv_img_set_src(loading_logo_img, logo_src);
   lv_obj_set_pos(loading_logo_img, -(loading_logo_w / 2), 0);
}

/*
 * 根据当前百分比更新 logo 的显现宽度。
 *
 * 核心公式：
 * 1. 先算出当前应该显示的宽度 current_width
 * 2. 再把裁剪容器放到“最终完整 logo 的中心”附近
 * 3. 同时把子图片往左移动同样的裁剪量
 *
 * 这样最终看到的就是：
 * - 0% 时只显示中心极细的一条
 * - 百分比越高，向左右两边展开越多
 * - 100% 时完整显示
 */
static void LoadingScreen_UpdateReveal(uint8_t percent)
{
   lv_coord_t current_width;
   lv_coord_t crop_offset;

   if ((loading_logo_mask == NULL) || !lv_obj_is_valid(loading_logo_mask) ||
       (loading_logo_img == NULL) || !lv_obj_is_valid(loading_logo_img) ||
       (loading_logo_w <= 0) || (loading_logo_h <= 0))
   {
      return;
   }

   current_width = (lv_coord_t)((loading_logo_w * percent) / 100u);
   if (current_width < 1)
   {
      current_width = 1;
   }
   if (current_width > loading_logo_w)
   {
      current_width = loading_logo_w;
   }

   crop_offset = (loading_logo_w - current_width) / 2;

   lv_obj_set_pos(loading_logo_mask, loading_logo_x + crop_offset, loading_logo_y);
   lv_obj_set_size(loading_logo_mask, current_width, loading_logo_h);
   lv_obj_set_pos(loading_logo_img, -crop_offset, 0);
}

/*
 * 加载页定时器回调。
 *
 * 每次回调做两件事：
 * 1. 提高百分比
 * 2. 刷新进度条与文本
 *
 * 当加载到 100% 时，不立即生硬切屏，而是再给一个很短的延时，
 * 让用户看清“100% 已完成”，然后再进入 screen_1。
 */
static void LoadingScreen_TimerCb(lv_timer_t *timer)
{
   if (lv_scr_act() != guider_ui.screen)
   {
      lv_timer_del(timer);
      if (loading_timer == timer)
      {
         loading_timer = NULL;
      }
      return;
   }

   if (loading_percent < 100)
   {
      uint16_t next_percent = loading_percent + LOADING_STEP_PERCENT;
      if (next_percent > 100)
      {
         next_percent = 100;
      }
      loading_percent = (uint8_t)next_percent;

      lv_bar_set_value(guider_ui.screen_bar_1, loading_percent, LV_ANIM_OFF);
      lv_label_set_text_fmt(guider_ui.screen_label_1, "%u%%", loading_percent);
      LoadingScreen_UpdateReveal(loading_percent);
   }

   if (loading_percent >= 100)
   {
      lv_timer_del(timer);
      if (loading_timer == timer)
      {
         loading_timer = NULL;
      }

      /* 用一个单次定时器稍微延迟切屏，这样 100% 会停留一下，更像真正的加载完成效果。 */
      lv_timer_t *switch_timer = lv_timer_create(LoadingScreen_SwitchToMain, LOADING_SCREEN_SWITCH_DELAY_MS, NULL);
      lv_timer_set_repeat_count(switch_timer, 1);
   }
}

/*
 * 从加载页切换到主选择页。
 * screen_1 加载后，GUI Guider 生成的 screen_1_event_handler 会自动调用 create_gui()，
 * 所以这里只需要负责切屏，不需要重复手工初始化主页对象。
 */
static void LoadingScreen_SwitchToMain(lv_timer_t *timer)
{
   lv_timer_del(timer);

   /* 如果用户已经不在加载页，就不再强制切屏。 */
   if (lv_scr_act() != guider_ui.screen)
   {
      return;
   }

   /* 在切到主页前，确保 logo 已经是完整显示状态。 */
   LoadingScreen_UpdateReveal(100);
   screen1_boot_scatter_pending = 1;

   ui_load_scr_animation(&guider_ui,
                         &guider_ui.screen_1,
                         guider_ui.screen_1_del,
                         &guider_ui.screen_del,
                         setup_scr_screen_1,
                         LV_SCR_LOAD_ANIM_FADE_ON,
                         LOADING_SCREEN_FADE_TIME_MS,
                         0,
                         false,
                         true);
}

void update_images(uint8_t MoveDir)
{
   /* 离开 screen_1 后不执行轮播更新，避免跨页操作旧对象。 */
   if (lv_scr_act() != guider_ui.screen_1)
   {
      return;
   }

   if (screen1_boot_scatter_animating != 0)
   {
      return;
   }

   if (MoveDir) // 索引+1（视觉上图标向左移动）
   {            // next
      screen1_last_move_dir = SCREEN1_DIR_LEFT;
      if (current_index < IMG_COUNT - 1)
      {
         current_index++;
      }
      else
      {
         current_index = 0;
      }
   }
   else
   { // 索引-1（视觉上图标向右移动）
      screen1_last_move_dir = SCREEN1_DIR_RIGHT;
      if (current_index > 0)
      {
         current_index--;
      }
      else
      {
         current_index = IMG_COUNT - 1;
      }
   }

   Screen1_ApplyCarouselByCurrentIndex();
}

// Initialize the Main GUI
void create_gui(void)
{
   /* 每次进入 screen_1 都把滑动状态复位，避免跨页面残留状态影响本次点击/滑动。 */
   screen1_is_pressing = 0;
   screen1_swipe_consumed = 0;
   screen1_press_start_x = 0;
   screen1_press_start_y = 0;
   screen1_prev_offsets_valid = 0;
   screen1_last_move_dir = SCREEN1_DIR_NONE;
   screen1_last_label_index = -1;
   Screen1_StopClickMove();
   Screen1_StopBootScatterFinishTimer();

   /*
    * 关键修复：
    * lv_obj_create 默认是可滚动对象，不清掉这个标志时，拖动 cont_1 会触发整页滚动。
    * 这里把 screen_1 / cont_2 / cont_1 都设为不可滚动，确保手势只用于图标轮播。
    */
   lv_obj_clear_flag(guider_ui.screen_1, LV_OBJ_FLAG_SCROLLABLE);
   lv_obj_clear_flag(guider_ui.screen_1_cont_2, LV_OBJ_FLAG_SCROLLABLE);
   lv_obj_clear_flag(guider_ui.screen_1_cont_1, LV_OBJ_FLAG_SCROLLABLE);
   lv_obj_add_flag(guider_ui.screen_1_cont_1, LV_OBJ_FLAG_CLICKABLE);

   // Initialize img array
   imgs[0] = guider_ui.screen_1_img_1;
   imgs[1] = guider_ui.screen_1_img_2;
   imgs[2] = guider_ui.screen_1_img_3;
   imgs[3] = guider_ui.screen_1_img_4;
   imgs[4] = guider_ui.screen_1_img_5; // 新增：把第 5 个图标接入轮播数组
   // Initialize img name array
   /* 对象有效性保护：
    * 如果某个图标对象无效，就先退出，避免出现“只有部分图标能动”的异常。 */
   for (uint8_t i = 0; i < IMG_COUNT; i++)
   {
      if ((imgs[i] == NULL) || !lv_obj_is_valid(imgs[i]))
      {
         return;
      }
   }

   strcpy((char *)imgsName[0], "打点");
   strcpy((char *)imgsName[1], "检测");
   strcpy((char *)imgsName[2], "AD9959");
   strcpy((char *)imgsName[3], "调制");
   strcpy((char *)imgsName[4], "FFT"); // 新增：第 5 个图标显示文案

   for (uint8_t i = 0; i < IMG_COUNT; i++)
   {
      lv_obj_set_size(imgs[i], IMG_WIDTH, IMG_HEIGHT);
      lv_obj_add_flag(imgs[i], LV_OBJ_FLAG_CLICKABLE);
      lv_obj_add_flag(imgs[i], LV_OBJ_FLAG_EVENT_BUBBLE);

      /* 初始化阶段不做动画，直接设定缩放，避免“初始化动画 + 统一渲染动画”重复开销。 */
      lv_img_set_zoom(imgs[i], (i == current_index) ? ImgZoom : 255);
      {
         int raw_offset = i - current_index;
         int offset = Screen1_NormalizeCircularOffset(raw_offset);
         lv_obj_set_pos(imgs[i],
                        (lv_obj_get_width(guider_ui.screen_1_cont_1) / 2) + offset * (IMG_WIDTH + IMG_GAP) - (IMG_WIDTH / 2),
                        (lv_obj_get_height(guider_ui.screen_1_cont_1) / 4)); // 设置初始位置（回环布局）
      }

      /*
       * 防重复绑定：
       * screen_1 每次加载都会调用 create_gui，先 remove 再 add 可以避免同一个回调被重复注册。
       */
      lv_obj_remove_event_cb(imgs[i], Screen1_ImageClickEventCb);
      lv_obj_add_event_cb(imgs[i], Screen1_ImageClickEventCb, LV_EVENT_CLICKED, NULL);
   }

   /*
    * 绑定轮播区滑动回调：
    * 用 LV_EVENT_ALL + 回调内 switch 过滤，这样一次绑定即可处理 PRESSED/RELEASED/PRESS_LOST。
    */
   lv_obj_remove_event_cb(guider_ui.screen_1_cont_1, Screen1_ContSwipeEventCb);
   lv_obj_add_event_cb(guider_ui.screen_1_cont_1, Screen1_ContSwipeEventCb, LV_EVENT_ALL, NULL);

   // Set name label
   lv_label_set_text(guider_ui.screen_1_img_label, (char *)imgsName[current_index]);
   lv_obj_align(guider_ui.screen_1_img_label, LV_ALIGN_BOTTOM_MID, 0, -20);
   screen1_last_label_index = (int8_t)current_index;

   if ((screen1_boot_scatter_pending == 1) && (screen1_boot_scatter_done == 0))
   {
      /* 开机首次进入：播放“仅中间弹出”的入场动画。 */
      Screen1_StartBootScatterAnimation();
   }
   else if (screen1_boot_scatter_pending == 2)
   {
      /* 子页返回主页：5 图标统一从右边滑入到当前布局。 */
      Screen1_StartReturnSlideInAnimation();
   }
   else
   {
      screen1_boot_scatter_animating = 0;
      /* 普通进入：直接按当前索引渲染。 */
      Screen1_ApplyCarouselByCurrentIndex();
   }
}

void UpdateScreen(uint8_t MoveDir)
{
   lv_obj_t *active_screen;

   if (screen1_boot_scatter_animating != 0)
   {
      return;
   }

   active_screen = lv_scr_act();
   if (MoveDir != 0)
   {
      uint8_t index_new = current_index;

      /* 从 screen_1 进入子页前，先清理轮播状态，避免跨页残留。 */
      Screen1_CleanupBeforeLeave();

      switch (index_new)
      {
      case 0:
         ui_load_scr_animation(&guider_ui, &guider_ui.screen_1_1, guider_ui.screen_1_1_del, &guider_ui.screen_1_del, setup_scr_screen_1_1, LV_SCR_LOAD_ANIM_FADE_ON, AniTime, 0, false, true);
         Screen_Update_Flags |= FLAG_UPDATE_SCR_1_1;
         break;
      case 1:
         ui_load_scr_animation(&guider_ui, &guider_ui.screen_1_2, guider_ui.screen_1_2_del, &guider_ui.screen_1_del, setup_scr_screen_1_2, LV_SCR_LOAD_ANIM_FADE_ON, AniTime, 0, false, true);
         Screen_Update_Flags |= FLAG_UPDATE_SCR_1_2;
         break;
      case 2:
         ui_load_scr_animation(&guider_ui, &guider_ui.screen_1_3, guider_ui.screen_1_3_del, &guider_ui.screen_1_del, setup_scr_screen_1_3, LV_SCR_LOAD_ANIM_FADE_ON, AniTime, 0, false, true);
         Screen_Update_Flags |= FLAG_UPDATE_SCR_1_3;
         break;
      case 3:
         ui_load_scr_animation(&guider_ui, &guider_ui.screen_1_4, guider_ui.screen_1_4_del, &guider_ui.screen_1_del, setup_scr_screen_1_4, LV_SCR_LOAD_ANIM_FADE_ON, AniTime, 0, false, true);
         Screen_Update_Flags |= FLAG_UPDATE_SCR_1_4;
         break;
      case 4:
         ui_load_scr_animation(&guider_ui, &guider_ui.screen_1_5, guider_ui.screen_1_5_del, &guider_ui.screen_1_del, setup_scr_screen_1_5, LV_SCR_LOAD_ANIM_FADE_ON, AniTime, 0, false, true);
         Screen_Update_Flags |= FLAG_UPDATE_SCR_1_5;
         break;
      default:
         break;
      }
      return;
   }

   if (active_screen == guider_ui.screen_1_1)
   {
      screen1_boot_scatter_pending = 2;
      ui_load_scr_animation(&guider_ui, &guider_ui.screen_1, guider_ui.screen_1_del, &guider_ui.screen_1_1_del, setup_scr_screen_1, LV_SCR_LOAD_ANIM_MOVE_TOP, AniTime, 0, false, true);
      Screen_Update_Flags = 0;
      return;
   }
   if (active_screen == guider_ui.screen_1_2)
   {
      screen1_boot_scatter_pending = 2;
      ui_load_scr_animation(&guider_ui, &guider_ui.screen_1, guider_ui.screen_1_del, &guider_ui.screen_1_2_del, setup_scr_screen_1, LV_SCR_LOAD_ANIM_MOVE_TOP, AniTime, 0, false, true);
      Screen_Update_Flags = 0;
      return;
   }
   if (active_screen == guider_ui.screen_1_3)
   {
      screen1_boot_scatter_pending = 2;
      ui_load_scr_animation(&guider_ui, &guider_ui.screen_1, guider_ui.screen_1_del, &guider_ui.screen_1_3_del, setup_scr_screen_1, LV_SCR_LOAD_ANIM_MOVE_TOP, AniTime, 0, false, true);
      Screen_Update_Flags = 0;
      return;
   }
   if (active_screen == guider_ui.screen_1_4)
   {
      screen1_boot_scatter_pending = 2;
      ui_load_scr_animation(&guider_ui, &guider_ui.screen_1, guider_ui.screen_1_del, &guider_ui.screen_1_4_del, setup_scr_screen_1, LV_SCR_LOAD_ANIM_MOVE_TOP, AniTime, 0, false, true);
      Screen_Update_Flags = 0;
      return;
   }
   if (active_screen == guider_ui.screen_1_5)
   {
      screen1_boot_scatter_pending = 2;
      ui_load_scr_animation(&guider_ui, &guider_ui.screen_1, guider_ui.screen_1_del, &guider_ui.screen_1_5_del, setup_scr_screen_1, LV_SCR_LOAD_ANIM_MOVE_TOP, AniTime, 0, false, true);
      Screen_Update_Flags = 0;
      return;
   }

   return;
}

// 1. 初始化调试标签 (只调用一次)
void Debug_Init_FlagLabel(void)
{
   // 关键点：使用 lv_layer_top()，让它悬浮在所有屏幕之上
   debug_label = lv_label_create(lv_layer_top());

   // 设置位置在左上角
   lv_obj_set_pos(debug_label, 5, 5);

   // 设置颜色为红色，显眼
   lv_obj_set_style_text_color(debug_label, lv_color_make(255, 0, 0), 0);

   // 设置字体 (确保你的工程里有这个字体，或者换成 lv_font_montserrat_14 等)
   // 如果没有特定字体，默认字体也能显示 ASCII
   // lv_obj_set_style_text_font(debug_label, &lv_font_montserrat_16, 0);

   lv_label_set_text(debug_label, "Debug: Init...");
}

// 2. 刷新调试标签 (在 while(1) 里调用)
/*
 * 统一修正 screen_1_3 的入口默认页：
 * 1) 外层 tabview_1 -> “通道”(索引 0)
 * 2) 内层 tabview_2 -> “通道0”(索引 0)
 *
 * 设计要点：
 * - 只在当前活动屏是 screen_1_3 时执行。
 * - 每次进入 screen_1_3 只强制一次，避免无意义重复调用。
 * - 离开 screen_1_3 后自动复位标志位，下次再进入时重新强制。
 */
#if LV_USE_TABVIEW
/*
 * 在 screen_1_3 对象树中递归查找第 N 个 TabView。
 * 这样做可以避免直接依赖 GUI Guider 生成结构体成员名，兼容不同导出版本。
 */
static lv_obj_t *FindNthTabviewRecursive(lv_obj_t *root, uint8_t target_index, uint8_t *current_index)
{
   uint32_t child_cnt;
   uint32_t i;

   if ((root == NULL) || !lv_obj_is_valid(root) || (current_index == NULL))
   {
      return NULL;
   }

   if (lv_obj_check_type(root, &lv_tabview_class))
   {
      if (*current_index == target_index)
      {
         return root;
      }
      (*current_index)++;
   }

   child_cnt = lv_obj_get_child_cnt(root);
   for (i = 0; i < child_cnt; i++)
   {
      lv_obj_t *child = lv_obj_get_child(root, i);
      lv_obj_t *found = FindNthTabviewRecursive(child, target_index, current_index);
      if (found != NULL)
      {
         return found;
      }
   }

   return NULL;
}

/* 获取 screen_1_3 下第 N 个 TabView：0=外层，1=内层。 */
static lv_obj_t *FindNthTabviewOnScreen13(uint8_t target_index)
{
   uint8_t current_index = 0;
   return FindNthTabviewRecursive(guider_ui.screen_1_3, target_index, &current_index);
}

/*
 * 把 screen_1_3 下能找到的所有 TabView 都复位到索引 0。
 * 这里扫描多个 TabView，能兼容你后续继续在不同页签内新增内层 TabView 的情况。
 */
static void ApplyTabResetRecursive(lv_obj_t *root)
{
   uint8_t tab_index;
   (void)root;

   for (tab_index = 0; tab_index < 12; tab_index++)
   {
      lv_obj_t *tabview = FindNthTabviewOnScreen13(tab_index);
      if ((tabview == NULL) || !lv_obj_is_valid(tabview))
      {
         break;
      }
      lv_tabview_set_act(tabview, 0, LV_ANIM_OFF);
   }
}

/* 延时再修正一次，覆盖 screen_loaded 后可能发生的状态回写。 */
static void Screen13TabFixTimerCb(lv_timer_t *timer)
{
   (void)timer;

   if (screen_1_3_tab_fix_timer != NULL)
   {
      lv_timer_del(screen_1_3_tab_fix_timer);
      screen_1_3_tab_fix_timer = NULL;
   }

   if ((lv_scr_act() == guider_ui.screen_1_3) &&
       (guider_ui.screen_1_3 != NULL) &&
       lv_obj_is_valid(guider_ui.screen_1_3))
   {
      ApplyTabResetRecursive(guider_ui.screen_1_3);
   }
}
#endif

static void EnsureScreen13DefaultTabs(void)
{
   if (lv_scr_act() != guider_ui.screen_1_3)
   {
      screen_1_3_tab_forced_once = 0;
      if (screen_1_3_tab_fix_timer != NULL)
      {
         lv_timer_del(screen_1_3_tab_fix_timer);
         screen_1_3_tab_fix_timer = NULL;
      }
      return;
   }

   if (screen_1_3_tab_forced_once != 0)
   {
      return;
   }

#if LV_USE_TABVIEW
   if ((guider_ui.screen_1_3 != NULL) && lv_obj_is_valid(guider_ui.screen_1_3))
   {
      /* 先立即修正一次。 */
      ApplyTabResetRecursive(guider_ui.screen_1_3);

      /* 再延时 30ms 修正一次，处理加载后状态覆盖。 */
      if (screen_1_3_tab_fix_timer != NULL)
      {
         lv_timer_del(screen_1_3_tab_fix_timer);
      }
      screen_1_3_tab_fix_timer = lv_timer_create(Screen13TabFixTimerCb, 30, NULL);
      if (screen_1_3_tab_fix_timer != NULL)
      {
         lv_timer_set_repeat_count(screen_1_3_tab_fix_timer, 1);
      }
   }
#endif

   screen_1_3_tab_forced_once = 1;
}

void Debug_Update_FlagLabel(void)
{
   static uint8_t last_flags = 0xFFu;

   /* 借助现有调用链自动修正 screen_1_3 入口默认 tab，不改 generated 事件代码。 */
   EnsureScreen13DefaultTabs();

   if (debug_label != NULL)
   {
      if (last_flags == Screen_Update_Flags)
      {
         return;
      }
      last_flags = Screen_Update_Flags;

      // 显示格式：Hex值 (二进制位)
      // 例如：Flags: 0x01 (Screen1.1需刷新)
      lv_label_set_text_fmt(debug_label, "Flags: 0x%05b", Screen_Update_Flags);
   }
}
