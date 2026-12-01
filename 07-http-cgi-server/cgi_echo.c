#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *method = getenv("REQUEST_METHOD");
    const char *query = getenv("QUERY_STRING");
    const char *length_text = getenv("CONTENT_LENGTH");
    long length = length_text != NULL ? strtol(length_text, NULL, 10) : 0;
    if (length < 0 || length > 4096)
        return 1;

    char body[4096];
    if (length > 0 && fread(body, 1, (size_t)length, stdin) != (size_t)length)
        return 1;

    printf("Content-Type: text/plain; charset=utf-8\r\n\r\n");
    printf("method=%s\nquery=%s\nbody=", method != NULL ? method : "",
           query != NULL ? query : "");
    fwrite(body, 1, (size_t)length, stdout);
    putchar('\n');
    return 0;
}
