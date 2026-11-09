#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lvgl.h"
#include "ui/core/app_state.h"
#include "ui/core/language_manager.h"

test_app_state_t g_app;
static unsigned checks;
#define CHECK(expression) do { checks++; if(!(expression)) { \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expression); exit(1); \
} } while(0)

static const char * native_path(const char * path)
{
    return path[0] == 'A' && path[1] == ':' ? path + 2 : path;
}

int lv_fs_open(lv_fs_file_t * file, const char * path, int mode)
{
    (void)mode;
    *file = fopen(native_path(path), "rb");
    return *file != NULL ? 0 : -1;
}

int lv_fs_close(lv_fs_file_t * file)
{
    return fclose(*file);
}

int lv_fs_read(lv_fs_file_t * file, void * buffer, uint32_t amount, uint32_t * read_bytes)
{
    *read_bytes = (uint32_t)fread(buffer, 1, amount, *file);
    return ferror(*file) ? -1 : 0;
}

int lv_fs_dir_open(lv_fs_dir_t * directory, const char * path)
{
    *directory = opendir(native_path(path));
    return *directory != NULL ? 0 : -1;
}

int lv_fs_dir_read(lv_fs_dir_t * directory, char * name, uint32_t size)
{
    struct dirent * entry = readdir(*directory);
    snprintf(name, size, "%s", entry != NULL ? entry->d_name : "");
    return 0;
}

int lv_fs_dir_close(lv_fs_dir_t * directory)
{
    return closedir(*directory);
}

typedef struct {
    const char * key;
    const char * value;
} expected_entry_t;

typedef struct {
    const char * filename;
    const char * language;
    const char * name;
    const expected_entry_t * entries;
    unsigned count;
} expected_pack_t;

#include "pack_expectations.h"

int main(int argument_count, char ** arguments)
{
    CHECK(argument_count == 2);
    for(unsigned cycle = 0; cycle < 2; cycle++) {
        CHECK(LanguageManager_Init(arguments[1]) == 0);
        CHECK(LanguageManager_Count() == (int)(sizeof(packs) / sizeof(packs[0])));
        for(unsigned pack_number = 0; pack_number < sizeof(packs) / sizeof(packs[0]); pack_number++) {
            const expected_pack_t * pack = &packs[pack_number];
            int selected = -1;
            for(int index = 0; index < LanguageManager_Count(); index++) {
                if(strcmp(LanguageManager_PackFile(index), pack->filename) == 0) selected = index;
            }
            CHECK(selected >= 0);
            CHECK(strcmp(LanguageManager_PackLangName(selected), pack->language) == 0);
            CHECK(strcmp(LanguageManager_PackName(selected), pack->name) == 0);
            CHECK(LanguageManager_Load(selected) == 0);
            CHECK(LanguageManager_Current() == selected);
            for(unsigned entry = 0; entry < pack->count; entry++) {
                const expected_entry_t * expected = &pack->entries[entry];
                const char * actual = LanguageManager_Text(expected->key);
                CHECK(strlen(actual) == strlen(expected->value));
                CHECK(memcmp(actual, expected->value, strlen(expected->value) + 1) == 0);
            }
        }
        LanguageManager_Deinit();
    }
    printf("%u complete-pack checks passed: metadata and every UTF-8 body byte, repeated lifecycle\n", checks);
    return 0;
}
