/* stars.c — Level 2: full-screen control by writing the text page directly.
 *
 * The Apple II's video hardware constantly scans the text page in RAM
 * ($0400-$07BF, 40 columns x 24 rows): writing a character code to the right
 * address IS drawing. A prompt sits on the bottom row; type a number and hit
 * RETURN to scatter that many bright stars over the field. q quits.
 *
 * Build & run:  make tty PROG=stars     (curses interface — it renders the
 *                                        real screen memory; the plain
 *                                        `make run` terminal stream only
 *                                        shows ROM COUT1 output)
 */
#include <stdio.h>
#include <stdlib.h>
#include <conio.h>
#include <apple2.h>

#define WIDTH   40
#define HEIGHT  24
#define PROMPTY (HEIGHT - 1)             /* bottom row holds the prompt */

static char *const scr = (char *)0x0400; /* text page 1: the screen itself */

/* Screen codes are NOT plain ASCII: the //e character set cc65 switches in
 * at startup expects ASCII with bit 7 flipped — the same transformation
 * cc65's own cputc() applies (`eor #$80`). Every write below goes through
 * that rule; e.g. 'A' (0x41) is stored as 0xC1, space (0x20) as 0xA0. */
#define SCR(c) ((char)((c) ^ 0x80))

/* Write a NUL-terminated string into screen memory at (x, y). */
static void puts_at(int x, int y, const char *s)
{
    char *p = scr + y * WIDTH + x;
    while (*s != '\0')
        *p++ = SCR(*s++);
}

/* Blank the field (everything above the prompt row). */
static void clear_field(void)
{
    int i;
    for (i = 0; i < PROMPTY * WIDTH; ++i)
        scr[i] = SCR(' ');
}

/* Place n stars at random positions in the field. SCR('*') = 0xAA: with bit
 * 7 set this cell renders as normal (bright) video — a star on the dark
 * field. (Codes WITHOUT bit 7 in $00-$3F render inverse video instead; see
 * the screen-codes section of the Apple II notes.) */
static void scatter(int n)
{
    int i;
    for (i = 0; i < n; ++i) {
        int x = rand() % WIDTH;
        int y = rand() % PROMPTY;        /* never cover the prompt */
        scr[y * WIDTH + x] = SCR('*');
    }
}

int main(void)
{
    static const char prompt[] = "STARS 0-99, Q=QUIT: ";
    const int plen = sizeof prompt - 1;  /* without the NUL */
    int n;
    int ecol;

    __randomize();                       /* seed from the ROM random counters */

    for (;;) {
        clear_field();
        puts_at(0, PROMPTY, prompt);

        /* Read a number, echoing digits right after the prompt. */
        n = 0;
        ecol = plen;
        for (;;) {
            /* & 0x7F: bobbin's unimplemented OpenApple switch makes cgetc()
             * keep the high bit set; the mask is a no-op on real hardware. */
            int c = cgetc() & 0x7F;
            if (c == 'q' || c == 'Q')
                return 0;
            if (c >= '0' && c <= '9') {
                if (n < 99)
                    n = n * 10 + (c - '0');
                if (ecol < WIDTH)
                    scr[PROMPTY * WIDTH + ecol++] = SCR(c);
            } else if (c == CH_ENTER) {
                break;
            }
        }
        scatter(n);
    }
    /* The 'q' path returns from main(); the cc65 runtime then jumps to
       DOSWARM ($03D0), which --trap-success turns into a clean bobbin exit.
       (Unreachable code below would be a bug — the loop never ends.) */
}