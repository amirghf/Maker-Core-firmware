#pragma once
// تنظیمات دستگاه MakerCore (مثل Configuration.h در مارلین).
// همه مقدارهای قابل تنظیم دستگاه اینجا هستند. بعد از هر تغییر باید دوباره بیلد کرد.
// این فایل فقط عدد و انتخاب دارد و هیچ include ای ندارد.
// نسخه و نام فرمویر در mc_version.h است.

// ===================== انتخاب برد و پروفایل (بند ۱۵.۱ و ۱۵.۲) =====================
// شناسه بردهای پشتیبانی‌شده (برد جدید یک شناسه تازه با عدد بعدی می‌گیرد).
#define MC_BOARD_ID_MW_X1     1
// برد انتخاب‌شده برای این بیلد. باید با پروژه CubeIDE که بیلد می‌شود یکی باشد
// (هر برد پروژه CubeIDE خودش را در boards/<نام برد>/cubemx دارد).
#define MC_BOARD_SELECTED     MC_BOARD_ID_MW_X1

// هر برد باید همه ماکروهای این بلوک پروفایل را تعریف کند.
#if (MC_BOARD_SELECTED == MC_BOARD_ID_MW_X1)

// --- مکانیک (بند ۵.۸) ---
#define MC_STEPS_PER_MM_X   40.80f
#define MC_STEPS_PER_MM_Y   393.01f
#define MC_STEPS_PER_MM_Z   399.48f
#define MC_STEPS_PER_MM_E   100.0f

#define MC_X_DIR_INVERT   0   // وارونه‌سازی جهت موتور X (0 = عادی، 1 = برعکس)
#define MC_Y_DIR_INVERT   1   // وارونه‌سازی جهت موتور Y (0 = عادی، 1 = برعکس). بند 6.3: سوئیچ Y جلوی دستگاه است
#define MC_Z_DIR_INVERT   0   // وارونه‌سازی جهت موتور Z (0 = عادی، 1 = برعکس)
#define MC_E_DIR_INVERT   1   // وارونه‌سازی جهت موتور اکسترودر E (0 = عادی، 1 = برعکس). بند 11.3: جهت قبلی برعکس بود

// --- حدود نرم‌افزاری (بند ۵.۱۰) ---
#define MC_SOFT_MAX_X_MM    240.0f
#define MC_SOFT_MAX_Y_MM    200.0f
#define MC_SOFT_MAX_Z_MM    200.0f

// --- هومینگ (بند ۶.۳ و ۶.۷) ---
#define MC_HOME_MAX_X_MM        260.0f
#define MC_HOME_MAX_Y_MM        210.0f
#define MC_HOME_MAX_Z_MM        210.0f
#define MC_SAFE_HOME_X_MM       100.0f
#define MC_SAFE_HOME_Y_MM       100.0f

// --- پراب (بند ۶.۵ و ۶.۶) ---
// ---------------------------------------------------------------------------
// BLTouch position relative to the nozzle (same idea as NOZZLE_TO_PROBE_OFFSET in Marlin).
// Default values below; M851 changes them at run time and M500 saves them.
// Real offset on this machine: X = -30 mm, Y = +39 mm, Z = -1.95 mm.
//
//   probe position = nozzle position + offset        (X and Y)
//
// Axis directions on THIS machine:  X+ = LEFT,  Y+ = FRONT (toward the user),  Z+ = UP.
//
// Top view, as seen when standing in FRONT of the machine:
//
//                   BACK  (Y-)
//          +------------------------------+
//          |                              |
//          |     [1]              [2]     |
//          |                              |
//   LEFT   |              N               |   RIGHT
//   (X+)   |                              |   (X-)
//          |                              |
//          |     [3]              [4]     |
//          |                              |
//          +------------------------------+
//                   FRONT (Y+)
//
//   N = nozzle (reference point).
//   [1] X offset +, Y offset - : probe is LEFT  and BEHIND   the nozzle
//   [2] X offset -, Y offset - : probe is RIGHT and BEHIND   the nozzle
//   [3] X offset +, Y offset + : probe is LEFT  and IN FRONT of the nozzle
//   [4] X offset -, Y offset + : probe is RIGHT and IN FRONT of the nozzle   <-- this machine (-30, +39)
//
// Z offset:
//   Height of the probe trigger point relative to the nozzle tip.
//   Negative = the probe tip is BELOW the nozzle tip (normal for a BLTouch).
//   So when the probe triggers, the nozzle is |Z offset| ABOVE the bed.
//   Example: Z = -1.95 -> nozzle is 1.95 mm above the bed at trigger time,
//   and after G28 the firmware sets Z = +1.95.
//   Set it with the paper method, then M851 Z.. and M500.
//
// Mesh point count (X and Y) is in section 32 (MC_MESH_POINTS_X, MC_MESH_POINTS_Y).
// ---------------------------------------------------------------------------
#define MC_PROBE_OFFSET_X_MM       -30.0f
#define MC_PROBE_OFFSET_Y_MM        39.0f
#define MC_PROBE_OFFSET_Z_MM       -1.95f  // مقدار بعد از تنظیم با کاغذ روی دستگاه واقعی، بعد از تغییر طول نازل

#define MC_PROBE_SAFE_MIN_X_MM      5.0f
#define MC_PROBE_SAFE_MAX_X_MM      185.0f
#define MC_PROBE_SAFE_MIN_Y_MM      5.0f
#define MC_PROBE_SAFE_MAX_Y_MM      185.0f

// --- مش (بند ۱۴.۳) ---
#define MC_MESH_BED_X_MIN_MM            0.0f    // لبه‌های شیشه 200 در 200 در مختصات «موقعیت سنسور» (میلی‌متر؛ اندازه‌گیری تقریبی و محافظه‌کارانه، اگر دقیق‌تر اندازه‌گیری شد عوض شد)
#define MC_MESH_BED_X_MAX_MM            190.0f
#define MC_MESH_BED_Y_MIN_MM            0.0f
#define MC_MESH_BED_Y_MAX_MM            190.0f

// --- دما (بند ۴) ---
#define MC_HOTEND_MIN_TEMP_C        5
#define MC_HOTEND_MAX_TEMP_C        275
#define MC_BED_MIN_TEMP_C           5
#define MC_BED_MAX_TEMP_C           130
#define MC_HOTEND_PID_KP            20.0f
#define MC_HOTEND_PID_KI            1.0f
#define MC_HOTEND_PID_KD            100.0f

// --- تراشه‌ها و سیم‌کشی برد ---
#define MC_EEPROM_I2C_ADDR          0x50    // آدرس I2C هفت‌بیتی تراشه AT24C32D (A0 تا A2 به GND)
#define MC_EEPROM_SIZE_BYTES        4096    // ظرفیت تراشه به بایت (32 کیلوبیت)
#define MC_EEPROM_PAGE_BYTES        32      // اندازه صفحه نوشتن به بایت (یک نوشتن نباید از مرز صفحه رد شود)

#define MC_SD_DET_ACTIVE_LEVEL   0       // سطح پین PD12 وقتی کارت هست (0 = LOW، 1 = HIGH)
#define MC_SD_FAST_PRESCALER     8       // تقسیم‌کننده سرعت بالای SPI3 (8 = حدود 5.25 مگابیت بر ثانیه با کلاک 42 مگاهرتز APB1)

#else
#error "MC_BOARD_SELECTED: پروفایل این برد در config/mc_config.h تعریف نشده است."
#endif

// ===================== ۱. مکانیک (بند ۵.۸) =====================
// (مقدار در پروفایل برد بالای فایل است: MC_STEPS_PER_MM_X)
// (مقدار در پروفایل برد بالای فایل است: MC_STEPS_PER_MM_Y)
// (مقدار در پروفایل برد بالای فایل است: MC_STEPS_PER_MM_Z)
// (مقدار در پروفایل برد بالای فایل است: MC_STEPS_PER_MM_E)
// (مقدار در پروفایل برد بالای فایل است: MC_X_DIR_INVERT)
// (مقدار در پروفایل برد بالای فایل است: MC_Y_DIR_INVERT)
// (مقدار در پروفایل برد بالای فایل است: MC_Z_DIR_INVERT)
// (مقدار در پروفایل برد بالای فایل است: MC_E_DIR_INVERT)

// ===================== ۲. حدود نرم‌افزاری (بند ۵.۱۰) =====================
// اندازه مسیر قابل استفاده بعد از هومینگ (میلی‌متر).
#define MC_SOFT_MIN_MM      0.0f
// (مقدار در پروفایل برد بالای فایل است: MC_SOFT_MAX_X_MM)
// (مقدار در پروفایل برد بالای فایل است: MC_SOFT_MAX_Y_MM)
// (مقدار در پروفایل برد بالای فایل است: MC_SOFT_MAX_Z_MM)

// ===================== ۳. سرعت و شتاب (بند ۵.۸ و ۵.۱۱) =====================
// حداکثر سرعت هر محور (میلی‌متر بر ثانیه). Y عمداً 5 است (برابر حدود 2000 گام بر ثانیه)؛
// بعد از تست مکانیک می‌شود زیادش کرد.
#define MC_MAX_FEED_X_MM_S      20.0f
#define MC_MAX_FEED_Y_MM_S      5.0f
#define MC_MAX_FEED_Z_MM_S      4.0f
#define MC_MAX_FEED_E_MM_S      10.0f
// شتاب (میلی‌متر بر ثانیه مجذور)
#define MC_ACCEL_PRINT_MM_S2    100.0f
#define MC_ACCEL_RETRACT_MM_S2  100.0f
#define MC_ACCEL_TRAVEL_MM_S2   100.0f
// حداقل سرعت (M205 S) و فید پیش‌فرض G1 (میلی‌متر بر دقیقه)
#define MC_MIN_FEED_MM_S        1.0f
#define MC_DEFAULT_FEED_MM_MIN  1500.0f
// انحراف گوشه برنامه‌ریز (میکرومتر)
#define MC_JUNCTION_DEVIATION_UM 50U
#define MC_MOTION_ARM_AT_BOOT          1     // مقدار اولیه mc_dbg_80_mv_arm بعد از بوت: 1 = حرکت مجاز (دکمه‌های نمایشگر و G-code کار می‌کنند)، 0 = حرکت تا نوشتن 1 در Live Expressions ممنوع

// ===================== ۴. هومینگ (بند ۶.۳ و ۶.۷) =====================
// (مقدار در پروفایل برد بالای فایل است: MC_HOME_MAX_X_MM)
// (مقدار در پروفایل برد بالای فایل است: MC_HOME_MAX_Y_MM)
// (مقدار در پروفایل برد بالای فایل است: MC_HOME_MAX_Z_MM)
// سرعت مرحله سریع (میلی‌متر بر ثانیه). سقف عملی هر محور 2000 گام بر ثانیه است.
#define MC_HOME_FAST_X_MM_S     10.0f
#define MC_HOME_FAST_Y_MM_S     4.0f
#define MC_HOME_FAST_Z_MM_S     2.0f
// سرعت مرحله آهسته و عقب‌نشینی (میلی‌متر بر ثانیه)
#define MC_HOME_SLOW_X_MM_S     2.0f
#define MC_HOME_SLOW_Y_MM_S     1.0f
#define MC_HOME_SLOW_Z_MM_S     0.5f
// فاصله عقب‌نشینی بین مرحله سریع و آهسته (میلی‌متر)
#define MC_HOME_BACKOFF_X_MM    5.0f
#define MC_HOME_BACKOFF_Y_MM    5.0f
#define MC_HOME_BACKOFF_Z_MM    3.0f
// (مقدار در پروفایل برد بالای فایل است: MC_SAFE_HOME_X_MM)
// (مقدار در پروفایل برد بالای فایل است: MC_SAFE_HOME_Y_MM)
// بالا بردن Z در شروع G28 قبل از حرکت دیگر محورها (میلی‌متر و سرعت به میلی‌متر بر ثانیه) (بند ۶.۳ و ۶.۷)
// وقتی Z هوم‌نشده است نسبی و فقط یک‌بار؛ وقتی Z هوم‌شده است تا همین ارتفاع مطلق
#define MC_HOME_Z_LIFT_MM                 20.0f
#define MC_HOME_Z_LIFT_MM_S               2.0f
#define MC_HOME_Z_LIFT_FORGET_ON_DISABLE  0     // 0 = وقتی درایور Z خاموش شد، «بالا رفته» را فراموش نکن. 1 = فراموش کن (برای پرینتری که Z بدون برق پایین می‌افتد) (بند ۶.۳ و ۶.۷)

// سنسور هومینگ Z: 1 = BLTouch ، 2 = لیمیت‌سوئیچ Z.
// فعلاً فقط BLTouch پیاده‌سازی و روی دستگاه تست شده است. حالت 2 هنوز نوشته نشده
// و روی این برد قابل تست نیست (سیگنال BLTouch روی همان ورودی Z-min است).
#define MC_Z_SENSOR_BLTOUCH     1
#define MC_Z_SENSOR_ENDSTOP     2
#define MC_Z_HOME_SENSOR        MC_Z_SENSOR_BLTOUCH
#if (MC_Z_HOME_SENSOR != MC_Z_SENSOR_BLTOUCH)
#error "MC_Z_HOME_SENSOR: فعلاً فقط BLTouch پشتیبانی می‌شود (مقدار 1)."
#endif

// ===================== ۵. پراب BLTouch و G30 (بند ۶.۵ و ۶.۶) =====================
#define MC_PROBE_MAX_MM             10.0f   // سقف مسافت پایین‌رفتن در G30
#define MC_PROBE_APPROACH_MM_S      1.0f    // سرعت پایین‌رفتن تا برخورد
#define MC_PROBE_RETURN_MM_S        2.0f    // سرعت برگشت به ارتفاع شروع
// (مقدار در پروفایل برد بالای فایل است: MC_PROBE_OFFSET_X_MM)
// (مقدار در پروفایل برد بالای فایل است: MC_PROBE_OFFSET_Y_MM)
// (مقدار در پروفایل برد بالای فایل است: MC_PROBE_OFFSET_Z_MM)
// حد مجاز قدر مطلق آفست
#define MC_PROBE_OFFSET_XY_LIMIT_MM 50.0f
#define MC_PROBE_OFFSET_Z_LIMIT_MM  20.0f
// (مقدار در پروفایل برد بالای فایل است: MC_PROBE_SAFE_MIN_X_MM)
// (مقدار در پروفایل برد بالای فایل است: MC_PROBE_SAFE_MAX_X_MM)
// (مقدار در پروفایل برد بالای فایل است: MC_PROBE_SAFE_MIN_Y_MM)
// (مقدار در پروفایل برد بالای فایل است: MC_PROBE_SAFE_MAX_Y_MM)
// زمان‌بندی BLTouch (میلی‌ثانیه)
#define MC_BLTOUCH_HOLD_MS          500U    // مدت پالس هر فرمان
#define MC_BLTOUCH_SETTLE_MS        300U    // صبر بعد از Deploy و Stow
#define MC_BLTOUCH_SELFTEST_MS      3000U   // صبر بعد از SelfTest
#define MC_BLTOUCH_ALARM_MS         500U    // صبر بعد از AlarmRelease

// ===================== ۶. لیمیت‌سوئیچ‌ها (بند ۶.۱) =====================
#define MC_ENDSTOP_DEBOUNCE_MS      5U      // حداقل مدت پایداری سیگنال

// ===================== ۷. درایور موتورها =====================
// خاموشی خودکار درایورها بعد از این مدت بیکاری (میلی‌ثانیه). بعداً با M84 و تنظیمات کامل می‌شود.
#define MC_STEPPER_IDLE_DISABLE_MS  30000U

// ===================== ۸. دما (بند ۴) =====================
// همه دماها به درجه سانتی‌گراد.
// (مقدار در پروفایل برد بالای فایل است: MC_HOTEND_MIN_TEMP_C)
// (مقدار در پروفایل برد بالای فایل است: MC_HOTEND_MAX_TEMP_C)
#define MC_HOTEND_TARGET_BUFFER_C   15
// (مقدار در پروفایل برد بالای فایل است: MC_BED_MIN_TEMP_C)
// (مقدار در پروفایل برد بالای فایل است: MC_BED_MAX_TEMP_C)
#define MC_BED_TARGET_BUFFER_C      10
// حداقل دمای اکستروژن (M302)
#define MC_EXTRUDE_MIN_TEMP_C       170
// (مقدار در پروفایل برد بالای فایل است: MC_HOTEND_PID_KP)
// (مقدار در پروفایل برد بالای فایل است: MC_HOTEND_PID_KI)
// (مقدار در پروفایل برد بالای فایل است: MC_HOTEND_PID_KD)
// حفاظت‌ها: watch heating (زمان دوره بر حسب ثانیه، افزایش لازم و هیسترزیس بر حسب درجه)
#define MC_HOTEND_WATCH_PERIOD_S    20U
#define MC_HOTEND_WATCH_RISE_C      2
#define MC_HOTEND_RUNAWAY_HYST_C    4
#define MC_HOTEND_RUNAWAY_PERIOD_S  40U
#define MC_HOTEND_FAILED_PERIOD_S   600U
#define MC_BED_WATCH_PERIOD_S       60U
#define MC_BED_WATCH_RISE_C         2
#define MC_BED_RUNAWAY_HYST_C       4
#define MC_BED_RUNAWAY_PERIOD_S     60U
#define MC_BED_FAILED_PERIOD_S      1800U
// انتظار برای دما (M109 و M190): پنجره ±درجه، و مدت ماندن داخل پنجره (میلی‌ثانیه)
#define MC_TEMP_WAIT_WINDOW_C       1
#define MC_TEMP_WAIT_RESIDENCY_MS   10000U
// M303: تعداد چرخه و زمان کل پیش‌فرض
#define MC_AUTOTUNE_CYCLES_DEFAULT  5
#define MC_AUTOTUNE_TIMEOUT_S       1200U

// ===================== ۹. ارتباط با کامپیوتر (بند ۳) =====================
// فاصله پیام echo:busy: processing در دستور طولانی (میلی‌ثانیه)
#define MC_BUSY_REPLY_INTERVAL_MS   2000U

// ===================== ۱۰. ذخیره‌سازی EEPROM (بند ۷.۱) =====================
// (مقدار در پروفایل برد بالای فایل است: MC_EEPROM_I2C_ADDR)
// (مقدار در پروفایل برد بالای فایل است: MC_EEPROM_SIZE_BYTES)
// (مقدار در پروفایل برد بالای فایل است: MC_EEPROM_PAGE_BYTES)
#define MC_EEPROM_I2C_TIMEOUT_MS    20      // حداکثر زمان یک انتقال I2C (میلی‌ثانیه)
#define MC_EEPROM_WRITE_TIMEOUT_MS  25      // حداکثر انتظار تراشه بعد از هر نوشتن (میلی‌ثانیه؛ زمان واقعی حدود 5)
#define MC_EEPROM_POLL_PERIOD_MS    2       // دوره وظیفه درایور (میلی‌ثانیه)
#define MC_EEPROM_TEST_ADDR         4032    // شروع «ناحیه تست» (آخرین 64 بایت حافظه؛ فقط فرمان‌های آزمایشی اینجا می‌نویسند)
#define MC_EEPROM_TEST_LEN          64      // اندازه ناحیه تست به بایت
#define MC_EEPROM_TEST_MIS_OFFSET   20      // فاصله شروع نوشتن «نامرتب» از ابتدای ناحیه تست (برای رد شدن از مرز صفحه)
#define MC_EEPROM_TEST_MIS_LEN      40      // طول نوشتن «نامرتب» (بایت)

// ===================== ۱۱. ذخیره‌سازی سخت‌دار تنظیمات (بند ۷.۲) =====================
#define MC_SETTINGS_SLOT_A_ADDR          0       // آدرس شروع اسلات A در EEPROM (بایت)
#define MC_SETTINGS_SLOT_B_ADDR          256     // آدرس شروع اسلات B در EEPROM (بایت؛ باید بعد از پایان اسلات A باشد)
#define MC_SETTINGS_SLOT_BYTES           256     // اندازه هر اسلات به بایت (سرآیند + داده؛ ناحیه تست 4032 تا 4095 نباید با اسلات‌ها هم‌پوشانی داشته باشد)
#define MC_SETTINGS_HEADER_BYTES         16      // اندازه سرآیند هر اسلات به بایت (ثابت فرمت؛ عوض نشود)
#define MC_SETTINGS_MAGIC                0x4D43534EUL  // عدد شناسایی اسلات (حروف MCSN)
#define MC_SETTINGS_FORMAT_VERSION       1       // نسخه فرمت ذخیره‌سازی (اگر ساختار عوض شد زیاد شود)
#define MC_SETTINGS_TEST_PAYLOAD_LEN     48      // طول داده آزمایشی برای فرمان‌های تست (بایت)
#define MC_SETTINGS_POLL_PERIOD_MS       5       // دوره وظیفه settings_store (میلی‌ثانیه)
#define MC_SETTINGS_STEP_TIMEOUT_MS      500     // حداکثر زمان هر مرحله (خواندن یا نوشتن یک اسلات) به میلی‌ثانیه

// ===================== ۱۲. تنظیمات و ذخیره‌سازی M500 تا M503 (بند ۷.۳) =====================
#define MC_CFG_PAYLOAD_VERSION           2       // نسخه قالب داده تنظیمات (اگر چیدمان مقدارها عوض شد زیاد شود)
#define MC_CFG_CMD_TIMEOUT_MS            3000    // حداکثر زمان انتظار M500 و M501 برای تمام‌شدن کار، به میلی‌ثانیه
#define MC_CFG_BOOT_TIMEOUT_MS           3000    // حداکثر زمان خواندن خودکار تنظیمات هنگام بوت (میلی‌ثانیه)؛ بعد از آن پیش‌فرض‌ها می‌مانند (بند ۷.۴)
#define MC_CFG_BOOT_POLL_MS              10      // دوره وظیفه خواندن خودکار تنظیمات هنگام بوت (میلی‌ثانیه) (بند ۷.۴)

// ===================== ۱۳. صفحه اصلی (بند ۸.۶ و ۸.۷) =====================
#define MC_UI_POLL_MS            20      // دوره وظیفه صفحه اصلی (میلی‌ثانیه). در هر دور فقط یک مرحله یا یک فیلد نقاشی می‌شود
#define MC_UI_SPLASH_HOLD_MS     2000    // مدت نمایش اسپلش قبل از رفتن به صفحه اصلی (میلی‌ثانیه)
#define MC_DEVICE_NAME           "MakerCore"   // نام دستگاه که در نوار بالای صفحه اصلی نشان داده می‌شود. کاربر آن را عوض می‌کند. حداکثر ۲۴ کاراکتر انگلیسی (بیشتر بریده می‌شود)
#define MC_UI_TEMP_NEAR_X10      30      // اختلاف مجاز دمای فعلی با هدف برای نمایش READY، برحسب دهم درجه (30 = 3.0 درجه). بیشتر از آن HEAT یا COOL
#define MC_UI_HOME_MSG_MS        3000    // مدت نمایش پیام علت رد شدن دکمه‌های صفحه اصلی در نوار بالا (میلی‌ثانیه)
#define MC_UI_HOME_MOVE_HOLD_MS  150     // بعد از آخرین پالس STEP یک محور، تا این مدت «در حال حرکت» حساب می‌شود (میلی‌ثانیه)
#define MC_UI_HOME_ARROW_FLIP_MASK 0     // برعکس‌کردن شکل فلش‌ها برای هر محور: بیت 0 = X، 1 = Y، 2 = Z، 3 = E (1 = جهت مثبت فلش چپ یا پایین)
#define MC_UI_SCREEN_SLEEP_MS    60000   // مقدار پیش‌فرض مدت بیکاری تا خاموشی نمایشگر (میلی‌ثانیه) تا وقتی از صفحه DISPLAY ذخیره نشده باشد. 0 = هیچ‌وقت خاموش نشود
#define MC_UI_MENU_EXIT_MS         30000   // مقدار پیش‌فرض مدت بیکاری تا برگشت خودکار از منو و صفحه‌های داخلی به صفحه اصلی (میلی‌ثانیه). 0 = هیچ‌وقت
#define MC_UI_DISP_MAX_S           3600    // سقف مجاز هر دو زمان ذخیره‌شده در صفحه DISPLAY (ثانیه)
#define MC_UI_DISP_SAVE_DELAY_MS   1000    // مکث بعد از آخرین تغییر در صفحه DISPLAY تا ذخیره در EEPROM (میلی‌ثانیه)

// ===================== ۱۴. انکودر و بوق (بند ۸.۸) =====================
#define MC_ENC_POLL_MS           1       // دوره خواندن انکودر (میلی‌ثانیه)
#define MC_ENC_STEPS_PER_CLICK   4       // تعداد گام کوادراتور برای هر کلیک مکانیکی
#define MC_ENC_REVERSE           0       // جهت چرخش (0 = عادی، 1 = برعکس)
#define MC_ENC_BTN_DEBOUNCE_MS   20      // مدت ضدلرزش دکمه انکودر (میلی‌ثانیه)
#define MC_ENC_PRESS_BEEP_MS     40      // طول بوق فشردن دکمه (میلی‌ثانیه)

// ===================== ۱۵. صفحه اکسترودر (بند ۸.۹) =====================
#define MC_UI_EX_HEAT_TEMP_C           200   // دمای هدف دکمه HEAT در صفحه اکسترودر (درجه سانتی‌گراد)؛ برای نمایش متن دکمه و فعال‌شدن رنگ نارنجی
#define MC_UI_EX_FEED_STEP_1_MM        1     // گام اول FEED (میلی‌متر)
#define MC_UI_EX_FEED_STEP_2_MM        5     // گام دوم FEED (میلی‌متر)
#define MC_UI_EX_FEED_STEP_3_MM        10    // گام سوم FEED (میلی‌متر)
#define MC_UI_EX_FEED_STEP_DEFAULT_IDX 1     // اندیس چیپ فعال هنگام باز شدن صفحه (۰ تا ۲)
#define MC_UI_EX_FEED_RATE_MM_MIN      300   // سرعت حرکت FEED دکمه‌های صفحه اکسترودر (میلی‌متر بر دقیقه)
#define MC_UI_REFUSE_BEEP_MS           300   // طول بوق بلند «دکمه رد شد» در صفحه‌های رابط کاربری (میلی‌ثانیه)
#define MC_UI_EX_MSG_MS                3000  // مدت نمایش پیام علت رد شدن در صفحه اکسترودر (میلی‌ثانیه)
#define MC_UI_MOVE_FEED_X_MM_MIN       3000  // سرعت حرکت دکمه‌های X صفحه حرکت (میلی‌متر بر دقیقه؛ برنامه‌ریز آن را به سقف سرعت محور محدود می‌کند)
#define MC_UI_MOVE_FEED_Y_MM_MIN       600   // سرعت حرکت دکمه‌های Y صفحه حرکت (میلی‌متر بر دقیقه)
#define MC_UI_MOVE_FEED_Z_MM_MIN       150   // سرعت حرکت دکمه‌های Z صفحه حرکت (میلی‌متر بر دقیقه)
#define MC_UI_MOVE_MSG_MS              3000  // مدت نمایش پیام علت رد شدن در نوار بالای صفحه حرکت (میلی‌ثانیه)
#define MC_UI_SEN_MSG_MS               3000  // مدت نمایش پیام علت رد شدن در نوار بالای صفحه سنسورها (میلی‌ثانیه)

// ===================== ۱۶. صفحه داغ (بند ۸.۱۰) =====================
#define MC_UI_BED_PRESET_1_C           100   // دمای هدف دکمه HEAT اول در صفحه داغ (درجه سانتی‌گراد؛ سقف هدف بستر 120 است)
#define MC_UI_BED_PRESET_2_C           120   // دمای هدف دکمه HEAT دوم در صفحه داغ (درجه سانتی‌گراد؛ سقف هدف بستر 120 است)

// ===================== ۱۷. صفحه سنسورها (بند ۸.۱۲) =====================
#define MC_UI_FIL_EMPTY_LEVEL          0     // سطح پین سنسور فیلامنت (PA4) وقتی فیلامنت تمام شده (1 = HIGH، 0 = LOW). روی برد واقعی تأیید شد: فیلامنت جا = LOW، فیلامنت نیست = HIGH
#define MC_UI_FIL_PULL_MODE            1     // پول داخلی پین سنسور فیلامنت (PA4): 0 = بدون پول، 1 = پول‌آپ، 2 = پول‌داون
#define MC_UI_FIL_DEBOUNCE_MS          100   // مدتی که سطح پین باید ثابت بماند تا تغییر وضعیت فیلامنت پذیرفته شود (میلی‌ثانیه)

// ===================== ۱۸. ورودی لمس و کالیبراسیون (بند ۸.۱۵) =====================
#define MC_TOUCH_POLL_MS                10      // دوره خواندن لمس (میلی‌ثانیه)
#define MC_TOUCH_DOWN_CONFIRM           2       // تعداد دور پشت‌سرهم لمس‌شده تا فشردن تأیید شود
#define MC_TOUCH_UP_CONFIRM           3       // تعداد دور پشت‌سرهم بدون لمس تا رها شدن تأیید شود
#define MC_TOUCH_CAL_ADDR               512     // آدرس رکورد کالیبراسیون لمس در EEPROM (بایت؛ جدا از اسلات‌های تنظیمات و ناحیه تست)
#define MC_TOUCH_CAL_MAGIC              0x4C414354UL  // عدد شناسایی رکورد (حروف TCAL)
#define MC_TOUCH_CAL_FORMAT_VERSION     1       // نسخه فرمت رکورد (اگر ساختار عوض شد زیاد شود)
#define MC_TOUCH_CAL_STORE_POLL_MS      5       // دوره ماشین حالت ذخیره (میلی‌ثانیه)
#define MC_TOUCH_CAL_STORE_TIMEOUT_MS   500     // حداکثر زمان یک کار ذخیره یا بارگذاری (میلی‌ثانیه)
#define MC_DISPSET_ADDR              576     // آدرس رکورد تنظیمات نمایشگر در EEPROM (بایت؛ جدا از اسلات‌های تنظیمات، رکورد لمس 512 و ناحیه تست 4032)
#define MC_DISPSET_MAGIC             0x53505344UL  // عدد شناسایی رکورد (حروف DSPS)
#define MC_DISPSET_FORMAT_VERSION    1       // نسخه فرمت رکورد (اگر ساختار عوض شد زیاد شود)
#define MC_DISPSET_POLL_MS           5       // دوره ماشین حالت ذخیره (میلی‌ثانیه)
#define MC_DISPSET_TIMEOUT_MS        500     // حداکثر زمان یک کار ذخیره یا بارگذاری (میلی‌ثانیه)
#define MC_TOUCH_CAL_MIN_SPREAD         300     // کمترین فاصله خام بین دو نقطه کالیبراسیون (واحد خام لمس 0 تا 4095)
#define MC_TOUCH_CAL_RELEASE_MS         300     // کمترین مکث بعد از رها شدن انگشت بین دو نقطه (میلی‌ثانیه)
#define MC_TOUCH_CAL_MAX_RETRY          3       // حداکثر تکرار خودکار بعد از شکست محاسبه
#define MC_TOUCH_TEST_MS                20000   // مدت صفحه آزمون (میلی‌ثانیه)
#define MC_UI_TOUCH_BEEP_MS             40      // طول بوق ضربه لمس (میلی‌ثانیه)
#define MC_UI_TOUCH_TAP_SLOP_PX         14      // بیشترین جابه‌جایی انگشت (پیکسل) تا حرکت هنوز «ضربه» حساب شود
#define MC_UI_TOUCH_SWIPE_MIN_PX        40      // کمترین جابه‌جایی عمودی (پیکسل) تا حرکت «کشیدن» حساب شود
#define MC_UI_TOUCH_HIT_MARGIN_PX       4       // حاشیه اضافه دور هر دکمه برای راحت‌تر زدن با انگشت (پیکسل)

// ===================== ۱۹. تعویض فیلامنت M600 (بند ۹.۱) =====================
#define MC_FILCHG_RETRACT_MM           2.0f   // جمع‌کردن اولیه فیلامنت قبل از پارک (میلی‌متر) — پارامتر E
#define MC_FILCHG_UNLOAD_MM            40.0f  // طول بیرون‌کشیدن فیلامنت (میلی‌متر) — پارامتر U
#define MC_FILCHG_LOAD_MM              40.0f  // طول وارد کردن فیلامنت بعد از تعویض (میلی‌متر) — پارامتر L
#define MC_FILCHG_PURGE_MM             20.0f  // طول پرج بعد از بارگذاری (میلی‌متر)
#define MC_FILCHG_MAX_LEN_MM           300.0f // بیشترین مقدار مجاز E/U/L/Z در دستور M600 (میلی‌متر)
#define MC_FILCHG_RETRACT_FEED_MM_MIN  300.0f // سرعت جمع‌کردن اولیه و بیرون‌کشیدن (میلی‌متر بر دقیقه)
#define MC_FILCHG_LOAD_FEED_MM_MIN     300.0f // سرعت وارد کردن (میلی‌متر بر دقیقه)
#define MC_FILCHG_PURGE_FEED_MM_MIN    120.0f // سرعت پرج (میلی‌متر بر دقیقه)
#define MC_FILCHG_PARK_X_MM            10.0f  // موقعیت پارک X (میلی‌متر، مطلق)
#define MC_FILCHG_PARK_Y_MM            10.0f  // موقعیت پارک Y (میلی‌متر، مطلق)
#define MC_FILCHG_Z_LIFT_MM            10.0f  // مقدار بالا بردن Z هنگام پارک (میلی‌متر، نسبی؛ از حد نرم‌افزاری Z بالاتر نمی‌رود)
#define MC_FILCHG_PARK_FEED_MM_MIN     1200.0f// سرعت پارک X/Y و برگشت (میلی‌متر بر دقیقه؛ برنامه‌ریز به سقف سرعت هر محور محدودش می‌کند)
#define MC_FILCHG_Z_FEED_MM_MIN        120.0f // سرعت حرکت Z (میلی‌متر بر دقیقه)
#define MC_FILCHG_HEAT_BAND_C          3      // نازل وقتی «گرم» حساب می‌شود که دمایش حداقل (هدف منهای این مقدار) باشد (درجه)
#define MC_FILCHG_HEAT_TIMEOUT_S       300    // بیشترین مدت صبر برای گرم‌شدن نازل؛ بعد از آن M600 با خطا تمام می‌شود (ثانیه)
#define MC_FILCHG_HEATER_HOLD_S        300    // مدت نگه‌داشتن هیتر در حالت انتظار کاربر؛ بعد از آن هیتر خاموش می‌شود و موقع «ادامه» دوباره گرم می‌شود (ثانیه، 0 = هیچ‌وقت خاموش نشود)
#define MC_FILCHG_BEEP_PERIOD_S        5      // فاصله بوق‌های یادآوری در حالت انتظار کاربر (ثانیه، 0 = بدون بوق)
#define MC_FILCHG_BEEP_MS              150    // طول هر بوق (میلی‌ثانیه)
#define MC_FILCHG_KEY_DEBOUNCE_MS      50     // مدت ثابت‌ماندن کلید START برای پذیرفتن فشردن (میلی‌ثانیه)

// ===================== ۲۰. تعویض و بارگذاری فیلامنت M701 و M702 (بند ۹.۲) =====================
#define MC_FILLOAD_LOAD_MM            40.0f  // طول پیش‌فرض بارگذاری M701 (میلی‌متر)
#define MC_FILLOAD_UNLOAD_MM          40.0f  // طول پیش‌فرض تخلیه M702 (میلی‌متر)
#define MC_FILLOAD_PURGE_MM           20.0f  // طول پرج بعد از M701 (میلی‌متر، 0 = بدون پرج)

// ===================== ۲۱. سنسور اتمام فیلامنت و واکنش مکث خودکار (بند ۹.۳ و ۹.۴) =====================
#define MC_FILRUN_ENABLE_DEFAULT      1      // حالت اولیه تشخیص اتمام فیلامنت بعد از روشن شدن (1 فعال، 0 غیرفعال)
#define MC_FILRUN_PRINT_WINDOW_S      10     // تا چند ثانیه بعد از آخرین حرکت چاپی، «در حال چاپ» حساب شود (ثانیه)
#define MC_FILRUN_ALERT_BEEP_MS       500    // طول بوق هشدار اتمام فیلامنت (میلی‌ثانیه)

// ===================== ۲۲. صفحه ظاهر پیام‌ها (بند ۱۰.۱) =====================
#define MC_UI_MSG_TEXT_MAX      120   // بیشترین تعداد کاراکتر متن اصلی پیام (بیشتر از آن بریده می‌شود)
#define MC_UI_MSG_DETAIL_MAX    56    // بیشترین تعداد کاراکتر خط جزئیات پیام
#define MC_UI_MSG_LINE_CHARS    28    // بیشترین تعداد کاراکتر هر خط متن اصلی (scale 2، عرض 344 پیکسل)
#define MC_UI_MSG_MAX_LINES     3     // بیشترین تعداد خط متن اصلی

// ===================== ۲۳. بررسی اندستاپ حین چاپ (بند ۱۰.۸) =====================
#define MC_ENDSTOP_PRINT_CHECK_DEFAULT 1 // بررسی اندستاپ‌ها حین چاپ عادی (1 = فعال، 0 = غیرفعال)

// ===================== ۲۴. هشدارها و پیام‌های سیستم (بند ۱۰.۱۳) =====================
#define MC_ALERT_BEEP_MS        300   // طول بوق هشدار عادی سیستم (میلی‌ثانیه)
#define MC_ALERT_REPEAT_MS      5000U // تکرار همان هشدار (همان شناسه) در این مدت نادیده گرفته می‌شود (میلی‌ثانیه) (بند ۱۰.۱۳)
#define MC_UI_MSG_QUEUE_LEN     4U    // تعداد پیام‌های در انتظار نمایش (بند ۱۰.۱۳)

// ===================== ۲۵. ریست خودکار و ایمنی kill (بند ۱۰.۱۴) =====================
#define MC_KILL_OK_GUARD_MS        1500U  // تا این مدت بعد از نمایش صفحه kill هیچ OK قبول نمی‌شود (میلی‌ثانیه)
#define MC_KILL_RESTART_DELAY_MS   600U   // فاصله بین قبول شدن OK و ریست (میلی‌ثانیه)

// ===================== ۲۶. کالیبراسیون و ضریب‌های حرکت (بند ۱۱.۱ و ۱۱.۳) =====================
#define MC_M301_GAIN_MAX               1000.0f  // حداکثر مقدار هر ضریب PID برای M301 (بند ۱۱.۱)
#define MC_SPEED_FACTOR_MIN_PCT        10U      // حداقل ضریب سرعت M220 (درصد) (بند ۱۱.۳)
#define MC_SPEED_FACTOR_MAX_PCT        500U     // حداکثر ضریب سرعت M220 (درصد) (بند ۱۱.۳)
#define MC_SPEED_FACTOR_DEFAULT_PCT    100U     // ضریب سرعت پیش‌فرض M220 (درصد) (بند ۱۱.۳)
#define MC_FLOW_FACTOR_MIN_PCT         10U      // حداقل ضریب جریان M221 (درصد) (بند ۱۱.۳)
#define MC_FLOW_FACTOR_MAX_PCT         200U     // حداکثر ضریب جریان M221 (درصد) (بند ۱۱.۳)
#define MC_FLOW_FACTOR_DEFAULT_PCT     100U     // ضریب جریان پیش‌فرض M221 (درصد) (بند ۱۱.۳)
#define MC_M117_TEXT_MAX               40U      // حداکثر طول متن M117 بر حسب کاراکتر (بند ۱۱.۳)
#define MC_M300_DEFAULT_MS             200U     // طول پیش‌فرض بوق M300 (میلی‌ثانیه) (بند ۱۱.۳)
#define MC_M300_MAX_MS                 1000U    // حداکثر طول بوق M300 (میلی‌ثانیه) (بند ۱۱.۳)

// ===================== ۲۷. کارت SD روی SPI3 (بند ۱۲.۱) =====================
// (مقدار در پروفایل برد بالای فایل است: MC_SD_DET_ACTIVE_LEVEL)
#define MC_SD_DET_DEBOUNCE_MS    200     // مدت زمان پایداری سطح پین برای تشخیص ورود/خروج کارت (میلی‌ثانیه)
#define MC_SD_POLL_MS            10      // دوره وظیفه پایش و راه‌اندازی کارت SD (میلی‌ثانیه)
#define MC_SD_INIT_TIMEOUT_MS    1000    // حداکثر زمان راه‌اندازی کارت SD (میلی‌ثانیه)
#define MC_SD_READ_TIMEOUT_MS    200     // حداکثر زمان خواندن یک سکتور کارت SD (میلی‌ثانیه)
#define MC_SD_WRITE_TIMEOUT_MS   500     // حداکثر زمان نوشتن یک سکتور کارت SD (میلی‌ثانیه)
// (مقدار در پروفایل برد بالای فایل است: MC_SD_FAST_PRESCALER)
#define MC_SD_MOUNT_RETRY_MS     1000    // فاصله بین دو تلاش مانت خودکار بعد از شکست (میلی‌ثانیه) (بند ۱۲.۲)
#define MC_SD_MOUNT_MAX_RETRY    3       // حداکثر تعداد تلاش مانت خودکار بعد از جا زدن کارت (بند ۱۲.۲)
#define MC_USB_MOUNT_RETRY_MS    1000    // فاصله دو تلاش مانت فلش USB (میلی‌ثانیه) (بند ۱۲.۴)
#define MC_USB_MOUNT_MAX_RETRY   3       // حداکثر تلاش مانت فلش USB (بند ۱۲.۴)

// ===================== ۲۸. اجرای فایل و چاپ SD (بند ۱۲.۳ و ۱۲.۶) =====================
#define MC_SDPRINT_POLL_MS           10     // دوره وظیفه چاپ از فایل (میلی‌ثانیه)
#define MC_SDPRINT_QUEUE_RESERVE     2      // تعداد جاهای خالی صف که چاپ از فایل پر نمی‌کند
#define MC_SDPRINT_M27_MAX_S         60     // بیشترین فاصله گزارش خودکار M27 (ثانیه)
#define MC_SDPRINT_ETA_MIN_PCT       2      // کمترین درصد پیشرفت که از آن به بعد زمان باقی‌مانده تخمین زده می‌شود (درصد)

// ===================== ۲۹. انتخاب فایل و کنترل چاپ (بند ۱۲.۸، ۱۲.۹، ۱۲.۱۰، ۱۲.۱۲) =====================
#define MC_FSEL_EXT_1                "GCO"  // پسوند ۱ فایل‌های قابل انتخاب
#define MC_FSEL_EXT_2                "GCODE"// پسوند ۲ فایل‌های قابل انتخاب
#define MC_FSEL_EXT_3                "G"    // پسوند ۳ فایل‌های قابل انتخاب
#define MC_FSEL_MAX_SCAN             200    // حداکثر تعداد ورودی بررسی‌شده در یک بار پیمایش پوشه
#define MC_FSEL_NAME_MAX             40     // اندازه بافر نام فایل شامل NUL
#define MC_UI_SRC_HOST_TEXT          "USART"// متن منبع ورودی وقتی ورودی از کامپیوتر است
#define MC_UI_FNAME_TITLE_MAX        28     // حداکثر کاراکتر نام فایل در نوار بالای صفحه اصلی
#define MC_KEY_POLL_MS               10     // دوره وظیفه کلیدهای فیزیکی START و STOP (میلی‌ثانیه)
#define MC_KEY_DEBOUNCE_MS           30     // مدت پایداری سطح کلید تا فشردن پذیرفته شود (میلی‌ثانیه)
#define MC_KEY_BOOT_IGNORE_MS        1000   // مدت بعد از روشن شدن که فشردن کلیدها نادیده گرفته می‌شود (میلی‌ثانیه)
#define MC_UI_BLOCK_JOG_WHILE_PRINT  1      // 1 = وقتی چاپ از فایل در حال اجراست، دکمه‌های حرکت دستی در UI رد می‌شوند

// ===================== 30. کلید بررسی‌ها و پیام‌ها (بند 13.2) =====================
// 1 = فعال، 0 = غیرفعال. حداقل و حداکثر دما و M112 کلید ندارند و همیشه فعال‌اند.
// هشدار: خاموش‌کردن سه حفاظت گرمایش خطر آتش‌سوزی دارد.
#define MC_CHECK_THERMAL_RUNAWAY   1
#define MC_CHECK_WATCH_HEATING     1
#define MC_CHECK_HEATER_FAILED     1
#define MC_CHECK_COLD_EXTRUDE      1
#define MC_CHECK_SOFT_LIMITS       1
// بررسی اندستاپ حین چاپ: MC_ENDSTOP_PRINT_CHECK_DEFAULT (بخش 23)
// سنسور اتمام فیلامنت: MC_FILRUN_ENABLE_DEFAULT (بخش 21)
#define MC_MSG_ERROR_ENABLE        1   // پیام خطا روی نمایشگر و بوق آن
#define MC_MSG_WARNING_ENABLE      1   // پیام هشدار
#define MC_MSG_INFO_ENABLE         1   // پیام اطلاعات
#if (MC_CHECK_THERMAL_RUNAWAY == 0) || (MC_CHECK_WATCH_HEATING == 0) || (MC_CHECK_HEATER_FAILED == 0)
#warning "MakerCore: a heater protection is DISABLED (fire risk)"
#endif
#define MC_HOST_ACTIVE_WINDOW_S    30  // ثانیه بعد از آخرین حرکت یا گرمایش که چاپ کامپیوتر فعال است
#define MC_HOST_STOP_SEND_ERROR    0   // 1 = علاوه بر action:cancel خط Error هم فرستاده شود

// ===================== ۳۱. کنترل خطای گرمایش و پیش‌تنظیمات چاپ (بند ۱۳.۴ و ۱۳.۵) =====================
#define MC_HEAT_CONTINUE_ENABLE         1   // 1 = فعال‌بودن دکمه CONTINUE برای خطاهای گرمایش قابل ادامه
#define MC_HEAT_CONTINUE_MAX            2   // حداکثر تعداد دفعات مجاز ادامه
#define MC_HEAT_CONTINUE_BEEP_PERIOD_S  10  // فاصله بوق یادآوری در انتظار کاربر (ثانیه)
#define MC_HEAT_CONTINUE_RESET_DELAY_MS 500 // مکث قبل از ریست سیستم (میلی‌ثانیه)
#define MC_HREC_UI_TEMP_MS              500 // کمترین فاصله بین دو به‌روزرسانی دمای صفحه HEATING ERROR (میلی‌ثانیه)

#define MC_PREPRINT_CHECK_ENABLE        1   // 1 = فعال‌بودن بررسی و تنظیمات اولیه قبل از چاپ از SD/OTG
#define MC_PREPRINT_AUTO_HOME           1   // 1 = اجرای خودکار G28 قبل از چاپ اگر محورها هوم نشده باشند

// ===================== ۳۲. امکانات پیشرفته (بند ۱۴.۱ تا ۱۴.۵) =====================
// ۱۴.۱ Linear Advance
#define MC_LA_K_DEFAULT                 0.0f    // ثانیه؛ مقدار پیش‌فرض K (خاموش)
#define MC_LA_K_MAX                     2.0f    // ثانیه؛ بالاترین K مجاز
#define MC_LA_MAX_EXTRA_STEPS           400U    // گام E؛ سقف extra هر فاز هر بلوک

// ۱۴.۲ S-curve
#define MC_SCURVE_DEFAULT               0       // 0 خاموش، 1 روشن؛ پیش‌فرض
#define MC_SCURVE_ACCEL_SCALE           0.5f    // ضریب کاهش شتاب مؤثر وقتی S-curve روشن است
#define MC_SCURVE_MIN_STEPS             16U     // گام؛ کمتر از این، همان بلوک دوزنقه‌ای اجرا می‌شود

// ۱۴.۳ تراز بستر (مش)

// Mesh point count: MC_MESH_POINTS_X points along X, MC_MESH_POINTS_Y points along Y (each 2..5).
// Total points = X * Y (now 2 x 3 = 6), evenly spaced over the "probe area".
// Probe area = the overlap of:
//   (1) the bed glass edges (MC_MESH_BED_X/Y_MIN/MAX) minus MC_MESH_MARGIN_MM,
//       in PROBE-position coordinates,
//   (2) the nozzle soft limits (minus MC_MESH_NOZZLE_EDGE_MM) shifted by the probe offset.
// G29 refuses to run if the area is narrower than MC_MESH_MIN_SPAN_MM in X or in Y.
//
// Example 2 x 3 (o = one probe point), top view as seen from the front of the machine:
//
//                     BACK  (Y low)
//
//     LEFT (X high)   o         o   RIGHT (X low)
//                     o         o
//                     o         o
//
//                     FRONT (Y high)
//
// After changing the point count, run G29 again and save with M500.

#define MC_MESH_POINTS_X                2       // تعداد نقاط مش X (۲ تا ۵)
#define MC_MESH_POINTS_Y                3       // تعداد نقاط مش Y (۲ تا ۵)
// (مقدار در پروفایل برد بالای فایل است: MC_MESH_BED_X_MIN_MM)
// (مقدار در پروفایل برد بالای فایل است: MC_MESH_BED_X_MAX_MM)
// (مقدار در پروفایل برد بالای فایل است: MC_MESH_BED_Y_MIN_MM)
// (مقدار در پروفایل برد بالای فایل است: MC_MESH_BED_Y_MAX_MM)
#define MC_MESH_MARGIN_MM               15.0f   // حاشیه سنسور از لبه شیشه (میلی‌متر)
#define MC_MESH_NOZZLE_EDGE_MM          2.0f    // نازل هرگز نزدیک‌تر از این به حدود نرم‌افزاری نمی‌رود (میلی‌متر)
#define MC_MESH_MIN_SPAN_MM             20.0f   // کمینه پهنای ناحیه نقاط در هر محور (میلی‌متر)
#define MC_MESH_PROBE_MIN_Z_MM          0.5f    // در G29 نازل هیچ‌وقت پایین‌تر از این ارتفاع نمی‌رود (میلی‌متر)
#define MC_MESH_Z_CLEARANCE_MM          5.0f    // ارتفاع Z برای حرکت بین نقاط و پایان G29 (میلی‌متر)
#define MC_MESH_SEG_MM                  5.0f    // حداکثر طول هر قطعه XY با جبران فعال (میلی‌متر)
#define MC_MESH_REENABLE_AFTER_G28      0       // 1 = فعال‌شدن مجدد خودکار مش بعد از G28
#define MC_ZCOMP_MAX_MM                 1.5f    // بیشترین قدر مطلق جبران کل Z (میلی‌متر)
#define MC_ZCOMP_MIN_PHYS_Z_MM          0.0f    // پایین‌ترین Z فیزیکی مجاز (میلی‌متر)

// ۱۴.۴ Input shaping
#define MC_SHAPER_QUEUE_SIZE            64U     // توان ۲؛ تعداد جای پالس تأخیری در بافر
#define MC_SHAPER_TAIL_HZ               1000U   // نرخ تایمر هنگام تخلیه بافر پس از آخرین بلوک (هرتز)
#define MC_SHAPER_ZETA_DEFAULT          0.10f   // ضریب میرایی پیش‌فرض
#define MC_SHAPER_F_MIN_HZ              5.0f    // حداقل فرکانس مجاز (هرتز)
#define MC_SHAPER_F_MAX_HZ              200.0f  // حداکثر فرکانس مجاز (هرتز)

// ۱۴.۵ بیبی‌استپ و آفست Z زنده
#define MC_BABY_MAX_TOTAL_MM            1.0f    // حداکثر قدر مطلق baby (میلی‌متر)
#define MC_BABY_MAX_STEPS_PER_MOVE      40U     // گام Z؛ سقف baby در یک حرکت
#define MC_BABY_IDLE_FEED_MM_MIN        60.0f   // فید حرکت Z در حالت بیکار (میلی‌متر بر دقیقه)
#define MC_BABY_RESET_ON_HOME           0       // 1 = صفر شدن baby بعد از G28
#define MC_BABY_RESET_ON_PRINT_START    1       // 1 = صفر شدن baby در شروع چاپ
#define MC_UI_BABY_STEP_MM              0.02f   // مقدار تغییر baby با دکمه‌های Z صفحه حرکت UI (میلی‌متر)

// ===================== ۳۳. سطح پیش‌فرض لاگ سریال =====================
// سطح پیش‌فرض لاگ سریال بعد از روشن شدن: 0 فقط Error، 1 تا Warn، 2 تا Info، 3 تا Debug.
// با نوشتن عدد دیگر در mc_dbg_log_level (دیباگر) می‌شود موقتاً عوضش کرد.
#define MC_LOG_LEVEL_DEFAULT            1
