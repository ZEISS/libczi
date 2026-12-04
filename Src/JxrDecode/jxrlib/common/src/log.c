#include "../include/log.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

static void (*g_pfn_log_func)(JxrLogLevel, const char*) = NULL;

void JxrLibLog(JxrLogLevel log_level, const char* format, ...)
{
    void (*log_func)(JxrLogLevel, const char*) = g_pfn_log_func;
    if (log_func == NULL)
    {
        return;
    }

    va_list args;
    va_start(args, format);

    va_list args_copy;
    va_copy(args_copy, args);

    char string_on_stack[1024];
    int length = vsnprintf(string_on_stack, sizeof(string_on_stack), format, args);

    char* string_on_heap = NULL;
    const char* log_text = NULL;

    if (length >= 0)
    {
        if ((size_t)length < sizeof(string_on_stack))
        {
            log_text = string_on_stack;
        }
        else
        {
            string_on_heap = (char*)malloc((size_t)length + 1);
            if (string_on_heap != NULL)
            {
                int formatted_length = vsnprintf(
                    string_on_heap,
                    (size_t)length + 1,
                    format,
                    args_copy);

                if (formatted_length == length)
                {
                    log_text = string_on_heap;
                }
            }
        }
    }

    va_end(args_copy);
    va_end(args);

    if (log_text != NULL)
    {
        log_func(log_level, log_text);
    }

    free(string_on_heap);
}

void SetJxrLogFunction(void (*log_func)(JxrLogLevel log_level, const char* log_text))
{
    g_pfn_log_func = log_func;
}