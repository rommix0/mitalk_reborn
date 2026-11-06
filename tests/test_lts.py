"""Letter-to-sound and stress rules (chapter 6) against the book's and the
paper's worked examples."""

from mitalk import lts


def fmt(phones):
    return " ".join({1: "'", 2: '"'}.get(st, "") + s for s, st in phones)


def test_book_figures_6_2_to_6_4():
    # SOUND1 output of Figures 6-2 and 6-4, without syllable marks.
    assert fmt(lts.word("caribou")) == "KK 'AE RR IX BB UW"
    assert fmt(lts.word("multipaginated")) == 'MM "AX LL TT IX PP \'AE JJ IX NN "EY TT IX DD'
    # Figure 6-3 with AH RR -> ER (6.2.4.3).
    assert fmt(lts.word("subversion")) == "SS \"AX BB VV 'ER ZH AX NN"


def test_affix_analysis():
    def parts(w):
        pre, root, sufs, _ = lts.analyze(w)
        return "".join(p + "=" for p in pre) + root + "".join("+" + s for s, _, _ in sufs)
    assert parts("passing") == "PASS+ING"            # S is word-final only
    assert parts("finishing") == "FINISH+ING"        # ISH cannot precede ING
    assert parts("science") == "SCI+ENCE"            # IENCE would leave no vowel
    assert parts("dictatorship") == "DICT+ATE+OR+SHIP"
    assert parts("denominations") == "DE=NOMIN+ATE+ION+S"
    assert parts("subversion") == "SUB=VERS+ION"


def test_stress_examples_6_3():
    assert fmt(lts.word("hurricane")) == "HH 'AH RR IX KK \"EY NN"
    assert fmt(lts.word("difficult")) == "DD 'IH FF IX KK AX LL TT"
    assert fmt(lts.word("oregano")) == "AX RR 'EH GG AX NN OW"
    assert fmt(lts.word("agenda")) == "AX JJ 'EH NN DD AX"
    assert fmt(lts.word("humidify")) == "HH YY \"UW MM 'IH DD IX FF \"AY"  # paper: 2 1 2


def test_no_vowel_falls_back_to_spelling():
    assert lts.word("BBC") is None
