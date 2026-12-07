/* WebAssembly entry points for the browser page (index.html).
 *
 * The page copies lexicon.tsv into memory from web_lexicon_buffer(), calls
 * web_lexicon(), then for each utterance writes UTF-8 text to web_text()
 * and calls web_speak().  Same pipeline as main.c; the samples are the
 * 16-bit PCM that `mitalk -o` writes.
 */
#include "include/libc.h"
#include "../mitalk.h"

size_t heap_mark(void);
void heap_reset(size_t mark);
extern char web_error[256];

#define EXPORT(name) __attribute__((export_name(#name)))
#define MAXTEXT 4096

static char text[MAXTEXT + 1];
static size_t mark;
static short *pcm;
static char *phono2;

EXPORT(web_text) char *web_text(void) { return text; }
EXPORT(web_text_max) int web_text_max(void) { return MAXTEXT; }
EXPORT(web_pcm) short *web_pcm(void) { return pcm; }
EXPORT(web_phono2) char *web_phono2(void) { return phono2; }
EXPORT(web_error) char *web_error_text(void) { return web_error; }
EXPORT(web_lexicon_buffer) char *web_lexicon_buffer(size_t n) { return malloc(n + 1); }

/* Index the n bytes at buf.  Everything allocated up to here (the lexicon,
 * and the letter-to-sound tables, built now) stays; the rest of the heap is
 * reused by each utterance. */
EXPORT(web_lexicon) void web_lexicon(char *buf, size_t n)
{
    buf[n] = 0;
    lexicon_parse(buf, n);
    int syms[8], stress[8];
    lts_word("a", syms, stress, 8);
    mark = heap_mark();
}

/* Speak text (phonemic != 0: the book's phonemic notation).  Returns the
 * number of samples at web_pcm(), or -1 with a message at web_error(). */
EXPORT(web_speak) int web_speak(int phonemic)
{
    heap_reset(mark);
    pcm = NULL;
    phono2 = NULL;
    web_error[0] = 0;
    text[MAXTEXT] = 0;

    char **lines;
    int nlines = 0;
    if (phonemic) {
        lines = xmalloc(sizeof *lines);
        lines[nlines++] = text;
    } else {
        int nsent;
        Sentence *s = text_normalize(text, &nsent);
        lines = xmalloc((nsent ? nsent : 1) * sizeof *lines);
        for (int i = 0; i < nsent; i++) {
            PWord *w;
            int nw = parser_parse(&s[i], &w);
            lines[nlines++] = phono_phono2(w, nw);
        }
    }

    size_t len = 1;
    for (int i = 0; i < nlines; i++)
        len += strlen(lines[i]) + 1;
    phono2 = xmalloc(len);
    for (int i = 0; i < nlines; i++)
        strcat(strcat(phono2, lines[i]), "\n");

    double *audio = NULL;
    size_t n = 0;
    for (int i = 0; i < nlines; i++) {
        Utterance u;
        utt_init(&u);
        if (prosod_parse(lines[i], &u) != 0)
            return -1;
        prosod_durations(&u);
        Tracks tr;
        int total = phonet_run(&u, &tr);
        double *f0 = f0_contour(&u, total);
        int nframes;
        double (*frames)[NKPAR] = phonet_frames(&tr, total, f0, &nframes);
        audio = xrealloc(audio, (n + (size_t)nframes * NWS) * sizeof *audio);
        klatt_synthesize((const double (*)[NKPAR])frames, nframes, audio + n);
        n += (size_t)nframes * NWS;
    }
    pcm = pcm16(audio, n);
    return (int)n;
}
