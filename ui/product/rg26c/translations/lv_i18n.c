#include "./lv_i18n.h"


////////////////////////////////////////////////////////////////////////////////
// Define plural operands
// http://unicode.org/reports/tr35/tr35-numbers.html#Operands

// Integer version, simplified

#define UNUSED(x) (void)(x)

static inline uint32_t op_n(int32_t val) { return (uint32_t)(val < 0 ? -val : val); }
static inline uint32_t op_i(uint32_t val) { return val; }
// always zero, when decimal part not exists.
static inline uint32_t op_v(uint32_t val) { UNUSED(val); return 0;}
static inline uint32_t op_w(uint32_t val) { UNUSED(val); return 0; }
static inline uint32_t op_f(uint32_t val) { UNUSED(val); return 0; }
static inline uint32_t op_t(uint32_t val) { UNUSED(val); return 0; }

static uint8_t zh_plural_fn(int32_t num)
{



    return LV_I18N_PLURAL_TYPE_OTHER;
}

static const lv_i18n_lang_t zh_lang = {
    .locale_name = "zh",


    .locale_plural_fn = zh_plural_fn
};

static lv_i18n_phrase_t ar_singulars[] = {
    {"图像模式", "وضع الصورة"},
    {"图像参数（可见光）", "معلمات الصورة (الضوء المرئي)"},
    {"图像参数（红外）", "معلمات الصورة (الأشعة تحت الحمراء)"},
    {"卫星定位", "تحديد المواقع عبر الأقمار الصناعية"},
    {"电子罗盘", "البوصلة الإلكترونية"},
    {"设置", "الإعدادات"},
    {"伪彩", "القطبية الكاذبة"},
    {"回放", "التشغيل التشغيل"},
    {"测距机", "مكتشف المدى مكتشف المدى"},
    {"显示", "العرض"},
    {"日夜切换", "مفتاح التبديل بين الليل والنهار"},
    {"目标识别", "التعرف على الهدف التعرف على الهدف"},
    {"融合模式切换", "مفتاح وضع الاندماج مفتاح وضع الاندماج"},
    {"白天", "النهار"},
    {"黑夜", "الليل"},
    {"开", "تشغيل"},
    {"关", "إيقاف"},
    {"可见光", "الضوء المرئي"},
    {"红外", "الأشعة تحت الحمراء"},
    {"融合", "الاندماج"},
    {"放大倍率", "التكبير"},
    {"亮度", "السطوع"},
    {"对比度", "السطوع التباين"},
    {"透雾开关", "مفتاح اختراق الضباب"},
    {"透雾强度", "كثافة اختراق الضباب"},
    {"开关", "التبديل التبديل"},
    {"定位系统", "نظام تحديد المواقع"},
    {"校正", "المعايرة"},
    {"磁偏角补偿", "تعويض الانحراف المغناطيسي"},
    {"保存", "حفظ"},
    {"确定进行电子罗盘校准？", "تأكيد معايرة البوصلة الإلكترونية؟"},
    {"请先将设备水平旋转360度", "يُرجى أولاً تدوير الجهاز 360 درجة أفقيًا"},
    {"再将设备抬头45°旋转360度", "ثم قم بتدوير الجهاز 360 درجة مع إمالة الجهاز بزاوية 45 درجة لأعلى"},
    {"最后将设备低头45°旋转360度", "وأخيرًا، قم بتدوير الجهاز 360 درجة مع إمالة الجهاز 45 درجة لأسفل"},
    {"校准成功 得分：", "معايرة ناجحة:"},
    {"校准中", "معايرة"},
    {"校准失败 得分：", "فشل المعايرة النتيجة:"},
    {"总采样点数：", "إجمالي عدد نقاط أخذ العينات:"},
    {"已采样点数：", "عدد النقاط التي تم أخذ عينات منها:"},
    {"确定保存结果？", "تأكيد حفظ النتيجة؟"},
    {"语言", "اللغة"},
    {"恢复出厂设置", "استعادة إعدادات المصنع"},
    {"格式化", "التهيئة"},
    {"日期时间设置", "إعدادات التاريخ والوقت"},
    {"WIFI开关", "مفتاح WIFI"},
    {"WIFI信息显示", "عرض معلومات WIFI"},
    {"版本", "الإصدار"},
    {"确定恢复出厂设置？", "تأكيد استعادة إعدادات المصنع؟"},
    {"恢复出厂设置完成", "تمت استعادة إعدادات المصنع بنجاح"},
    {"恢复出厂设置失败", "فشل استعادة إعدادات المصنع"},
    {"确定格式化SD卡？", "تأكيد تهيئة بطاقة SD؟"},
    {"SD卡格式化完成", "تمت تهيئة بطاقة SD بنجاح"},
    {"SD卡格式化失败", "فشل في تهيئة بطاقة SD"},
    {"正在格式化，请勿进行任何操作", "التهيئة قيد التنفيذ، لا تقم بإجراء أي عمليات"},
    {"类型", "النوع"},
    {"铁红", "أحمر حديدي أحمر حديدي"},
    {"沙漠黄", "أصفر صحراوي"},
    {"红热", "أحمر حار"},
    {"绿热", "أخضر حار"},
    {"凸显", "تسليط الضوء كشف الحواف"},
    {"勾边", "كشف الحواف"},
    {"白热", "أبيض حار"},
    {"黑热", "أسود حار"},
    {"请先打开测距机", "يرجى تشغيل جهاز تحديد المدى أولاً"},
    {"测距频率", "تردد المدى"},
    {"测距时长（分钟）", "تردد المدى مدة المدى (بالدقائق)"},
    {"画中画", "صورة داخل صورة صورة داخل صورة"},
    {"扩展", "التوسيع"},
    {"播放", "تشغيل"},
    {"删除", "تشغيل حذف"},
    {"确定", "تأكيد تأكيد"},
    {"取消", "إلغاء إلغاء"},
    {"正常", "عادي"},
    {"异常", "غير طبيعي"},
    {"正在自检", "الفحص الذاتي قيد التقدم"},
    {"上一页", "الصفحة السابقة"},
    {"下一页", "الصفحة التالية"},
    {"海拔", "الارتفاع الارتفاع"},
    {"中文", "الصينية الصينية"},
    {"英文", "الإنجليزية"},
    {"俄文", "الروسية الروسية"},
    {"阿拉伯语", "العربية"},
    {"全部", "الكل"},
    {"确定关机？", "تأكيد الإغلاق؟"},
    {"正在关机，请勿进行任何操作", "إيقاف التشغيل، لا تنفذ أي عمليات"},
    {"一直", "دائماً"},
    {"单次", "لقطة واحدة لقطة واحدة"},
    {"信息", "المعلومات"},
    {"存储卡", "بطاقة الذاكرة"},
    {"热点名称：", "اسم نقطة الاتصال:"},
    {"密码：", "كلمة المرور:"},
    {"视频地址：", "عنوان الفيديو / رابط الفيديو:"},
    {"播放模式", "وضع التشغيل"},
    {"删除模式", "وضع الحذف"},
    {"名称", "الاسم"},
    {"大小", "الحجم"},
    {"时长", "المدة"},
    {"时间", "الوقت"},
    {"返回", "إرجاع"},
    {"首目标距离", "مسافة الهدف الأول مسافة الهدف الأول"},
    {"末目标距离", "مسافة الهدف الأخير"},
    {"搜索", "بحث"},
    {"模式切换", "تبديل الوضع"},
    {"上", "للأعلى"},
    {"下", "للأسفل"},
    {"左", "لليسار"},
    {"右", "لليمين"},
    {"水平速度", "السرعة الأفقية"},
    {"垂直速度", "السرعة الرأسية"},
    {"开始", "بدء"},
    {"停止", "إيقاف"},
    {"坏点数量", "عدد البكسلات المعيبة"},
    {"阈值", "العتبة"},
    {"清除", "مسح"},
    {"恢复", "استعادة"},
    {"云台", "PTZ (تحريك - إمالة - تقريب)"},
    {"坏点清除", "إزالة البكسلات الميتة"},
    {NULL, NULL} // End mark
};



static uint8_t ar_plural_fn(int32_t num)
{
    uint32_t n = op_n(num); UNUSED(n);

    uint32_t n100 = n % 100;
    if ((n == 0)) return LV_I18N_PLURAL_TYPE_ZERO;
    if ((n == 1)) return LV_I18N_PLURAL_TYPE_ONE;
    if ((n == 2)) return LV_I18N_PLURAL_TYPE_TWO;
    if (((3 <= n100 && n100 <= 10))) return LV_I18N_PLURAL_TYPE_FEW;
    if (((11 <= n100 && n100 <= 99))) return LV_I18N_PLURAL_TYPE_MANY;
    return LV_I18N_PLURAL_TYPE_OTHER;
}

static const lv_i18n_lang_t ar_lang = {
    .locale_name = "ar",
    .singulars = ar_singulars,

    .locale_plural_fn = ar_plural_fn
};

static lv_i18n_phrase_t en_singulars[] = {
    {"图像模式", "Image Mode"},
    {"图像参数（可见光）", "Image Parameters (Visible Light)"},
    {"图像参数（红外）", "Image Parameters (Infrared)"},
    {"卫星定位", "Satellite Positioning"},
    {"电子罗盘", "Electronic Compass"},
    {"设置", "Settings"},
    {"伪彩", "Pseudocolor"},
    {"回放", "Playback"},
    {"测距机", "Range Finder"},
    {"显示", "Display"},
    {"日夜切换", "Day-Night Switch"},
    {"目标识别", "Target Recognition"},
    {"融合模式切换", "Fusion Mode Switch"},
    {"白天", "Day"},
    {"黑夜", "Night"},
    {"开", "On"},
    {"关", "Off"},
    {"可见光", "Visible Light"},
    {"红外", "Infrared"},
    {"融合", "Fusion"},
    {"放大倍率", "Magnification"},
    {"亮度", "Brightness"},
    {"对比度", "Contrast"},
    {"透雾开关", "Fog Penetration Switch"},
    {"透雾强度", "Fog Penetration Intensity"},
    {"开关", "Switch"},
    {"定位系统", "Positioning System"},
    {"校正", "Calibration"},
    {"磁偏角补偿", "Magnetic Declination Compensation"},
    {"保存", "Save"},
    {"确定进行电子罗盘校准？", "Confirm electronic compass calibration?"},
    {"请先将设备水平旋转360度", "Please first rotate the device 360 degrees horizontally"},
    {"再将设备抬头45°旋转360度", "Then rotate the device 360 degrees with a 45° upward tilt"},
    {"最后将设备低头45°旋转360度", "Finally, rotate the device 360 degrees with a 45° downward tilt"},
    {"校准成功 得分：", "Calibration Successful:"},
    {"校准中", "Calibrating"},
    {"校准失败 得分：", "Calibration Failed  Score:"},
    {"总采样点数：", "Total Number of Sampling Points:"},
    {"已采样点数：", "Number of Sampled Points:"},
    {"确定保存结果？", "Confirm saving the result?"},
    {"语言", "Language"},
    {"恢复出厂设置", "Restore Factory Settings"},
    {"格式化", "Format"},
    {"日期时间设置", "Date and Time Settings"},
    {"WIFI开关", "WIFI Switch"},
    {"WIFI信息显示", "WIFI Information Display"},
    {"版本", "Version"},
    {"确定恢复出厂设置？", "Confirm restoring factory settings?"},
    {"恢复出厂设置完成", "Factory settings restored successfully"},
    {"恢复出厂设置失败", "Failed to restore factory settings"},
    {"确定格式化SD卡？", "Confirm formatting the SD card?"},
    {"SD卡格式化完成", "SD card formatted successfully"},
    {"SD卡格式化失败", "Failed to format SD card"},
    {"正在格式化，请勿进行任何操作", "Formatting in progress, do not perform any operations"},
    {"类型", "Type"},
    {"铁红", "Iron Red"},
    {"沙漠黄", "Desert Yellow"},
    {"红热", "Red Hot"},
    {"绿热", "Green Hot"},
    {"凸显", "Highlight"},
    {"勾边", "Edge Detection"},
    {"白热", "White Hot"},
    {"黑热", "Black Hot"},
    {"请先打开测距机", "Please turn on the range finder first"},
    {"测距频率", "Ranging Frequency"},
    {"测距时长（分钟）", "Ranging Duration (minutes)"},
    {"画中画", "Picture-in-Picture"},
    {"扩展", "Expansion"},
    {"播放", "Play"},
    {"删除", "Delete"},
    {"确定", "Confirm"},
    {"取消", "Cancel"},
    {"正常", "Normal"},
    {"异常", "Abnormal"},
    {"正在自检", "Self-check in progress"},
    {"上一页", "Previous Page"},
    {"下一页", "Next Page"},
    {"海拔", "Altitude"},
    {"中文", "Chinese"},
    {"英文", "English"},
    {"俄文", "Russian"},
    {"阿拉伯语", "Arabic"},
    {"全部", "All"},
    {"确定关机？", "Confirm shutdown?"},
    {"正在关机，请勿进行任何操作", "Shutting down, do not perform any operations"},
    {"一直", "Always"},
    {"单次", "Single Shot"},
    {"信息", "Information"},
    {"存储卡", "Memory Card"},
    {"热点名称：", "Hotspot Name:"},
    {"密码：", "Password:"},
    {"视频地址：", "Video Address / Video URL:"},
    {"播放模式", "Playback Mode"},
    {"删除模式", "Deletion Mode"},
    {"名称", "Name"},
    {"大小", "Size"},
    {"时长", "Duration"},
    {"时间", "Time"},
    {"返回", "Return"},
    {"首目标距离", "First Target Distance"},
    {"末目标距离", "Last Target Distance"},
    {"搜索", "Search"},
    {"模式切换", "Mode Switch"},
    {"上", "Up"},
    {"下", "Down"},
    {"左", "Left"},
    {"右", "Right"},
    {"水平速度", "Horizontal Speed"},
    {"垂直速度", "Vertical Speed"},
    {"开始", "Start"},
    {"停止", "Stop"},
    {"坏点数量", "Number of Defective Pixels"},
    {"阈值", "Threshold"},
    {"清除", "Clear"},
    {"恢复", "Restore"},
    {"云台", "PTZ (Pan-Tilt-Zoom)"},
    {"坏点清除", "Bad pixel removal"},
    {NULL, NULL} // End mark
};



static uint8_t en_plural_fn(int32_t num)
{
    uint32_t n = op_n(num); UNUSED(n);
    uint32_t i = op_i(n); UNUSED(i);
    uint32_t v = op_v(n); UNUSED(v);

    if ((i == 1 && v == 0)) return LV_I18N_PLURAL_TYPE_ONE;
    return LV_I18N_PLURAL_TYPE_OTHER;
}

static const lv_i18n_lang_t en_lang = {
    .locale_name = "en",
    .singulars = en_singulars,

    .locale_plural_fn = en_plural_fn
};

static lv_i18n_phrase_t ru_singulars[] = {
    {"图像模式", "Режим изображения"},
    {"图像参数（可见光）", "Параметры изображения (видимый свет)"},
    {"图像参数（红外）", "Параметры изображения (инфракрасное излучение)"},
    {"卫星定位", "Спутниковое позиционирование"},
    {"电子罗盘", "Электронный компас"},
    {"设置", "Настройки"},
    {"伪彩", "Псевдоцветный"},
    {"回放", "Воспроизведение"},
    {"测距机", "Дальномер"},
    {"显示", "Дисплей"},
    {"日夜切换", "Переключение режима дня и ночи"},
    {"目标识别", "Распознавание цели"},
    {"融合模式切换", "Переключатель режима термоядерного синтеза"},
    {"白天", "День"},
    {"黑夜", "Ночь"},
    {"开", "На"},
    {"关", "Прочь"},
    {"可见光", "Видимый свет"},
    {"红外", "Инфракрасный"},
    {"融合", "Слияние"},
    {"放大倍率", "Увеличение"},
    {"亮度", "Яркость"},
    {"对比度", "Контраст"},
    {"透雾开关", "Переключатель проникновения тумана"},
    {"透雾强度", "Интенсивность проникновения тумана"},
    {"开关", "Переключатель"},
    {"定位系统", "Система позиционирования"},
    {"校正", "Калибровка"},
    {"磁偏角补偿", "Компенсация магнитного склонения"},
    {"保存", "Сохранить"},
    {"确定进行电子罗盘校准？", "Подтвердите калибровку электронного компаса?"},
    {"请先将设备水平旋转360度", "Пожалуйста, сначала поверните устройство на 360 градусов по горизонтали"},
    {"再将设备抬头45°旋转360度", "Затем поверните устройство на 360 градусов с наклоном вверх на 45°"},
    {"最后将设备低头45°旋转360度", "Наконец, поверните устройство на 360 градусов с наклоном вниз на 45°"},
    {"校准成功 得分：", "Калибровка выполнена успешно:"},
    {"校准中", "Калибровка"},
    {"校准失败 得分：", "Результат неудачной калибровки:"},
    {"总采样点数：", "Общее количество точек отбора проб:"},
    {"已采样点数：", "Количество выбранных точек отбора проб:"},
    {"确定保存结果？", "Подтвердите сохранение результата?"},
    {"语言", "Язык"},
    {"恢复出厂设置", "Восстановить заводские настройки"},
    {"格式化", "Формат"},
    {"日期时间设置", "Настройки даты и времени"},
    {"WIFI开关", "Переключатель Wi-Fi"},
    {"WIFI信息显示", "Отображение информации о Wi-FI"},
    {"版本", "Версия"},
    {"确定恢复出厂设置？", "Подтвердите восстановление заводских настроек?"},
    {"恢复出厂设置完成", "Заводские настройки восстановлены успешно"},
    {"恢复出厂设置失败", "Не удалось восстановить заводские настройки"},
    {"确定格式化SD卡？", "Подтвердите форматирование SD-карты?"},
    {"SD卡格式化完成", "SD-карта успешно отформатирована"},
    {"SD卡格式化失败", "Не удалось отформатировать SD-карту"},
    {"正在格式化，请勿进行任何操作", "Выполняется форматирование, никаких операций не выполняется"},
    {"类型", "Тип"},
    {"铁红", "Железо красное"},
    {"沙漠黄", "Пустыня желтая"},
    {"红热", "Раскаленная докрасна"},
    {"绿热", "Раскаленная до зелени"},
    {"凸显", "Выделять"},
    {"勾边", "Обнаружение границ"},
    {"白热", "Белый свет"},
    {"黑热", "Черный свет"},
    {"请先打开测距机", "Пожалуйста, сначала включите дальномер"},
    {"测距频率", "Частота наведения на цель"},
    {"测距时长（分钟）", "Продолжительность наведения на цель (минуты)"},
    {"画中画", "Картинка в картинке"},
    {"扩展", "Расширение"},
    {"播放", "Играть"},
    {"删除", "Удалить"},
    {"确定", "Подтверждать"},
    {"取消", "Отменить"},
    {"正常", "Обычный"},
    {"异常", "Ненормальный"},
    {"正在自检", "Выполняется самоконтроль"},
    {"上一页", "Предыдущая страница"},
    {"下一页", "Следующая страница"},
    {"海拔", "Высота"},
    {"中文", "Китайский"},
    {"英文", "Английский"},
    {"俄文", "Русский"},
    {"阿拉伯语", "Арабский язык"},
    {"全部", "Все"},
    {"确定关机？", "Подтверждаете завершение работы?"},
    {"正在关机，请勿进行任何操作", "Завершая работу, не выполняйте никаких операций"},
    {"一直", "Всегда"},
    {"单次", "Одиночный выстрел"},
    {"信息", "Информация"},
    {"存储卡", "Карта памяти"},
    {"热点名称：", "Название точки доступа:"},
    {"密码：", "Пароль:"},
    {"视频地址：", "Видеоадрес / URL-адрес видео:"},
    {"播放模式", "Режим воспроизведения"},
    {"删除模式", "Режим удаления"},
    {"名称", "Имя"},
    {"大小", "Размер"},
    {"时长", "Продолжительность"},
    {"时间", "Время"},
    {"返回", "Возвращать"},
    {"首目标距离", "Первое расстояние до цели"},
    {"末目标距离", "Последнее расстояние до цели"},
    {"搜索", "Поиск"},
    {"模式切换", "Переключение режима"},
    {"上", "Вверх"},
    {"下", "Вниз"},
    {"左", "Влево"},
    {"右", "Вправо"},
    {"水平速度", "Горизонтальная скорость"},
    {"垂直速度", "Вертикальная скорость"},
    {"开始", "Старт"},
    {"停止", "Стоп"},
    {"坏点数量", "Количество дефектных пикселей"},
    {"阈值", "Порог"},
    {"清除", "Очистить"},
    {"恢复", "Восстановить"},
    {"云台", "PTZ (Панорамирование, наклон и увеличение)"},
    {"坏点清除", "Удаление мёртвых пикселей"},
    {NULL, NULL} // End mark
};



static uint8_t ru_plural_fn(int32_t num)
{
    uint32_t n = op_n(num); UNUSED(n);
    uint32_t v = op_v(n); UNUSED(v);
    uint32_t i = op_i(n); UNUSED(i);
    uint32_t i10 = i % 10;
    uint32_t i100 = i % 100;
    if ((v == 0 && i10 == 1 && i100 != 11)) return LV_I18N_PLURAL_TYPE_ONE;
    if ((v == 0 && (2 <= i10 && i10 <= 4) && (!(12 <= i100 && i100 <= 14)))) return LV_I18N_PLURAL_TYPE_FEW;
    if ((v == 0 && i10 == 0) || (v == 0 && (5 <= i10 && i10 <= 9)) || (v == 0 && (11 <= i100 && i100 <= 14))) return LV_I18N_PLURAL_TYPE_MANY;
    return LV_I18N_PLURAL_TYPE_OTHER;
}

static const lv_i18n_lang_t ru_lang = {
    .locale_name = "ru",
    .singulars = ru_singulars,

    .locale_plural_fn = ru_plural_fn
};

const lv_i18n_language_pack_t lv_i18n_language_pack[] = {
    &zh_lang,
    &ar_lang,
    &en_lang,
    &ru_lang,
    NULL // End mark
};

////////////////////////////////////////////////////////////////////////////////


// Internal state
static const lv_i18n_language_pack_t * current_lang_pack;
static const lv_i18n_lang_t * current_lang;


/**
 * Reset internal state. For testing.
 */
void __lv_i18n_reset(void)
{
    current_lang_pack = NULL;
    current_lang = NULL;
}

/**
 * Set the languages for internationalization
 * @param langs pointer to the array of languages. (Last element has to be `NULL`)
 */
int lv_i18n_init(const lv_i18n_language_pack_t * langs)
{
    if(langs == NULL) return -1;
    if(langs[0] == NULL) return -1;

    current_lang_pack = langs;
    current_lang = langs[0];     /*Automatically select the first language*/
    return 0;
}

/**
 * Change the localization (language)
 * @param l_name name of the translation locale to use. E.g. "en-GB"
 */
int lv_i18n_set_locale(const char * l_name)
{
    if(current_lang_pack == NULL) return -1;

    uint16_t i;

    for(i = 0; current_lang_pack[i] != NULL; i++) {
        // Found -> finish
        if(strcmp(current_lang_pack[i]->locale_name, l_name) == 0) {
            current_lang = current_lang_pack[i];
            return 0;
        }
    }

    return -1;
}


static const char * __lv_i18n_get_text_core(lv_i18n_phrase_t * trans, const char * msg_id)
{
    uint16_t i;
    for(i = 0; trans[i].msg_id != NULL; i++) {
        if(strcmp(trans[i].msg_id, msg_id) == 0) {
            /*The msg_id has found. Check the translation*/
            if(trans[i].translation) return trans[i].translation;
        }
    }

    return NULL;
}


/**
 * Get the translation from a message ID
 * @param msg_id message ID
 * @return the translation of `msg_id` on the set local
 */
const char * lv_i18n_get_text(const char * msg_id)
{
    if(current_lang == NULL) return msg_id;

    const lv_i18n_lang_t * lang = current_lang;
    const void * txt;

    // Search in current locale
    if(lang->singulars != NULL) {
        txt = __lv_i18n_get_text_core(lang->singulars, msg_id);
        if (txt != NULL) return txt;
    }

    // Try to fallback
    if(lang == current_lang_pack[0]) return msg_id;
    lang = current_lang_pack[0];

    // Repeat search for default locale
    if(lang->singulars != NULL) {
        txt = __lv_i18n_get_text_core(lang->singulars, msg_id);
        if (txt != NULL) return txt;
    }

    return msg_id;
}

/**
 * Get the translation from a message ID and apply the language's plural rule to get correct form
 * @param msg_id message ID
 * @param num an integer to select the correct plural form
 * @return the translation of `msg_id` on the set local
 */
const char * lv_i18n_get_text_plural(const char * msg_id, int32_t num)
{
    if(current_lang == NULL) return msg_id;

    const lv_i18n_lang_t * lang = current_lang;
    const void * txt;
    lv_i18n_plural_type_t ptype;

    // Search in current locale
    if(lang->locale_plural_fn != NULL) {
        ptype = lang->locale_plural_fn(num);

        if(lang->plurals[ptype] != NULL) {
            txt = __lv_i18n_get_text_core(lang->plurals[ptype], msg_id);
            if (txt != NULL) return txt;
        }
    }

    // Try to fallback
    if(lang == current_lang_pack[0]) return msg_id;
    lang = current_lang_pack[0];

    // Repeat search for default locale
    if(lang->locale_plural_fn != NULL) {
        ptype = lang->locale_plural_fn(num);

        if(lang->plurals[ptype] != NULL) {
            txt = __lv_i18n_get_text_core(lang->plurals[ptype], msg_id);
            if (txt != NULL) return txt;
        }
    }

    return msg_id;
}

/**
 * Get the name of the currently used locale.
 * @return name of the currently used locale. E.g. "en-GB"
 */
const char * lv_i18n_get_current_locale(void)
{
    if(!current_lang) return NULL;
    return current_lang->locale_name;
}
