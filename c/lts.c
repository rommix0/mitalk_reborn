/* Letter-to-sound rules and lexical stress (chapter 6).  Port of mitalk/lts.py.
 *
 * Hunnicutt's (1976b) rules from docs/book/ch06_letter_to_sound.md, via
 * tables.h.  Stage 1 strips suffixes and prefixes, stage 2 converts the
 * consonants of the root, stage 3 prefixes, root vowels and suffixes; then
 * the cyclic and noncyclic stress rules of 6.3.  Tokens (letters, phonemes,
 * boundaries) are interned to small integers; a context variable is stored
 * as -(index + 1).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mitalk.h"

#define MAXTOK 256
#define MAXSEQ 16
#define BARRIER (-1)                /* an unconverted letter in a phoneme sequence */

typedef struct { int n; short t[MAXSEQ]; } Seq;
typedef struct { int nalt; Seq *alt; } Var;
typedef struct { const char *s1; Seq s1t, s2, left, right; int lleft, lright; } Rule;

static char tokname[MAXTOK][4];
static int ntok, inited;
static short tok_seg[MAXTOK];       /* Klatt segment of a phoneme token, -1 */
static short T_HASH, T_PLUS, T_EQ;
static Var vars[NLTS_VAR];
static Rule *r_qcon, *r_cons, *r_prefix, *r_suffix, *r_vowel;

static int intern(const char *s, size_t n)
{
    for (int i = 0; i < ntok; i++)
        if (strlen(tokname[i]) == n && !memcmp(tokname[i], s, n))
            return i;
    if (n >= sizeof tokname[0] || ntok == MAXTOK) {
        fprintf(stderr, "lts: token table overflow\n");
        exit(1);
    }
    memcpy(tokname[ntok], s, n);
    tokname[ntok][n] = 0;
    return ntok++;
}

/* "L E $B" -> tokens; stops at end or at '|'.  Returns the end pointer. */
static const char *parse_seq(const char *s, Seq *q)
{
    q->n = 0;
    while (*s && *s != '|') {
        while (*s == ' ')
            s++;
        const char *b = s;
        while (*s && *s != ' ' && *s != '|')
            s++;
        if (s == b)
            continue;
        size_t n = (size_t)(s - b);
        int t = 0, ok = 1;
        if (*b == '$') {
            ok = 0;
            for (int v = 0; v < NLTS_VAR; v++)
                if (strlen(LTS_VAR[v].name) == n && !memcmp(LTS_VAR[v].name, b, n)) {
                    t = -(v + 1);
                    ok = 1;
                }
        } else
            t = intern(b, n);
        if (!ok || q->n == MAXSEQ) {
            fprintf(stderr, "lts: bad rule token %.*s\n", (int)n, b);
            exit(1);
        }
        q->t[q->n++] = (short)t;
    }
    return s;
}

static Rule *load_rules(const LtsRule *src, int n)
{
    Rule *r = xmalloc((size_t)n * sizeof *r);
    for (int i = 0; i < n; i++) {
        r[i].s1 = src[i].s1;
        r[i].s1t.n = 0;
        for (const char *c = src[i].s1; *c; c++)
            r[i].s1t.t[r[i].s1t.n++] = (short)intern(c, 1);
        parse_seq(src[i].s2, &r[i].s2);
        parse_seq(src[i].left, &r[i].left);
        parse_seq(src[i].right, &r[i].right);
        r[i].lleft = src[i].lleft;
        r[i].lright = src[i].lright;
    }
    return r;
}

static void init(void)
{
    if (inited)
        return;
    inited = 1;
    T_HASH = (short)intern("#", 1);
    T_PLUS = (short)intern("+", 1);
    T_EQ = (short)intern("=", 1);
    for (int v = 0; v < NLTS_VAR; v++) {
        int nalt = 1;
        for (const char *c = LTS_VAR[v].alts; *c; c++)
            nalt += *c == '|';
        vars[v].nalt = nalt;
        vars[v].alt = xmalloc((size_t)nalt * sizeof *vars[v].alt);
        const char *s = LTS_VAR[v].alts;
        for (int a = 0; a < nalt; a++) {
            s = parse_seq(s, &vars[v].alt[a]);
            if (*s == '|')
                s++;
        }
    }
    r_qcon = load_rules(LTS_QCON, NLTS_QCON);
    r_cons = load_rules(LTS_CONS, NLTS_CONS);
    r_prefix = load_rules(LTS_PREFIX, NLTS_PREFIX);
    r_suffix = load_rules(LTS_SUFFIX, NLTS_SUFFIX);
    r_vowel = load_rules(LTS_VOWEL, NLTS_VOWEL);
    for (int i = 0; i < MAXTOK; i++)
        tok_seg[i] = -1;
    for (int i = 0; i < NLTS_PHONEMES; i++) {
        int seg = seg_lookup(LTS_PHONEMES[i][1]);
        if (seg < 0) {
            fprintf(stderr, "lts: unknown segment %s\n", LTS_PHONEMES[i][1]);
            exit(1);
        }
        tok_seg[intern(LTS_PHONEMES[i][0], strlen(LTS_PHONEMES[i][0]))] = (short)seg;
    }
}

/* ------------------------------------------------------- rule matching */
static int fwd(const short *seq, int len, int i, const short *t, int nt)
{
    if (!nt)
        return 1;
    if (t[0] >= 0)
        return i < len && seq[i] == t[0] && fwd(seq, len, i + 1, t + 1, nt - 1);
    const Var *v = &vars[-t[0] - 1];
    for (int a = 0; a < v->nalt; a++) {
        const Seq *q = &v->alt[a];
        if (i + q->n > len)
            continue;
        int k = 0;
        while (k < q->n && seq[i + k] == q->t[k])
            k++;
        if (k == q->n && fwd(seq, len, i + q->n, t + 1, nt - 1))
            return 1;
    }
    return 0;
}

/* Does seq[0..i) end with t[0..nt)? */
static int back(const short *seq, int i, const short *t, int nt)
{
    if (!nt)
        return 1;
    short last = t[nt - 1];
    if (last >= 0)
        return i >= 1 && seq[i - 1] == last && back(seq, i - 1, t, nt - 1);
    const Var *v = &vars[-last - 1];
    for (int a = 0; a < v->nalt; a++) {
        const Seq *q = &v->alt[a];
        if (i < q->n)
            continue;
        int k = 0;
        while (k < q->n && seq[i - q->n + k] == q->t[k])
            k++;
        if (k == q->n && back(seq, i - q->n, t, nt - 1))
            return 1;
    }
    return 0;
}

typedef struct { short nph; short ph[MAXSEQ]; } Cell;   /* nph -1 = unconverted */

typedef struct {
    int n;
    short *ch;                      /* letter tokens */
    Cell *c;
    short *buf;                     /* scratch phoneme sequence */
} LWord;

static int is_bound(short t) { return t == T_HASH || t == T_PLUS || t == T_EQ; }

static int phones(const LWord *w, int a, int b, short *out)
{
    int m = 0;
    for (int j = a; j < b; j++) {
        if (w->c[j].nph < 0)
            out[m++] = BARRIER;
        else
            for (int k = 0; k < w->c[j].nph; k++)
                out[m++] = w->c[j].ph[k];
    }
    return m;
}

static int apply(LWord *w, int i, const Rule *r)
{
    int n = r->s1t.n;
    for (int k = 0; k < n; k++) {
        int j = i + k;
        if (j >= w->n || w->ch[j] != r->s1t.t[k] || (!is_bound(r->s1t.t[k]) && w->c[j].nph >= 0))
            return 0;
    }
    if (r->left.n) {
        int ok;
        if (r->lleft)
            ok = back(w->ch, i, r->left.t, r->left.n);
        else
            ok = back(w->buf, phones(w, 0, i, w->buf), r->left.t, r->left.n);
        if (!ok)
            return 0;
    }
    if (r->right.n) {
        int ok;
        if (r->lright)
            ok = fwd(w->ch, w->n, i + n, r->right.t, r->right.n);
        else
            ok = fwd(w->buf, phones(w, i + n, w->n, w->buf), 0, r->right.t, r->right.n);
        if (!ok)
            return 0;
    }
    int first = 1;
    for (int k = 0; k < n; k++) {
        if (is_bound(r->s1t.t[k]))
            continue;
        Cell *c = &w->c[i + k];
        if (first) {
            c->nph = (short)r->s2.n;
            memcpy(c->ph, r->s2.t, (size_t)r->s2.n * sizeof *c->ph);
            first = 0;
        } else
            c->nph = 0;
    }
    return 1;
}

/* Left to right over [lo, hi): the first matching rule at each letter. */
static void scan(LWord *w, int lo, int hi, const Rule *rules, int nrules, int qcon_at)
{
    int i = lo;
    while (i < hi) {
        int step = 1;
        if (w->c[i].nph < 0) {
            int done = 0;
            if (i == qcon_at)
                for (int k = 0; k < NLTS_QCON && !done; k++)
                    if (apply(w, i, &r_qcon[k])) {
                        step = r_qcon[k].s1t.n;
                        done = 1;
                    }
            for (int k = 0; k < nrules && !done; k++)
                if (apply(w, i, &rules[k])) {
                    step = rules[k].s1t.n;
                    done = 1;
                }
        }
        i += step;
    }
}

/* ------------------------------------------------------------- stage 1 */
static int is_vowel_letter(char c) { return c && strchr("AEIOUY", c) != NULL; }

static int has_cv(const char *s, size_t n)
{
    int v = 0, c = 0;
    for (size_t i = 0; i < n; i++) {
        if (is_vowel_letter(s[i]))
            v = 1;
        else if (s[i] >= 'A' && s[i] <= 'Z')
            c = 1;
    }
    return v && c;
}

static int ends(const char *s, size_t n, const char *t, size_t m)
{
    return m <= n && !memcmp(s + n - m, t, m);
}

static int is_inflection(const char *t)
{
    static const char *const INFL[] = { "S", "ES", "'S", "S'", "ED", "ING", "ER", "EST" };
    for (size_t i = 0; i < sizeof INFL / sizeof *INFL; i++)
        if (!strcmp(t, INFL[i]))
            return 1;
    return 0;
}

static int in_list(const char *list, const char *text)
{
    char key[32];
    size_t n = strlen(text);
    if (n + 3 > sizeof key)
        return 0;
    key[0] = ' ';
    memcpy(key + 1, text, n);
    key[n + 1] = ' ';
    key[n + 2] = 0;
    return strstr(list, key) != NULL;
}

/* Strip affixes of letters[0..n).  Fills pre[] (prefix indices) and suf[]
 * (suffix indices, left to right); root is letters[*r0 .. *r0 + *rlen) with
 * a possible y restored in place. */
static void affixes(char *letters, size_t n, int *pre, int *npre, int *suf, int *nsuf,
                    size_t *r0, size_t *rlen)
{
    char *tmp = xmalloc(n + 1);
    size_t len = n;
    int ns = 0;                     /* found right to left: suf[0] is the last suffix */
    for (;;) {
        int e_omit = ns && is_vowel_letter(LTS_SUFFIXES[suf[ns - 1]].text[0]);
        int found = -1;
        size_t rest = 0;
        for (int s = 0; s < NLTS_SUFFIXES && found < 0; s++) {
            const char *text = LTS_SUFFIXES[s].text;
            size_t tl = strlen(text);
            size_t sl = e_omit && tl > 1 && text[tl - 1] == 'E' ? tl - 1 : tl;
            int full = ends(letters, len, text, tl);
            if (!full && !ends(letters, len, text, sl))
                continue;
            rest = len - (full ? tl : sl);
            memcpy(tmp, letters, rest);
            if (LTS_SUFFIXES[s].type == 'P' && rest && tmp[rest - 1] == 'I')
                tmp[rest - 1] = 'Y';
            if (has_cv(tmp, rest))
                found = s;
        }
        if (found < 0)
            break;
        if (ns) {
            const LtsSuffix *right = &LTS_SUFFIXES[suf[ns - 1]];
            int code = LTS_SUFFIXES[found].code;
            if (code >> 6 || !((code >> 3) & right->code & 7))
                break;
            if (LTS_SUFFIXES[found].type == 'E' && !is_inflection(right->text) &&
                is_vowel_letter(right->text[0]))
                break;
        }
        suf[ns++] = found;
        memcpy(letters, tmp, rest);
        len = rest;
    }
    for (int i = 0; i < ns / 2; i++) {
        int t = suf[i];
        suf[i] = suf[ns - 1 - i];
        suf[ns - 1 - i] = t;
    }
    *nsuf = ns;

    size_t start = 0;
    int np = 0;
    for (;;) {
        int found = -1;
        for (int p = 0; p < NLTS_PREFIXES && found < 0; p++) {
            size_t pl = strlen(LTS_PREFIXES[p]);
            if (pl <= len - start && !memcmp(letters + start, LTS_PREFIXES[p], pl) &&
                has_cv(letters + start + pl, len - start - pl))
                found = p;
        }
        if (found < 0)
            break;
        pre[np++] = found;
        start += strlen(LTS_PREFIXES[found]);
    }
    *npre = np;
    *r0 = start;
    *rlen = len - start;
    free(tmp);
}

/* -------------------------------------------------------------- stress */
enum { K_PRE, K_ROOT, K_SUF };

typedef struct {
    int n;
    int *sym, *st, *mi;             /* per segment: Klatt symbol, stress, morph */
    int nm;
    int *kind, *end;                /* per morph */
    const char **text;
} Stress;

static int is_long(int s)
{
    return s == S_EY || s == S_IY || s == S_AY || s == S_OW || s == S_UW || s == S_OY ||
           s == S_AW;
}

static int is_short(int s)
{
    return s == S_AA || s == S_EH || s == S_IH || s == S_AO || s == S_UH || s == S_AH ||
           s == S_AX || s == S_AE || s == S_IX;
}

static int is_vowel(int s) { return is_long(s) || is_short(s) || s == S_EL || s == S_EM || s == S_ER; }

static int vowels(const Stress *x, int end, int *V)
{
    int n = 0;
    for (int k = 0; k < end; k++)
        if (is_vowel(x->sym[k]))
            V[n++] = k;
    return n;
}

static int cons_after(const int *V, int nv, int j, int end)
{
    return (j + 1 < nv ? V[j + 1] : end) - V[j] - 1;
}

static int place(Stress *x, const int *V, int nv, int j)
{
    if (j >= 0 && j < nv && x->kind[x->mi[V[j]]] != K_PRE) {
        x->st[V[j]] = 1;
        return 1;
    }
    return 0;
}

static int weak(const Stress *x, const int *V, int nv, int j, int end)
{
    int ca = cons_after(V, nv, j, end);
    return (!is_long(x->sym[V[j]]) && ca <= 1) || ca == 0;
}

static int fin(const Stress *x, const int *V, int nv, int j, int end)
{
    return !is_long(x->sym[V[j]]) || cons_after(V, nv, j, end) == 0;
}

static void msr(Stress *x, int end, int *V)
{
    int n = vowels(x, end, V);
    int ok1 = n >= 3 && weak(x, V, n, n - 2, end) && fin(x, V, n, n - 1, end);
    int ok2 = n >= 2 && fin(x, V, n, n - 1, end);
    if ((ok1 && place(x, V, n, n - 3)) || (ok2 && place(x, V, n, n - 2)))
        return;
    if (n >= 1)
        place(x, V, n, n - 1);
}

static int last_primary(const Stress *x, const int *V, int n)
{
    int p = -1;
    for (int j = 0; j < n; j++)
        if (x->st[V[j]] == 1)
            p = j;
    return p;
}

static void ssr(Stress *x, int end, int *V)
{
    int n = vowels(x, end, V);
    int p = last_primary(x, V, n);
    if (p < 0)
        return;
    int ok1 = p >= 3 && weak(x, V, n, p - 2, end);
    if ((ok1 && place(x, V, n, p - 3)) || (p >= 2 && place(x, V, n, p - 2)))
        return;
    if (p >= 1)
        place(x, V, n, p - 1);
}

static void asr(Stress *x, int end, int *V)
{
    int n = vowels(x, end, V);
    int p = last_primary(x, V, n);
    if (p < 0 || p != n - 1)
        return;
    int ok1 = p >= 3 && cons_after(V, n, p - 2, end) == 0;
    if (ok1 && place(x, V, n, p - 3))
        return;
    if (p >= 2)
        place(x, V, n, p - 2);
}

/* RECONSTRUCTION: inflections count as ignored. */
static int ignored(const char *t)
{
    return in_list(LTS_IGNORED, t) || !strcmp(t, "S") || !strcmp(t, "'S") || !strcmp(t, "S'");
}

static void cycle(Stress *x, int end, const char *suf, int *V)
{
    if (suf && (in_list(LTS_FINAL, suf) || in_list(LTS_PENULT, suf))) {
        int n = vowels(x, end, V);
        place(x, V, n, n - (in_list(LTS_FINAL, suf) ? 1 : 2));
        if (ignored(suf) || in_list(LTS_RETAIN, suf))
            return;
        ssr(x, end, V);
        asr(x, end, V);
        return;
    }
    if (suf && ignored(suf))
        return;
    msr(x, end, V);
    ssr(x, end, V);
    asr(x, end, V);
}

static void shorten_destress(Stress *x, int seg)
{
    static const int FROM[] = { S_EY, S_IY, S_AY, S_OW, S_UW };
    static const int TO[] = { S_AE, S_EH, S_IH, S_AA, S_UH };
    x->st[seg] = 0;
    for (int i = 0; i < 5; i++)
        if (x->sym[seg] == FROM[i]) {
            x->sym[seg] = TO[i];
            break;
        }
}

static int in_suffix_list(const Stress *x, int seg, const char *list)
{
    return x->kind[x->mi[seg]] == K_SUF && in_list(list, x->text[x->mi[seg]]);
}

static void stress_run(Stress *x)
{
    int nseg = x->n;
    int *V = xmalloc((size_t)(nseg + 1) * sizeof *V);
    int *D = xmalloc((size_t)(nseg + 1) * sizeof *D);
    int root = 0;
    while (x->kind[root] != K_ROOT)
        root++;
    cycle(x, x->end[root], NULL, V);
    for (int m = root + 1; m < x->nm; m++)
        cycle(x, x->end[m], x->text[m], V);

    int tail = x->nm;
    while (tail > root + 1 && ignored(x->text[tail - 1]))
        tail--;
    int nv = vowels(x, nseg, V);

    /* Destressing rule. */
    int *hit = xmalloc((size_t)(nv + 1) * sizeof *hit);
    for (int j = 1; j < nv - 1; j++)
        hit[j] = x->st[V[j]] && cons_after(V, nv, j, nseg) == 1 && x->st[V[j + 1]];
    for (int j = 1; j < nv - 1; j++)
        if (hit[j])
            shorten_destress(x, V[j]);
    free(hit);
    if (nv >= 2 && !is_long(x->sym[V[0]]) && x->st[V[0]] && cons_after(V, nv, 0, nseg) == 1 &&
        x->st[V[1]])
        shorten_destress(x, V[0]);

    /* Compound Stress Rule. */
    int dom_end = x->end[tail - 1];
    int nd = vowels(x, dom_end, D);
    int keep = -1;
    for (int j = 0; j < nv; j++)
        if (x->st[V[j]] == 1 && in_suffix_list(x, V[j], LTS_RETAIN))
            keep = V[j];
    if (keep < 0) {
        int c1 = -1, c2 = -1, last = -1;
        for (int j = 0; j < nd; j++) {
            if (x->st[D[j]] != 1)
                continue;
            last = D[j];
            if (in_suffix_list(x, D[j], LTS_SPECIAL))
                continue;
            if (j <= nd - 3)
                c1 = D[j];
            if (j <= nd - 2)
                c2 = D[j];
        }
        if (nd >= 3 && x->sym[D[nd - 1]] == S_IY && !x->st[D[nd - 1]] && D[nd - 1] == dom_end - 1)
            keep = c1;
        if (keep < 0)
            keep = c2;
        if (keep < 0)
            keep = last;
    }
    for (int j = 0; j < nv; j++)
        if (x->st[V[j]] == 1 && V[j] != keep)
            x->st[V[j]] = 2;
    if (keep < 0 && nv) {
        int first = V[0];
        for (int j = nv - 1; j >= 0; j--)
            if (x->kind[x->mi[V[j]]] != K_PRE)
                first = V[j];
        x->st[first] = 1;
    }

    /* Strong First Syllable Rule. */
    if (nv && !x->st[V[0]] && (is_long(x->sym[V[0]]) || cons_after(V, nv, 0, nseg) >= 2))
        x->st[V[0]] = 2;

    /* Cursory Rule. */
    int p = -1;
    for (int j = nv - 1; j >= 0; j--)
        if (x->st[V[j]] == 1)
            p = j;
    if (p >= 0 && p + 2 < nv && cons_after(V, nv, p + 1, nseg) == 1) {
        int c = V[p + 1] + 1, m = x->mi[c];
        if (!(m >= tail && (c == 0 || x->mi[c - 1] != m)))
            shorten_destress(x, V[p + 1]);
    }

    /* Vowel Reduction Rule. */
    for (int j = 0; j < nv; j++) {
        int s = x->sym[V[j]];
        if (!x->st[V[j]] && is_short(s))
            x->sym[V[j]] = s == S_EH || s == S_IH ? S_IX : S_AX;
    }
    free(V);
    free(D);
}

/* ---------------------------------------------------------------- word */
int lts_word(const char *word, int *syms, int *stress, int max)
{
    init();
    size_t wl = strlen(word), n = 0;
    char *letters = xmalloc(wl + 1);
    int any_alpha = 0;
    for (size_t i = 0; i < wl; i++) {
        char c = word[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '\'') {
            letters[n++] = c >= 'a' && c <= 'z' ? (char)(c - 32) : c;
            any_alpha |= c != '\'';
        }
    }
    letters[n] = 0;
    if (!any_alpha) {
        free(letters);
        return 0;
    }

    int *pre = xmalloc((n + 1) * sizeof *pre), *suf = xmalloc((n + 1) * sizeof *suf);
    int npre, nsuf;
    size_t r0, rlen;
    affixes(letters, n, pre, &npre, suf, &nsuf, &r0, &rlen);

    /* Cell text: #PRE=...ROOT+SUF...# */
    size_t cap = 2 + n + (size_t)npre + 8 * (size_t)nsuf + 16;
    char *text = xmalloc(cap);
    size_t tl = 0;
    text[tl++] = '#';
    for (int i = 0; i < npre; i++) {
        size_t pl = strlen(LTS_PREFIXES[pre[i]]);
        memcpy(text + tl, LTS_PREFIXES[pre[i]], pl);
        tl += pl;
        text[tl++] = '=';
    }
    size_t rs = tl;
    memcpy(text + tl, letters + r0, rlen);
    tl += rlen;
    size_t re = tl;
    for (int i = 0; i < nsuf; i++) {
        const char *s = LTS_SUFFIXES[suf[i]].text;
        size_t sl = strlen(s);
        if (tl + sl + 2 >= cap) {
            cap = (tl + sl + 2) * 2;
            text = xrealloc(text, cap);
        }
        text[tl++] = '+';
        memcpy(text + tl, s, sl);
        tl += sl;
    }
    text[tl++] = '#';

    LWord w;
    w.n = (int)tl;
    w.ch = xmalloc(tl * sizeof *w.ch);
    w.c = xmalloc(tl * sizeof *w.c);
    w.buf = xmalloc((tl * MAXSEQ + 1) * sizeof *w.buf);
    for (size_t i = 0; i < tl; i++) {
        w.ch[i] = (short)intern(text + i, 1);
        w.c[i].nph = -1;
        if (is_bound(w.ch[i])) {
            w.c[i].nph = 1;
            w.c[i].ph[0] = w.ch[i];
        }
    }

    /* Stage 2, then stage 3: prefixes, root vowels, suffixes. */
    scan(&w, (int)rs, (int)re, r_cons, NLTS_CONS, (int)rs);
    char key[24];
    size_t at = 1;
    for (int i = 0; i < npre; i++) {
        const char *p = LTS_PREFIXES[pre[i]];
        snprintf(key, sizeof key, "%s=", p);
        for (int k = 0; k < NLTS_PREFIX; k++)
            if (!strcmp(r_prefix[k].s1, key) && apply(&w, (int)at, &r_prefix[k]))
                break;
        at += strlen(p) + 1;
    }
    scan(&w, (int)rs, (int)re, r_vowel, NLTS_VOWEL, -1);
    at = re;
    for (int i = 0; i < nsuf; i++) {
        const char *s = LTS_SUFFIXES[suf[i]].text;
        snprintf(key, sizeof key, "+%s", s);
        for (int k = 0; k < NLTS_SUFFIX; k++)
            if (!strcmp(r_suffix[k].s1, key) && apply(&w, (int)at, &r_suffix[k]))
                break;
        at += strlen(s) + 1;
    }
    scan(&w, 0, w.n, r_cons, NLTS_CONS, -1);
    scan(&w, 0, w.n, r_vowel, NLTS_VOWEL, -1);

    /* Morphs and their Klatt segments. */
    Stress x;
    x.nm = npre + 1 + nsuf;
    x.kind = xmalloc((size_t)x.nm * sizeof *x.kind);
    x.end = xmalloc((size_t)x.nm * sizeof *x.end);
    x.text = xmalloc((size_t)x.nm * sizeof *x.text);
    x.sym = xmalloc((tl * MAXSEQ + 1) * sizeof *x.sym);
    x.st = xmalloc((tl * MAXSEQ + 1) * sizeof *x.st);
    x.mi = xmalloc((tl * MAXSEQ + 1) * sizeof *x.mi);
    x.n = 0;
    at = 1;
    int nvowel = 0;
    for (int m = 0; m < x.nm; m++) {
        size_t ml;
        if (m < npre) {
            x.kind[m] = K_PRE;
            x.text[m] = LTS_PREFIXES[pre[m]];
            ml = strlen(x.text[m]);
        } else if (m == npre) {
            x.kind[m] = K_ROOT;
            x.text[m] = "";
            ml = rlen;
        } else {
            x.kind[m] = K_SUF;
            x.text[m] = LTS_SUFFIXES[suf[m - npre - 1]].text;
            ml = strlen(x.text[m]);
        }
        for (size_t j = at; j < at + ml; j++)
            for (int k = 0; k < w.c[j].nph; k++) {
                int seg = tok_seg[w.c[j].ph[k]];
                x.sym[x.n] = seg;
                x.st[x.n] = 0;
                x.mi[x.n] = m;
                nvowel += is_vowel(seg);
                x.n++;
            }
        x.end[m] = x.n;
        at += ml + 1;
    }

    int out = 0;
    if (nvowel) {
        stress_run(&x);
        /* Doubled consonants -> one; AH/AX RR -> ER before a nonvowel. */
        int *s2 = xmalloc((size_t)(x.n + 1) * sizeof *s2), *t2 = xmalloc((size_t)(x.n + 1) * sizeof *t2);
        int m = 0;
        for (int i = 0; i < x.n; i++) {
            if (m && x.sym[i] == s2[m - 1] && !is_vowel(x.sym[i]))
                continue;
            s2[m] = x.sym[i];
            t2[m++] = x.st[i];
        }
        for (int i = 0; i < m && out < max; i++) {
            int nxt = i + 1 < m ? s2[i + 1] : -1;
            if (s2[i] == S_RR && out && (syms[out - 1] == S_AH || syms[out - 1] == S_AX) &&
                !(nxt >= 0 && is_vowel(nxt))) {
                syms[out - 1] = S_ER;
                continue;
            }
            syms[out] = s2[i];
            stress[out++] = t2[i];
        }
        free(s2);
        free(t2);
    }
    free(x.kind);
    free(x.end);
    free(x.text);
    free(x.sym);
    free(x.st);
    free(x.mi);
    free(w.ch);
    free(w.c);
    free(w.buf);
    free(text);
    free(pre);
    free(suf);
    free(letters);
    return out;
}
