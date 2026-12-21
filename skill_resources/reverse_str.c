#include <stdio.h>
#include <stdint.h>

void reverse_string( char* str )
{
    uint32_t count_char = 0;

    while (str[count_char] != '\0')
    {
        count_char++;
    }

    uint32_t swap_cnt = count_char/2;

    char temp;

    for (uint32_t i = 0; i < swap_cnt; i++ )
    {
        temp = str[i];
        str[i] = str[count_char - 1 - i];
        str[count_char - 1 - i] = temp;
    }
}

int main( void )
{
    // Character Array Initialization
    char str[] = "hello";

    // Pointer to String Literal
    // char* str = "hello";

    printf("String before: %s\n", str);

    reverse_string( str );
    printf("String after: %s\n", str);

    return 0;
}