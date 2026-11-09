#ifndef LANGUAGE_MANAGER_TEST_LVGL_H
#define LANGUAGE_MANAGER_TEST_LVGL_H

#include <stdio.h>
#include <stdint.h>
#include <dirent.h>

typedef FILE * lv_fs_file_t;
typedef DIR * lv_fs_dir_t;

#define LV_FS_STDIO_LETTER 'A'
#define LV_FS_RES_OK 0
#define LV_FS_MODE_RD 1
#define lv_snprintf snprintf
#define LV_LOG_ERROR(...) ((void)0)
#define LV_LOG_WARN(...) ((void)0)
#define LV_LOG_USER(...) ((void)0)

int lv_fs_open(lv_fs_file_t * file, const char * path, int mode);
int lv_fs_close(lv_fs_file_t * file);
int lv_fs_read(lv_fs_file_t * file, void * buffer, uint32_t amount, uint32_t * read_bytes);
int lv_fs_dir_open(lv_fs_dir_t * directory, const char * path);
int lv_fs_dir_read(lv_fs_dir_t * directory, char * name, uint32_t size);
int lv_fs_dir_close(lv_fs_dir_t * directory);

#endif
