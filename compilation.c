

#include <stdio.h>

#define FORMAT_STRING "%s"
#define MESSAGE "hello, world!\n"

/**
 * Print the configured greeting to standard output.
 *
 * @param argc Number of command-line arguments.
 * @param argv Command-line argument values.
 * @return 0 after successful completion.
 */
int main(int argc, char *argv[])
{
    printf(FORMAT_STRING, MESSAGE);
    return 0;
}