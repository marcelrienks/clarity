#include <cstdarg>
#include <cstdio>
#include <cstring>

#ifdef TEST_LOGS

static char last_message[256] = {0};
static int duplicate_count = 0;
static bool suppressing = false;

/// Prints a `[T]` line and suppresses back-to-back repeats (see logging.h)
void log_t_impl(const char *format, ...)
{
    char current_message[256];

    va_list args;
    va_start(args, format);
    vsnprintf(current_message, sizeof(current_message), format, args);
    va_end(args);

    if (strcmp(current_message, last_message) == 0)
    {
        duplicate_count++;

        // Print every 25th duplicate
        if (duplicate_count % 25 == 0)
        {
            printf("[T] %s (x%d)\n", current_message, duplicate_count + 1);
        }
        // Otherwise suppress the message
        suppressing = true;
    }
    else
    {
        // New message - reset tracking
        if (suppressing && duplicate_count > 0)
        {
            // If we were suppressing, show final count before new message
            if (duplicate_count % 25 != 0)
            {
                printf("[T] (total x%d)\n", duplicate_count + 1);
            }
        }

        // Print the new message
        printf("[T] %s\n", current_message);

        // Update tracking state
        strncpy(last_message, current_message, sizeof(last_message) - 1);
        last_message[sizeof(last_message) - 1] = '\0';
        duplicate_count = 0;
        suppressing = false;
    }
}

#endif // TEST_LOGS