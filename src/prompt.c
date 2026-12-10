/* prompt.c — Level 1: keyboard in, text back out.
 *
 * Waits for a line of typing, echoes it as you type, then prints it back
 * transformed (reversed, case-swapped). Exercises the two keyboard basics:
 *   cgetc()    — wait for one key, return its code (RETURN = 0x0D)
 *   putchar()  — echo a character (stdio, goes through the ROM's COUT1)
 *
 * Build & run:  make run PROG=prompt
 */
#include <stdio.h>
#include <conio.h>
#include <apple2.h>

int main(void)
{
    char line[40];
    int n = 0;
    int c;
    int i;

    clrscr();                              /* start from a clean screen */
    printf("TYPE A LINE, THEN RETURN: ");

    for (;;) {
        /* Mask off the high bit. cc65's cgetc() only masks when the
         * OpenApple key is NOT down, but bobbin leaves that soft switch
         * ($C061) unimplemented — it reads as the 0xFF boot pattern, so
         * cgetc() returns keys with bit 7 set ('A' = 0xC1, RETURN = 0x8D).
         * Masking is a no-op on a real //e, so this code is portable. */
        c = cgetc() & 0x7F;
        if (c == CH_ENTER)                /* RETURN = 0x0D (apple2.h) */
            break;
        if (c == 0x08) {                 /* backspace; bobbin maps DEL here */
            if (n > 0) {
                --n;
                printf("\b \b");         /* erase last echoed char */
            }
            continue;
        }
        if (n < (int)sizeof line - 1) {
            line[n++] = c;
            putchar(c);                  /* echo as we go */
        }
    }
    line[n] = '\0';
    printf("\n");

    printf("ECHO: %s\n", line);
    printf("REVERSED, CASE-SWAPPED: ");
    for (i = n - 1; i >= 0; --i) {
        char ch = line[i];
        if (ch >= 'a' && ch <= 'z')
            ch -= 'a' - 'A';
        else if (ch >= 'A' && ch <= 'Z')
            ch += 'a' - 'A';
        putchar(ch);
    }
    printf("\n");
    return 0;
}