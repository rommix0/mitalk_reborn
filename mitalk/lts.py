"""Letter-to-sound rules and lexical stress (chapter 6).

For words not in the lexicon.  The rules are Hunnicutt's (1976b), the set the
book cites; they are transcribed with the procedure in
docs/book/ch06_letter_to_sound.md and generated into tables.LTS_*.

Stage 1 strips suffixes and prefixes, stage 2 converts the consonants of the
root, stage 3 converts prefixes, root vowels and suffixes.  The stress rules
of 6.3 then run cyclically over root + suffixes, followed by the noncyclic
rules.  Returns [(Klatt symbol, stress)] like lexicon.lookup.
"""

from .tables import (LTS_PHONEMES, LTS_PREFIXES, LTS_RULES, LTS_STRESS, LTS_SUFFIXES,
                     LTS_VARS)

VOWEL_LETTERS = "AEIOUY"
# RECONSTRUCTION: what counts as "inflectional" for type E suffixes.
INFLECTIONS = {"S", "ES", "'S", "S'", "ED", "ING", "ER", "EST"}
FINAL, PENULT, RETAIN, SPECIAL = (set(LTS_STRESS[k]) for k in ("final", "penult", "retain",
                                                                 "special"))
IGNORED = set(LTS_STRESS["ignored"]) | {"S", "'S", "S'"}  # RECONSTRUCTION: inflections
LONG = {"EY", "IY", "AY", "OW", "UW", "OY", "AW"}
SHORT = {"AA", "EH", "IH", "AO", "UH", "AH", "AX", "AE", "IX"}
VOWELS = LONG | SHORT | {"EL", "EM", "ER"}  # syllabic consonants count as short vowels
SHORTEN = {"EY": "AE", "IY": "EH", "AY": "IH", "OW": "AA", "UW": "UH"}


def _has_cv(s):
    return any(c in VOWEL_LETTERS for c in s) and any(c.isalpha() and c not in VOWEL_LETTERS
                                                       for c in s)


# ------------------------------------------------------------------ stage 1
def _affixes(word):
    """(prefixes, root, [(suffix, type, code)]) -- 6.2.1."""
    root, sufs = word, []
    while True:
        # A suffix's final e is omitted before a vocalic suffix (dict+ate+or+ship).
        e_omit = bool(sufs) and sufs[0][0][0] in VOWEL_LETTERS
        for text, typ, code in LTS_SUFFIXES:
            spelled = text[:-1] if e_omit and len(text) > 1 and text[-1] == "E" else text
            if root.endswith(text) or root.endswith(spelled):
                rest = root[:-len(text)] if root.endswith(text) else root[:-len(spelled)]
                if typ == "P" and rest.endswith("I"):
                    rest = rest[:-1] + "Y"
                if _has_cv(rest):
                    break
        else:
            break
        if sufs:  # part-of-speech test against the right neighbour
            right, _, rcode = sufs[0]
            if code >> 6 or not (code >> 3) & rcode & 7:
                break
            if typ == "E" and right not in INFLECTIONS and right[0] in VOWEL_LETTERS:
                break
        sufs.insert(0, (text, typ, code))
        root = rest
    prefixes = []
    while True:
        for p in LTS_PREFIXES:
            if root.startswith(p) and _has_cv(root[len(p):]):
                prefixes.append(p)
                root = root[len(p):]
                break
        else:
            return prefixes, root, sufs


# ---------------------------------------------------------- rule matching
def _alts(tok):
    return LTS_VARS[tok] if tok[0] == "$" else ((tok,),)


def _fwd(seq, i, toks):
    if not toks:
        return True
    for alt in _alts(toks[0]):
        if tuple(seq[i:i + len(alt)]) == alt and _fwd(seq, i + len(alt), toks[1:]):
            return True
    return False


def _back(seq, i, toks):
    if not toks:
        return True
    for alt in _alts(toks[-1]):
        n = len(alt)
        if i >= n and tuple(seq[i - n:i]) == alt and _back(seq, i - n, toks[:-1]):
            return True
    return False


class _Word:
    """Letter cells; ph[i] is None until converted (boundaries come converted)."""

    def __init__(self, text):
        self.ch = list(text)
        self.ph = [[c] if c in "#+=" else None for c in text]

    def phones(self, a, b):
        out = []
        for p in self.ph[a:b]:
            if p is None:
                out.append(None)
            else:
                out.extend(p)
        return out

    def apply(self, i, rule):
        s1, s2, lleft, lright, left, right = rule
        n = len(s1)
        for k, c in enumerate(s1):
            j = i + k
            if j >= len(self.ch) or self.ch[j] != c or (c not in "#+=" and self.ph[j] is not None):
                return False
        if left:
            if lleft:
                ok = _back(self.ch, i, left)
            else:
                seq = self.phones(0, i)
                ok = _back(seq, len(seq), left)
            if not ok:
                return False
        if right and not (_fwd(self.ch, i + n, right) if lright else
                          _fwd(self.phones(i + n, len(self.ch)), 0, right)):
            return False
        first = True
        for k, c in enumerate(s1):
            if c not in "#+=":
                self.ph[i + k] = list(s2) if first else []
                first = False
        return True

    def scan(self, lo, hi, rules, qcon_at=None):
        """Left to right over [lo, hi): first matching rule at each letter."""
        i = lo
        while i < hi:
            step = 1
            if self.ph[i] is None:
                for rule in (LTS_RULES["qcon"] if i == qcon_at else []) + rules:
                    if self.apply(i, rule):
                        step = len(rule[0])
                        break
            i += step


def _convert(prefixes, root, sufs):
    """Stages 2 and 3: [(morph kind, morph text, [Klatt symbols])]."""
    text = "#" + "".join(p + "=" for p in prefixes) + root + "".join("+" + s for s, _, _ in sufs)
    w = _Word(text + "#")
    r0 = 1 + sum(len(p) + 1 for p in prefixes)
    r1 = r0 + len(root)
    w.scan(r0, r1, LTS_RULES["cons"], qcon_at=r0)  # RECONSTRUCTION: %QCON root-initial
    i = 1
    for p in prefixes:
        for rule in LTS_RULES["prefix"]:
            if rule[0] == p + "=" and w.apply(i, rule):
                break
        i += len(p) + 1
    w.scan(r0, r1, LTS_RULES["vowel"])
    i = r1
    for s, _, _ in sufs:
        for rule in LTS_RULES["suffix"]:
            if rule[0] == "+" + s and w.apply(i, rule):
                break
        i += len(s) + 1
    # RECONSTRUCTION: anything left unconverted gets the general rules.
    w.scan(0, len(w.ch), LTS_RULES["cons"])
    w.scan(0, len(w.ch), LTS_RULES["vowel"])

    morphs, i = [], 1
    for kind, items in (("pre", prefixes), ("root", [root]), ("suf", [s for s, _, _ in sufs])):
        for m in items:
            syms = [LTS_PHONEMES[t] for p in w.ph[i:i + len(m)] if p for t in p]
            morphs.append((kind, m, syms))
            i += len(m) + 1
    return morphs


# ------------------------------------------------------------------ stress
class _Stress:
    def __init__(self, morphs):
        self.sym, self.st, self.mi = [], [], []
        for k, (_, _, syms) in enumerate(morphs):
            self.sym += syms
            self.st += [0] * len(syms)
            self.mi += [k] * len(syms)
        self.morphs = morphs

    def vowels(self, end):
        return [k for k in range(end) if self.sym[k] in VOWELS]

    def cons_after(self, V, j, end):
        return (V[j + 1] if j + 1 < len(V) else end) - V[j] - 1

    def kind(self, seg):
        return self.morphs[self.mi[seg]][0]

    def text(self, seg):
        return self.morphs[self.mi[seg]][1]

    def place(self, V, j):
        """1-stress to vowel j unless it is in a prefix (6.3: X contains all prefixes)."""
        if 0 <= j < len(V) and self.kind(V[j]) != "pre":
            self.st[V[j]] = 1
            return True
        return False

    def weak(self, V, j, end):
        ca = self.cons_after(V, j, end)
        return (self.sym[V[j]] not in LONG and ca <= 1) or ca == 0

    def msr(self, end):
        V = self.vowels(end)
        n = len(V)

        def fin(j):
            return self.sym[V[j]] not in LONG or self.cons_after(V, j, end) == 0
        for j, ok in ((n - 3, n >= 3 and self.weak(V, n - 2, end) and fin(n - 1)),
                      (n - 2, n >= 2 and fin(n - 1)), (n - 1, n >= 1)):
            if ok and self.place(V, j):
                return

    def ssr(self, end):
        V = self.vowels(end)
        P = [j for j in range(len(V)) if self.st[V[j]] == 1]
        if not P:
            return
        p = P[-1]
        for j, ok in ((p - 3, p >= 3 and self.weak(V, p - 2, end)), (p - 2, p >= 2),
                      (p - 1, p >= 1)):
            if ok and self.place(V, j):
                return

    def asr(self, end):
        V = self.vowels(end)
        P = [j for j in range(len(V)) if self.st[V[j]] == 1]
        if not P or P[-1] != len(V) - 1:
            return
        p = P[-1]
        for j, ok in ((p - 3, p >= 3 and self.cons_after(V, p - 2, end) == 0), (p - 2, p >= 2)):
            if ok and self.place(V, j):
                return

    def cycle(self, end, suf):
        if suf in FINAL or suf in PENULT:
            V = self.vowels(end)
            self.place(V, len(V) - (1 if suf in FINAL else 2))
            if suf in IGNORED or suf in RETAIN:
                return
            self.ssr(end)
            self.asr(end)
            return
        if suf in IGNORED:
            return
        self.msr(end)
        self.ssr(end)
        self.asr(end)

    def shorten_destress(self, seg):
        self.st[seg] = 0
        self.sym[seg] = SHORTEN.get(self.sym[seg], self.sym[seg])

    def run(self):
        n_seg = len(self.sym)
        ends, end = [], 0
        for _, _, syms in self.morphs:
            end += len(syms)
            ends.append(end)
        kinds = [k for k, _, _ in self.morphs]
        root = kinds.index("root")
        self.cycle(ends[root], None)
        for m in range(root + 1, len(self.morphs)):
            self.cycle(ends[m], self.morphs[m][1])

        # Morphs of the word-final run of ignored suffixes.
        tail = len(self.morphs)
        while tail > root + 1 and self.morphs[tail - 1][1] in IGNORED:
            tail -= 1
        V = self.vowels(n_seg)

        # Destressing rule.
        hits = [V[j] for j in range(1, len(V) - 1)
                if self.st[V[j]] and self.cons_after(V, j, n_seg) == 1 and self.st[V[j + 1]]]
        for seg in hits:
            self.shorten_destress(seg)
        if (len(V) >= 2 and self.sym[V[0]] not in LONG and self.st[V[0]]
                and self.cons_after(V, 0, n_seg) == 1 and self.st[V[1]]):
            self.shorten_destress(V[0])

        # Compound Stress Rule.
        dom_end = ends[tail - 1]
        D = self.vowels(dom_end)
        keep = None
        R = [v for v in V if self.st[v] == 1 and self.kind(v) == "suf" and self.text(v) in RETAIN]
        if R:
            keep = R[-1]
        else:
            prim = [j for j in range(len(D)) if self.st[D[j]] == 1
                    and not (self.kind(D[j]) == "suf" and self.text(D[j]) in SPECIAL)]
            nd = len(D)
            if (nd >= 3 and self.sym[D[-1]] == "IY" and not self.st[D[-1]]
                    and D[-1] == dom_end - 1):
                c = [j for j in prim if j <= nd - 3]
                if c:
                    keep = D[c[-1]]
            if keep is None:
                c = [j for j in prim if j <= nd - 2]
                if c:
                    keep = D[c[-1]]
            if keep is None:
                allp = [v for v in D if self.st[v] == 1]
                if allp:  # RECONSTRUCTION: several only in the last syllable -> the last
                    keep = allp[-1]
        for v in V:
            if self.st[v] == 1 and v != keep:
                self.st[v] = 2
        if keep is None:  # RECONSTRUCTION: no primary at all
            first = [v for v in V if self.kind(v) != "pre"] or V
            if first:
                self.st[first[0]] = 1

        # Strong First Syllable Rule.
        if V and not self.st[V[0]] and (self.sym[V[0]] in LONG or
                                         self.cons_after(V, 0, n_seg) >= 2):
            self.st[V[0]] = 2

        # Cursory Rule.
        P = [j for j in range(len(V)) if self.st[V[j]] == 1]
        if P and P[0] + 2 < len(V) and self.cons_after(V, P[0] + 1, n_seg) == 1:
            c = V[P[0] + 1] + 1
            m = self.mi[c]
            if not (m >= tail and (c == 0 or self.mi[c - 1] != m)):
                self.shorten_destress(V[P[0] + 1])

        # Vowel Reduction Rule.
        for v in V:
            if not self.st[v] and self.sym[v] in SHORT:
                self.sym[v] = "IX" if self.sym[v] in ("EH", "IH") else "AX"
        return list(zip(self.sym, self.st))


def _finish(segs):
    """Doubled consonants -> one; AH/AX RR -> ER before a nonvowel."""
    out = []
    for s, st in segs:
        if out and s == out[-1][0] and s not in VOWELS:
            continue
        out.append((s, st))
    res = []
    for i, (s, st) in enumerate(out):
        nxt = out[i + 1][0] if i + 1 < len(out) else None
        if s == "RR" and res and res[-1][0] in ("AH", "AX") and nxt not in VOWELS:
            res[-1] = ("ER", res[-1][1])
            continue
        res.append((s, st))
    return res


def analyze(word):
    """Stage-by-stage view for debugging: affixes and converted morphs."""
    letters = "".join(c for c in word if c.isascii() and (c.isalpha() or c == "'")).upper()
    pre, root, sufs = _affixes(letters)
    return pre, root, sufs, _convert(pre, root, sufs)


def word(text):
    """[(sym, stress)] for an unknown word, or None if it yields no vowel."""
    letters = "".join(c for c in text if c.isascii() and (c.isalpha() or c == "'")).upper()
    if not any(c.isalpha() for c in letters):
        return None
    morphs = _convert(*_affixes(letters))
    if not any(s in VOWELS for _, _, syms in morphs for s in syms):
        return None
    return _finish(_Stress(morphs).run())
