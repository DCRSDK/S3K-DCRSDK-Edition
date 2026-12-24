#include "runtime.h"

#include <stdio.h>
#include <string.h>

#define REPORT_COLUMNS 48
#define REPORT_LINES 64
#define PAGE_LINES 12

static const char *filesystem = "none";
static char rom_path[32];
static char bank_path[40];
static char save_path[40];
static char report_lines[REPORT_LINES][REPORT_COLUMNS + 1];
static unsigned report_row;
static unsigned report_column;
static unsigned current_scene;
static unsigned current_frame;
static unsigned current_attraction;
static unsigned current_level;
static unsigned current_time;
static bool have_context;

bool chaotix_dc_find_filesystem(void)
{
    static const char *roots[] = {"/pc", "/cd"};

    if (strcmp(filesystem, "none")) {
        return true;
    }
    for (unsigned index = 0; index < 2; index++) {
        snprintf(rom_path, sizeof(rom_path), "%s/knuckles.32x", roots[index]);
        FILE *file = fopen(rom_path, "rb");
        if (!file) {
            continue;
        }
        fclose(file);
        filesystem = roots[index];
        snprintf(bank_path, sizeof(bank_path), "%s/chaotix-fm81.bank", filesystem);
        snprintf(save_path, sizeof(save_path), "%s/chaotix-dreamcast.sav", filesystem);
        return true;
    }
    chaotix_dc_report("Original ROM not found.\nTried /pc/knuckles.32x\nThen /cd/knuckles.32x\n");
    return false;
}

bool chaotix_dc_console_available(void)
{
    return !strcmp(filesystem, "/pc");
}

bool chaotix_dc_disc_filesystem(void)
{
    return !strcmp(filesystem, "/cd");
}

const char *chaotix_dc_filesystem(void)
{
    return filesystem;
}

const char *chaotix_dc_rom_path(void)
{
    return rom_path;
}

const char *chaotix_dc_bank_path(void)
{
    return bank_path;
}

const char *chaotix_dc_save_path(void)
{
    return save_path;
}

static void next_report_line(void)
{
    if (report_row + 1 == REPORT_LINES) {
        memmove(report_lines, report_lines + 1, sizeof(report_lines) - sizeof(report_lines[0]));
    } else {
        report_row++;
    }
    memset(report_lines[report_row], 0, sizeof(report_lines[report_row]));
    report_column = 0;
}

void chaotix_dc_vreport(const char *format, va_list arguments)
{
    char message[1024];
    va_list console_arguments;
    va_copy(console_arguments, arguments);
    vsnprintf(message, sizeof(message), format, arguments);
    if (chaotix_dc_console_available()) {
        vfprintf(stderr, format, console_arguments);
    }
    va_end(console_arguments);

    /* Fixed storage also works when the failure is an allocation failure.
     * Character wrapping preserves every diagnostic field, including hex data. */
    for (const char *cursor = message; *cursor; cursor++) {
        if (*cursor == '\n') {
            next_report_line();
        } else {
            if (report_column == REPORT_COLUMNS) {
                next_report_line();
            }
            report_lines[report_row][report_column++] =
                *cursor >= 32 && *cursor <= 126 ? *cursor : ' ';
        }
    }
}

void chaotix_dc_report(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    chaotix_dc_vreport(format, arguments);
    va_end(arguments);
}

void chaotix_dc_begin_frame(
    unsigned scene, unsigned frame, unsigned attraction, unsigned level, unsigned time_of_day)
{
    current_scene = scene;
    current_frame = frame;
    current_attraction = attraction;
    current_level = level;
    current_time = time_of_day;
    have_context = true;
    report_row = 0;
    report_column = 0;
    memset(report_lines, 0, sizeof(report_lines));
}

unsigned chaotix_dc_failure_pages(void)
{
    unsigned count = report_row + (report_column != 0);
    return count ? (count + PAGE_LINES - 1) / PAGE_LINES : 1;
}

void chaotix_dc_failure_line(unsigned page, unsigned row, int result, char line[49])
{
    line[0] = 0;
    if (row == 0) {
        snprintf(line, 49, "CHAOTIX - Perf86 - STOPPED (%d)", result);
    } else if (row == 1) {
        if (have_context) {
            snprintf(line, 49, "Scene %02x  Refresh %u", current_scene, current_frame);
        } else {
            snprintf(line, 49, "Startup failure");
        }
    } else if (row == 2) {
        snprintf(line,
                 49,
                 "Root %s  Stage %u/%u  Time %u",
                 filesystem,
                 current_attraction,
                 current_level,
                 current_time);
    } else if (row >= 4 && row < 4 + PAGE_LINES) {
        unsigned index = page * PAGE_LINES + row - 4;
        if (index == 0 && report_row == 0 && report_column == 0) {
            snprintf(line, 49, "No detailed diagnostic was emitted.");
            return;
        }
        if (index <= report_row && index < REPORT_LINES) {
            memcpy(line, report_lines[index], REPORT_COLUMNS + 1);
        }
    } else if (row == 16) {
        snprintf(line, 49, "Photograph report. Page %u/%u", page + 1, chaotix_dc_failure_pages());
    } else if (row == 17) {
        snprintf(line, 49, "Left/Right: pages. Start + L + R: exit.");
    }
}
