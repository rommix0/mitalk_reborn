# Chapter 6 — Letter-to-sound and lexical stress (implementation notes)

Sources:
- Allen, Hunnicutt & Klatt, *From Text to Speech: The MITalk System* (1987), ch. 6
  (printed pp. 57-69): the three-stage procedure, the rule notation, and the stress rules.
- Hunnicutt, S. (1976b), *Phonological Rules for a Text-to-Speech System*, American
  Journal of Computational Linguistics, Microfiche 57 (`Hunnicutt LTS rules.pdf` in the
  project root, not in git). The book cites this paper for the rule set; its Appendix
  (printed pp. 61-72) is the full rule listing, transcribed below. Its section III
  (pp. 29-49) lists the special stress suffixes that the book only samples.

**Format note.** Prose is paraphrased. The rule listing and variable lists are data and
are recorded exactly as printed, in the paper's own notation, with these spelling
normalizations: the up-arrow is written `^`; the printer also rendered it as `'` or `´`
(e.g. `'G`, `+'IK`, `$'L`), and those are written `^` here. A real apostrophe occurs
only in the suffixes `'S` and `S'`. Level digits are kept for reference; the program
uses the maximal set (all rules). Places where the print is truncated or unreadable
are listed under *Reconstructions*.

---

## 6.2 Letter-to-sound (procedure)

Three stages, as in the book's Figures 6-2 to 6-4 and the paper's Figure 1:

1. **Affixes.** Suffixes are detected right to left, longest match first (the listed
   order of `%SUFFIX` below is that order). Each suffix carries a type letter and an
   octal code. Code digits, right to left: parts of speech that may *precede* it, its own
   parts of speech (1 adjective, 2 verb, 4 noun, summed), and an optional leading `1`
   meaning word-final only. A candidate is skipped (the next, shorter one is tried) if
   removing it would leave no consonant or no vowel in the remainder (paper p. 21:
   `science` is `sci+ence`, not `sc+ience`). The first remaining candidate is tested
   against the suffix already found to its right; if it is word-final only, or its parts
   of speech are not among those its right neighbour may follow, suffix detection stops
   (`passing` = `pass+ing`; `finishing` = `finish+ing`). Type `P` suffixes change a
   preceding `i` back to `y`; type `E` suffixes are "recognized only before inflectional
   and consonantal suffixes"; `F` is a regular suffix. Prefixes are then detected left to
   right, longest first (listed order), under the same consonant-and-vowel condition.
   Prefixes are followed by `=`, suffixes preceded by `+`, the word enclosed in `#`.
2. **Consonants of the root.** Left to right over the root only. At each letter the
   consonant rules are tried in order (`%QCON`, triple, double, single consonants); the
   first rule whose string and contexts match converts it. Vowels are left for stage 3.
3. **Prefixes, then root vowels, then suffixes**, with the `%PREFIX PHO`, digraph/vowel,
   and `/SUFFIX PHO` rules respectively. Already converted segments may serve as context.

Doubled phonemes (`TT`, `SS`, `^J^J`) mark an orthographic double consonant for the
vowel and stress rules and are later reduced to one (paper p. 19). The book adds that
`AH RR` is later changed to `ER` (6.2.4.3).

### Rule notation (paper pp. 61-63)

A rule `S1 > S2 / S3 <- S4` turns the letter string `S1` into the phoneme string `S2`
when preceded by `S3` and followed by `S4`. The context marker (`/`, here column *ctx*)
says what the contexts are written in:

| ctx | left context | right context |
|-----|--------------|---------------|
| `]` | letters  | letters  |
| `[` | phonemes | letters  |
| `)` | letters  | phonemes |
| `(` | phonemes | phonemes |

A variable is `$` + name in a right context and name + `$` in a left context.

### Phoneme table (paper p. 64) and the MITalk symbols used here

The paper's phoneme symbols with IPA, and the Klatt symbol (book Table 8-1 / App. B)
used for them in this program. `^M`, syllabic m, occurs in the rules (`SM > Z^M`) but not
in the printed table.

| paper | IPA | Klatt |
|-------|-----|-------|
| E | i | IY |
| ^I | ɪ | IH |
| A | eɪ | EY |
| ^E | ɛ | EH |
| "A | æ | AE |
| ^A | a | AA |
| ^O | ɔ | AO |
| O | o | OW |
| ^U | ʊ | UH |
| U | u | UW |
| ^Y | ʌ | AH |
| I | aɪ | AY |
| "O | ɔɪ | OY |
| "U | aʊ | AW |
| "I | ɨ | IX |
| Y | ə | AX |
| ^L | l̩ | EL |
| ^R | r̩ | ER |
| ^M | m̩ | EM |
| R | r | RR |
| L | l | LL |
| J | j | YY |
| H | h | HH |
| P | p | PP |
| B | b | BB |
| M | m | MM |
| T | t | TT |
| D | d | DD |
| N | n | NN |
| K | k | KK |
| G | g | GG |
| ^G | ŋ | NG |
| F | f | FF |
| V | v | VV |
| ^T | θ | TH |
| ^D | ð | DH |
| S | s | SS |
| Z | z | ZZ |
| ^S | ʃ | SH |
| ^Z | ʒ | ZH |
| ^C | tʃ | CH |
| ^J | dʒ | JJ |
| W | w | WW |
| ^W | ʍ | WH |

The table's `YR` (ɝ / syllabic r) and `YL` are sequences `Y R`, `Y L` in the rules.

---

## Variables (paper p. 65)

Boundary variables (both kinds of context): `$B` = `#` or `+`; `$D` = `#` or `=`.

### Letter variables

| var | values |
|-----|--------|
| $B | # + |
| $D | # = |
| $W | A E I O U Y +A +E +I +O +U +Y LE# RE# |
| $F | I E Y +I +E +Y |
| $^F | A O U +A +O +U |
| $L | B C D F G J K L M N P R S T V Z X +C +D +F +H +L +M +N +P +R +S +T +W +'S |
| $X | +IENT +IOUS +ION +IAL +IAN +IENCE +EON IA# |
| $^A | P T K F S C SH CH H +T +S |
| $^B | A E I O U Y W H B G L M N R V Z |
| $^I | +ED +ING +ER +EST +ES E# E+ |
| $^E | N L LL |
| $^K | +ES +ED |
| $S | A E I O U Y R P K C |
| $V | N S |
| $T | L S |
| $R | A E I O U Y R |
| $^L | +IC +ITY +IFY +IENT +IOUS +ION +IAL +IAN +IENCE |
| $^M | +IVE +AL +OUS +AGE +LY |
| $^N | +IBLE +IBLY +IBILITY +IFIC +IC +ACE +ICE +URE +UTE +ULE +ITY +IFY +ATIVE +ATORY +ITION +IFICATIVE +IFICATION +OON +ARCHY +ULAR +UAL +UOUS |
| $^P | +ATORY +ITION +IFICATIVE +IFICATION +OON +ARCHY +ULAR +UAL +UOUS |
| $^O | +SIS +TY |
| $E | TH ST |
| $H | L R |

(The print says "$^P IS PART OF $^N"; `$^N` above includes the `$^P` values.)

### Phoneme variables

| var | values |
|-----|--------|
| $C | P T K B D G F S V Z M N L R W J H ^T ^D ^S ^Z ^C ^J ^G |
| $G | P B F M |
| $J | P T K F ^T S ^S ^C H |
| $K | A E I O U Y W "A ^A ^I ^O "O ^U "U ^Y "I H B G ^J L M N ^G R ^D V Z ^Z ^L ^M D ^R |
| $^H | K G |
| $M | D T |
| $N | S Z ^S ^C ^Z ^J |
| $Q | A ^A "A E ^E I ^I O ^O "O U ^U "U Y ^Y "I +A +^A +"A +E +^E +I +^I +O +^O +"O +U +^U +"U +Y +^Y +"I |
| $Z | # = B P M F V K G H T D N |
| $I | ^J ^C ^S ^Z J |
| $A | ^D ^Z V |

---

## Rules (paper pp. 65-71)

Columns: level, S1, S2 (empty = silent), ctx, left context, right context.

### %QCON

| lv | S1 | S2 | ctx | left | right |
|----|----|----|-----|------|-------|
| 4 | CHEM | K^EM | ] | | |
| 6 | PSYCH | SIK | ] | | |
| 3 | TECH | T^EK | ] | | |
| 6 | ARCH | ^ARK | ] | | |

### /TRIPLE CONSONANTS

| lv | S1 | S2 | ctx | left | right |
|----|----|----|-----|------|-------|
| 2 | CCH | K | ] | | |
| 5 | CHR | KR | ] | | |
| 6 | CHL | KL | ] | | |
| 2 | CHN | KN | ] | | |
| | NCH | N^C | ] | | $B |
| 6 | NCH | ^GK | ] | | |
| 2 | NGU | ^G | ] | | E$B |
| 5 | NQU | ^GKW | ] | | |
| 5 | SCH | SK | ] | | |
| 2 | THM | ^D^M | ] | | +$L |
| 2 | THM | ^D^M | ] | | # |
| | TCH | ^C | ] | | |

### /DOUBLE CONSONANTS

| lv | S1 | S2 | ctx | left | right |
|----|----|----|-----|------|-------|
| | SH | ^S | ] | | |
| | TH | ^D | ] | | $^I |
| | TH | ^T | ] | | |
| 4 | BT | TT | ] | | # |
| 4 | BT | TT | ] | | $^I |
| 6 | CC | KS | ] | | $F |
| | CC | KK | ] | | |
| | CK | KK | ] | | |
| | CH | ^C | ] | | |
| | DG | ^J^J | ] | | |
| 5 | DJ | ^J^J | ] | | |
| 4 | GG | GG | ] | | $B |
| 4 | GG | ^J^J | ] | | $F |
| 3 | GH | G | ] | D$ | |
| | GH | | ] | | |
| 4 | GN | N | ] | D$ | |
| 3 | GN | N | ] | | # |
| 4 | GN | N | ] | | +$L |
| 4 | GN | N | ] | | $^I |
| 2 | GM | M | ] | | $B |
| 5 | GU | G | ] | | $^I |
| 2 | GU | GW | ] | N | $W |
| | GU | GJU | ] | | $B |
| 2 | GU | GW | ] | W$ | $W |
| | KN | N | ] | D$ | |
| 4 | LK | KK | ] | | # |
| 4 | LK | KK | ] | | $^I |
| 4 | LK | KK | ] | | +$L |
| 4 | LM | M | ] | A | $B |
| 4 | MB | MM | ] | | # |
| 4 | MB | MM | ] | | $^I |
| 4 | MB | MM | ] | | +$L |
| 4 | MN | MM | ] | | # |
| 4 | MN | MM | ] | | $^I |
| 4 | MN | MM | ] | | +$L |
| | NK | ^GK | ] | | |
| 2 | NC | N^C | ] | | $X |
| | NC | NS | ] | | $F |
| | NC | ^GK | ] | | |
| | NG | ^G | ] | | # |
| 7 | NG | ^G | ] | | +$L |
| 4 | NG | N^J | ] | | +ES# |
| | NG | N^J | ] | | E# |
| 7 | NG | ^G | ] | | $^I |
| | NG | ^GG | ] | | |
| 3 | NX | ^GKS | ] | | |
| | PH | F | ] | | |
| | QU | K | ] | | $^I |
| 3 | QU | K | ] | | ET$B |
| | QU | KW | ] | | |
| 2 | RH | R | ] | | |
| 3 | ST | S | ] | | LE$B |
| 4 | ST | S | ] | W$ | +EN |
| 2 | SC | ^S | ] | S$ | $X |
| 6 | SC | ^C | ] | V$ | $X |
| | SC | SS | ] | | $F |
| 2 | SC | SS | ] | | LE$B |
| | SC | SK | ] | | |
| 2 | SM | Z^M | ] | | +$L |
| 2 | SM | Z^M | ] | | # |
| | SS | ^S | ] | | $X |
| 3 | SS | ^S | ] | | +URE |
| 2 | TZ | TS | ] | | |
| | WH | HW | ] | D$ | |
| | WR | R | ] | D$ | |

### /SINGLE CONSONANTS

| lv | S1 | S2 | ctx | left | right |
|----|----|----|-----|------|-------|
| | B | B | ] | | |
| 6 | C | ^S | ] | S$ | $X |
| 2 | C | ^C | ] | V$ | $X |
| 3 | C | ^S | ] | S$ | +EOUS |
| 3 | C | ^C | ] | V$ | +EOUS |
| | C | S | ] | | $F |
| | C | K | ] | | |
| | D | D | ] | | |
| | F | F | ] | | |
| | G | ^J | ] | | $F |
| | G | G | ] | | |
| | H | | ] | | $B |
| 3 | H | | ] | W$ | $L |
| | H | H | ] | | |
| | J | ^J | ] | | |
| | K | K | ] | | |
| | L | L | ] | H$ | |
| | L | ^L | ] | L$ | E# |
| | L | ^L | ] | L$ | $^K |
| | L | L | ] | | |
| | M | M | ] | | |
| | N | N | ] | | |
| | P | P | ] | D$ | $H |
| | P | | ] | D$ | $L |
| | P | P | ] | | |
| | Q | K | ] | | |
| | R | R | ] | R | |
| | R | ^YR | ] | L$ | E# |
| | R | ^YR | ] | L$ | $^K$B |
| | R | R | ] | | |
| 2 | S | ^S | ] | T$ | $X |
| 3 | S | ^S | ] | T$ | U+ |
| 2 | S | ^S | ] | T$ | +U |
| 5 | S | ^C | ] | N | $X |
| | S | ^C | ] | N | U+ |
| 3 | S | ^C | ] | N | +U |
| 5 | S | ^Z | ] | R$ | $X |
| | S | ^Z | ] | R$ | U+ |
| 2 | S | ^Z | ] | R$ | +U |
| | S | S | ] | D$ | |
| | S | S | ] | W$ | $^A |
| | S | Z | ] | W$ | $L |
| | S | Z | ] | W$ | E$B |
| 1 | S | Z | ] | M | $^B |
| | S | Z | ] | W$ | +$W |
| | S | S | ] | | |
| | T | ^S | ] | S$ | $X |
| 2 | T | ^C | ] | V$ | $X |
| | T | T | ] | | |
| | V | V | ] | | |
| | W | W | ] | D$ | |
| | W | W | [ | C$ | |
| 2 | X | Z | ] | D$ | |
| | X | KS | ] | | |
| | Y | J | ] | D$ | |
| | Z | Z | ] | | |

### %PREFIX PHO

| lv | S1 | S2 | ctx | left | right |
|----|----|----|-----|------|-------|
| 5 | ANTI= | "ANTI= | ( | | |
| | BE= | B^I= | ( | | |
| | BI= | BI= | ( | | |
| 5 | CIRCUM= | SYRKYM= | ( | | |
| | COM= | K^AM= | ( | | |
| | CON= | K^AN= | ( | | |
| | CO= | K^A= | ] | | $L$L |
| | CO= | KO= | ( | | |
| | DE= | DE= | ] | | $W |
| | DE= | D^I= | ( | | |
| | DIS= | D^IS= | ( | | |
| | EM= | ^IM= | ( | | |
| | EN= | ^IN= | ( | | |
| | EXTRA= | ^EKSTRY= | ( | | |
| | EX= | ^IGZ= | ] | | $W |
| | EX= | ^IKS= | ( | | |
| 4 | HYPER= | HIPYR= | ( | | |
| | IM= | ^IM= | ( | | |
| | INTER= | ^INTYR= | ( | | |
| 4 | INTRA= | ^INTRY= | ( | | |
| | IN= | ^IN= | ( | | |
| 6 | MAL= | M"AL= | ( | | |
| 1 | MAXI= | M"AKS^I= | ( | | |
| 5 | MICRO= | MIKRO= | ( | | |
| 1 | MINI= | M^INE= | ( | | |
| | MIS= | M^IS= | ( | | |
| 2 | MULTI= | MYLT^I= | ( | | |
| 1 | NEO= | NEO= | ( | | |
| | NON= | N^AN= | ( | | |
| | PER= | PYR= | ( | | |
| | PRE= | PRE= | ( | | |
| | PRO= | PRO= | ( | | |
| 2 | PSEUDO= | SUDO= | ( | | |
| 5 | PSYCHO= | SIKO= | ( | | |
| | RE= | RE= | ] | | $L |
| | RE= | R^I= | ( | | |
| 3 | SELF= | S^ELF= | ( | | |
| 2 | SEMI= | S^EME= | ( | | |
| 4 | SUB= | SYB= | ( | | |
| 3 | SUPER= | SUPYR= | ( | | |
| | TRANS= | TR"ANS= | ( | | $J |
| 2 | TRANS= | TR"ANS= | ] | | $W |
| | TRANS= | TR"ANZ= | ( | | |
| 4 | ULTRA= | YLTRY= | ( | | |
| | UNDER= | YNDYR= | ( | | |
| 4 | UNI= | JUN^I= | ( | | |
| | UN= | YN= | ( | | |

### /SUFFIX PHO

| lv | S1 | S2 | ctx | left | right |
|----|----|----|-----|------|-------|
| | +ABILITY | +YB^IL^ITE | ( | | |
| | +ABLE | +YBYL | ( | | |
| 5 | +ABLY | +YBLE | ( | | |
| 2 | +ACE | +A^S | ] | | $X |
| | +ACE | +^YS | ( | | |
| 2 | +AGE | +A^J | ] | | $^M |
| | +AGE | +^I^J | ( | | |
| | +AL | +AL | ] | | $X |
| | +AL | +"AL | ( | | |
| | +ANCE | +"ANS | ( | | |
| | +ANT | +"AN^C | ] | | $X |
| | +ANT | +"ANT | ( | | |
| 4 | +AN | +AN | ] | | $X |
| | +AN | +"AN | ( | | |
| 3 | +ARCHY | +^ARKE | ( | | |
| 4 | +ARIAN | +^EREYN | ( | | |
| 4 | +ARY | +^ER^I | ] | | +LY |
| | +ARY | +^ERE | ( | | |
| | +AR | +"AR | ( | | |
| | +ATE | +YT | ] | | $^M |
| | +ATE | +A^S | ] | | $X |
| 7 | +ATE | +"AT | ] | | $^L |
| | +ATE | +AT | ( | | |
| 5 | +ATIVE | +AT^IV | ( | | |
| 4 | +ATORY | +YT^ORE | ( | | |
| 5 | +ATRY | +"ATRE | ( | | |
| 3 | +CRACY | +KR^ASE | ( | | |
| 1 | +DOM | +D^AM | ( | | |
| 5 | +EAL | +E"AL | ( | | |
| | +ED | +^ID | ] | | +$L |
| | +ED | +^ID | ( | M$ | |
| | +ED | +D | ( | K$ | |
| | +ED | +T | ( | | |
| 4 | +EER | +^IR | ( | | |
| 6 | +EE | +EE | ( | | |
| 7 | +ENCE | +^ENS | ( | | |
| | +ENT | +^EN^C | ] | | $X |
| | +ENT | +^ENT | ( | | |
| | +EN | +^EN | ( | | |
| 5 | +EON | +YN | ( | I$ | |
| 5 | +EON | +E^AN | ( | | |
| 5 | +EOUS | +YS | ] | C | |
| 5 | +EOUS | +EYS | ( | | |
| 5 | +ERY | +^ERE | ( | | |
| | +ER | ^ER | ] | | +AT |
| | +ER | +YR | ( | | |
| 2 | +ESCE | +^ES | ( | | |
| | +EST | +^EST | ( | | |
| 2 | +ESQUE | +^ESK | ( | | |
| | +ES | +^IZ | ( | N$ | |
| | +ES | +Z | ( | K$ | |
| | +ES | +S | ( | | |
| 3 | +ETTE | +^ET | ( | | |
| 1 | +ETH | +^E^T | ( | | |
| | +EY | +E | ( | | |
| 1 | +FOLD | +FOLD | ( | | |
| 5 | +FUL | +FYL | ( | | |
| 6 | +HOOD | +H^UD | ( | | |
| 2 | +IAL | +EAL | ] | | $X |
| 3 | +IAL | +E"AL | ] | | $^L |
| | +IAL | +YL | ( | I$ | |
| | +IAL | +E"AL | ( | | |
| 2 | +IAN | +EAN | ] | | $X |
| 2 | +IAN | +E"AN | ] | | $^L |
| 3 | +IAN | +YN | ( | I$ | |
| | +IAN | +E"AN | ( | | |
| | +IBILITY | +^IB^IL^ITE | ( | | |
| | +IBLE | +^IBYL | ( | | |
| 5 | +IBLY | +^IBLE | ( | | |
| 4 | +ICE | +"IS | ( | | # |
| 5 | +IC | +^I^S | ] | | $X |
| 5 | +IC | +^IS | ] | | $F |
| | +IC | +^IK | ( | | |
| 2 | +IENCE | +YNS | ( | I$ | |
| | +IENCE | +E^ENS | ( | | |
| 3 | +IENT | +E^EN^C | ] | | $X |
| 2 | +IENT | +E^ENT | ] | | $^L |
| 2 | +IENT | +YNT | ( | I$ | |
| | +IENT | +E^ENT | ( | | |
| 3 | +IETY | +I^ETE | ( | | |
| | +IFICATION | +^IF^IKA^SYN | ( | | |
| 2 | +IFICATIVE | +^IF^IKAT^IV | ( | | |
| | +IFIC | +^IF^IS | ] | | $F |
| | +IFIC | +^IF^IK | ( | | |
| 5 | +IFY | +^IFI | ( | | |
| 5 | +ILE | +^IL | ( | | |
| 1 | +IMONY | +^IMONE | ( | | |
| | +ING | +^I^G | ( | | |
| 2 | +ION | +EON | ] | | $X |
| 2 | +ION | +E^AN | ] | | $^L |
| | +ION | +YN | ( | I$ | |
| | +ION | +E^AN | ( | | |
| 7 | +IOUS | +YS | ( | I$ | |
| 7 | +IOUS | +EYS | ( | | |
| | +ISH | +^I^S | ( | | |
| 2 | +ISM | +^IZYM | ] | | +$L |
| | +ISM | +^IZYM | ( | | # |
| | +ISM | +^IZM | ( | | |
| | +IST | +^IST | ( | | |
| 5 | +IS | +"IS | ( | | |
| | +ITION | +^I^SYN | ( | | |
| 2 | +ITIS | +ITYS | ( | | |
| | +ITY | +^ITE | ( | | |
| | +IVE | +^IV | ( | | |
| | +IZE | +IZ | ( | | |
| 4 | +LESS | +L^ES | ( | | |
| 4 | +LET | +L^ET | ( | | |
| 3 | +LIKE | +LIK | ( | | |
| | +LOG | +L^A^J | ] | | $F |
| | +LOG | +L^AG | ( | | |
| | +LY | +LE | ( | | |
| | +MENT | +M^ENT | ( | | |
| 2 | +METER | +M^ETYR | ( | | |
| 2 | +METRY | +M^ETRE | ( | | |
| 1 | +MOST | +MOST | ( | | |
| | +NESS | +N^ES | ( | | |
| 4 | +OGIZE | +^O^JIZ | ( | | |
| | +OID | +"OD | ( | | |
| 3 | +OLIZE | +^OLIZ | ( | | |
| 4 | +OMETER | +^AM^ETYR | ( | | |
| 2 | +OMETRY | +^AM^ETRE | ( | | |
| 2 | +OMIZE | +^OMIZ | ( | | |
| 5 | +OON | +UN | ( | | |
| 2 | +OPHIZE | +^OFIZ | ( | | |
| 1 | +OQUIZE | +^OKWIZ | ( | | |
| 1 | +OQUY | +^OKWE | ( | | |
| 2 | +ORY | +^OR^I | ] | | +LY |
| | +ORY | +^ORE | ( | | |
| | +OR | +^OR | ( | | |
| | +OSIS | +OSYS | ( | | |
| | +OUS | +YS | ( | | |
| 5 | +PHILE | +FIL | ( | | |
| 1 | +PLASTY | +PL"ASTE | ( | | |
| 2 | +RY | +R^I | ] | | +LY |
| | +RY | +RE | ( | | |
| | +S' | +^IZ | ( | N$ | |
| | +S' | +S | ( | J$ | |
| | +S' | +Z | ( | | |
| 3 | +SELF | +S^ELF | ( | | |
| | +SHIP | +^S^IP | ( | | |
| 6 | +SIS | +S^IS | ( | | |
| 3 | +SOME | +SYM | ( | | |
| | +S | | ] | S | |
| | +S | +S | ( | J$ | |
| | +S | +Z | ( | | |
| | +TY | +TE | ( | | |
| 5 | +UAL | +J^UWYL | ( | | |
| 3 | +ULAR | +J^ULYR | ( | | |
| | +ULE | +JUL | [ | Z$ | # |
| | +ULE | +UL | ( | | # |
| 5 | +ULE | +JUL | [ | Z$ | $^I |
| 5 | +ULE | +UL | ( | | $^I |
| | +ULE | +J^UL | [ | Z$ | |
| | +ULE | +^UL | ( | | |
| 3 | +UOUS | +J^UWYS | ( | | |
| | +URE | +J^UR | ( | | |
| 5 | +US | +^YS | ( | | |
| 5 | +UTE | +JU^S | [ | Z$ | $X |
| 5 | +UTE | +JUT | [ | Z$ | |
| 5 | +UTE | +U^S | ] | | $X |
| 5 | +UTE | +UT | ( | | |
| 2 | +WISE | +WIZ | ( | | |
| 3 | +WORTHY | +WYR^DE | ( | | |
| | +Y | +^I | ] | | +LY |
| | +Y | +E | ( | | |
| | +'S | +^IZ | ( | N$ | |
| | +'S | +S | ( | J$ | |
| | +'S | +Z | ( | | |

### /DIGRAPH RULES, /DIGRAPH RULES. DOUBLE VOWELS, /VOWEL RULES

One rule list, in printed order (A-, E-, I-, O-, U- digraphs, double vowels, single
vowels).

| lv | S1 | S2 | ctx | left | right |
|----|----|----|-----|------|-------|
| 4 | AE | ^E | ( | D$ | |
| 4 | AE | E | ( | | |
| | AI | "AY | ] | | R |
| | AI | A | ( | | |
| | AU | ^O | ( | | |
| | AY | A | ( | | |
| | AW | ^O | ( | | |
| 4 | EA | E | ( | D$C$C$ | # |
| 5 | EA | E | ( | D$C$ | # |
| 5 | EA | EY | ( | | # |
| | EA | ^Y | ( | | R$C |
| 6 | EA | E | ( | | R |
| 4 | EA | ^E | ( | | L$C |
| 2 | EA | E | ( | | $A+$Q |
| 2 | EA | ^E | ( | | $A$Q |
| | EA | E | ( | | |
| 2 | EI | I | ] | D$S | |
| 6 | EI | A | ] | | G |
| 4 | EI | A | ] | V | |
| | EI | E | ( | | |
| 1 | EU | J^U | [ | D$C$Z$ | R |
| 3 | EU | J^U | [ | D$Z$ | R |
| 1 | EU | ^U | [ | D$C$C$ | R |
| 2 | EU | ^U | [ | D$C$ | R |
| 4 | EU | Y | ] | | R$B |
| 2 | EU | JU | ( | D$C$Z$ | |
| 4 | EU | JU | ( | D$Z$ | |
| | EU | JU | ( | D$ | |
| 2 | EU | U | ( | D$C$C$ | |
| 2 | EU | U | ( | D$C$ | |
| 1 | EU | JU | [ | Z$ | $L$^L |
| 1 | EU | U | ] | | $L$^L |
| 1 | EU | EY | ] | | $L$B |
| | EU | JU | ( | Z$ | |
| | EU | U | ( | | |
| | EW | JU | ( | Z$ | |
| | EW | U | ( | | |
| | EY | A | ( | | |
| 2 | IA | I"A | ( | D$C$C$ | |
| | IA | I"A | ( | D$C$ | |
| 1 | IA | IY | ] | | H$B |
| 2 | IA | JY | ] | W$^E$ | $B |
| 3 | IA | EY | ( | | $B |
| 3 | IEU | JU | ( | | |
| 7 | IE | I | ( | | # |
| 2 | IE | I | ( | | +$C |
| | IE | E | ( | | |
| 4 | IU | EY | ( | | $C$B |
| 4 | OA | OY | ( | | # |
| | OA | O | ( | | |
| | OE | O | ( | | # |
| 2 | OE | ^Y | ] | | R |
| | OE | O^E | ( | | |
| | OI | "O | ( | | |
| 6 | OU | U | ( | | $B |
| 4 | OU | ^O | ] | | GHT |
| 5 | OU | U | ] | | P |
| | OU | O | ( | | L$C |
| 2 | OU | "U | ( | D$C$C$ | R$B |
| | OU | "U | ( | D$C$ | R$B |
| 3 | OU | O | ( | C$ | R$C$B |
| 2 | OU | O | ] | L$ | R$LE$B |
| | OU | Y | ] | | R |
| | OU | "U | ( | | |
| 3 | OY | "O | ( | | |
| | OW | O | ( | | |
| 1 | UA | ^A | ] | | $L+IC |
| 1 | UA | WA | ] | S | |
| | UE | U | ( | | $B |
| 7 | UE | JU^E | ( | Z$ | |
| 3 | UE | U^E | ( | | |
| 1 | UI | ^I | ( | K | T |
| | UI | U | ( | | |
| 1 | AA | ^A | ( | | |
| 2 | EE | ^I | ] | | R |
| | EE | E | ( | | |
| 1 | II | E | ( | | |
| 4 | OO | ^U | ] | | R |
| 7 | OO | U | ( | SC$ | |
| | OO | ^U | ( | | |
| | OO | U | ( | | |
| 1 | UU | JUY | ( | Z$ | |
| 1 | UU | UY | ( | | |
| | A | ^A | ] | | # |
| 4 | A | ^A | ] | | LM# |
| 4 | A | ^O | ] | | LK# |
| | A | ^O | ] | | LL$^I |
| | A | "A | ] | | X |
| | A | ^O | ( | W | R$C |
| | A | "A | ] | | R$W |
| | A | ^A | ] | | RR$^I |
| | A | "A | ] | | RR |
| | A | ^A | ] | | R |
| | A | A | ] | | $EE$B |
| 6 | A | A | ] | | $LI$W |
| 6 | A | A | ] | | $L+I$W |
| 6 | A | A | ] | | $LE$W |
| 6 | A | A | ] | | $L+E$W |
| | A | A | ] | | $L$^I |
| 5 | A | "A | ( | W | $^H |
| 5 | A | "A | [ | D$C$C$ | $L$^N |
| 2 | A | "A | [ | D$C$ | $L$^N |
| 2 | A | "A | [ | D$ | $L$^N |
| | A | A | [ | D$C$C$ | $L+$W |
| | A | A | [ | D$C$ | $L+$W |
| | A | A | [ | D$ | $L+$W |
| 4 | A | A | [ | D$C$ | $L$HE$B |
| 2 | A | A | [ | D$C$ | $L$H$^I |
| | A | A | ] | | $W |
| | A | ^A | ( | W | |
| | A | "A | ( | | |
| 5 | E | E | ( | D$C$C$ | $B |
| | E | E | ( | D$C$ | $B |
| | E | | ( | | # |
| 5 | E | | [ | ^H$ | +$^F |
| 6 | E | ^E | ] | | $^O |
| | E | | ] | | +$L |
| | E | ^E | ] | | X |
| | E | ^E | ( | | L$C |
| | E | ^E | ] | | RR |
| | E | ^Y | ( | | R$C |
| | E | ^I | ] | | RE$B |
| 5 | E | E | ] | | $LI$W |
| 5 | E | E | ] | | $L+I$W |
| 5 | E | E | ] | | $LE$W |
| 5 | E | E | ] | | $L+E$W |
| | E | E | ] | | $L$^I |
| 2 | E | ^E | [ | D$C$C$ | $L$^N |
| 2 | E | ^E | [ | D$C$ | $L$^N |
| 3 | E | ^E | [ | D$ | $L$^N |
| | E | E | [ | D$C$C$ | $L+$W |
| | E | E | [ | D$C$ | $L+$W |
| | E | E | [ | D$ | $L+$W |
| | E | E | ] | | $W |
| | E | ^E | ( | | |
| | I | E | ( | | # |
| | I | ^I | ] | | X |
| | I | ^Y | ( | | R$C |
| 2 | I | I | ] | | $EE$B |
| 5 | I | ^I | ] | | $L+I$W |
| 5 | I | ^I | ] | | $L+E$W |
| | I | I | ] | | $L$^I |
| 3 | I | ^I | [ | D$C$C$ | $L$^N |
| 4 | I | ^I | [ | D$C$ | $L$^N |
| | I | I | ] | | GH |
| 3 | I | I | ] | | ND$B |
| | I | I | [ | D$C$C$ | $L+$W |
| | I | I | [ | D$C$ | $L+$W |
| | I | I | [ | D$ | $L+$W |
| | I | ^I | ] | | LL |
| 5 | I | I | [ | D$C$ | $L$HE$B |
| 2 | I | I | [ | D$C$ | $L$H$^I |
| | I | I | [ | D$C$C$ | $W |
| | I | I | [ | D$C$ | $W |
| 6 | I | I | [ | D$ | $W |
| | I | E | ] | | $W |
| | I | ^I | ( | | |
| | Y | I | ( | | # |
| | Y | ^I | ] | | X |
| 4 | Y | ^I | ( | | L$C |
| 2 | Y | ^Y | ( | | R$C |
| 3 | Y | I | ] | | $L$^I |
| 2 | Y | I | [ | D$C$C$ | $L+$W |
| 3 | Y | I | [ | D$C$ | $L+$W |
| 2 | Y | I | [ | D$ | $L+$W |
| 2 | Y | I | [ | D$C$ | $L$HE$B |
| 4 | Y | I | [ | D$C$ | $L$H$^I |
| 6 | Y | I | ] | | $W |
| | Y | ^I | ( | | |
| | O | O | ( | | $B |
| | O | ^A | ] | | X |
| | O | ^O | ] | | LL# |
| | O | ^A | ] | | LL |
| | O | O | ( | | L$C |
| | O | ^Y | ( | W | R$C |
| | O | ^O | ] | | R |
| 3 | O | O | ] | | $LI$W |
| | O | O | ] | | $L+I$W |
| | O | O | ] | | $LE$W |
| | O | O | ] | | $L+E$W |
| | O | O | ] | | $L$^I |
| 3 | O | ^A | [ | D$C$C$ | $L$^N |
| 6 | O | ^A | [ | D$C$ | $L$^N |
| | O | O | [ | D$C$C$ | $L+$W |
| | O | O | [ | D$C$ | $L+$W |
| | O | O | [ | D$ | $L+$W |
| 2 | O | O | ] | | $EE$B |
| | O | O | [ | D$C$ | $L$W# |
| 2 | O | O | [ | D$C$ | $L$HE$B |
| 3 | O | O | [ | D$C$ | $L$H$^I |
| | O | ^O | ( | | ^G |
| 2 | O | O | ] | | $W |
| | O | ^A | ( | | |
| | U | U | ( | | # |
| 4 | U | ^Y | ] | | X |
| | U | J^U | [ | Z$ | R$W |
| | U | ^U | [ | | R$W |
| | U | JU | [ | Z$ | $L$W |
| | U | U | [ | | $L$W |
| 2 | U | JUW | [ | Z$ | $W |
| 2 | U | UW | [ | | $W |
| | U | ^U | [ | G$ | L$L |
| | U | ^Y | ( | | |
| | W | W | ( | | |

### %PREFIX

In printed (matching) order: `ANTI BE BI CIRCUM COM CON CO DE DIS EM EN EXTRA EX HYPER IM
INTER INTRA IN MAL MAXI MICRO MINI MIS MULTI NEO NON PER PRE PRO PSEUDO PSYCHO RE SELF
SEMI SUB SUPER TRANS ULTRA UNDER UNI UN`

### %SUFFIX

In printed (matching) order. Type, octal code, suffix.

| type | code | suffix |
|------|------|--------|
| F | 117 | S' |
| F | 10 | IFIC |
| F | 14 | IC |
| F | 54 | OID |
| E | 36 | ED |
| F | 50 | FOLD |
| P | 41 | HOOD |
| F | 60 | ACE |
| F | 160 | ICE |
| F | 41 | ANCE |
| F | 45 | IENCE |
| F | 41 | ENCE |
| F | 20 | ESCE |
| F | 41 | EE |
| F | 60 | AGE |
| F | 114 | LIKE |
| F | 13 | ABLE |
| F | 13 | IBLE |
| F | 40 | PHILE |
| F | 160 | ILE |
| F | 41 | ULE |
| P | 10 | SOME |
| F | 67 | URE |
| F | 100 | WISE |
| F | 77 | ATE |
| F | 45 | ETTE |
| F | 70 | UTE |
| F | 14 | ESQUE |
| F | 10 | IFICATIVE |
| F | 57 | ATIVE |
| F | 52 | IVE |
| F | 20 | OGIZE |
| F | 20 | OPHIZE |
| F | 20 | OLIZE |
| F | 20 | OMIZE |
| F | 20 | OQUIZE |
| F | 25 | IZE |
| F | 100 | SELF |
| F | 66 | ING |
| F | 40 | LOG |
| F | 15 | ISH |
| F | 50 | ETH |
| F | 10 | EAL |
| F | 55 | IAL |
| F | 10 | UAL |
| F | 55 | AL |
| F | 44 | FUL |
| F | 40 | DOM |
| F | 45 | ISM |
| F | 44 | ARIAN |
| F | 55 | IAN |
| F | 50 | AN |
| E | 30 | EN |
| F | 70 | EON |
| F | 47 | IFICATION |
| F | 44 | ITION |
| F | 75 | ION |
| F | 40 | OON |
| F | 44 | SHIP |
| F | 50 | ULAR |
| F | 50 | AR |
| F | 64 | EER |
| F | 40 | OMETER |
| F | 40 | METER |
| E | 53 | ER |
| E | 42 | OR |
| F | 134 | 'S |
| F | 166 | ES |
| F | 141 | OSIS |
| F | 140 | SIS |
| F | 141 | ITIS |
| F | 140 | IS |
| F | 14 | LESS |
| P | 41 | NESS |
| F | 10 | EOUS |
| F | 15 | IOUS |
| F | 15 | UOUS |
| F | 17 | OUS |
| F | 174 | US |
| F | 167 | S |
| F | 40 | LET |
| F | 51 | ANT |
| F | 55 | IENT |
| P | 42 | MENT |
| F | 51 | ENT |
| F | 111 | EST |
| F | 55 | IST |
| F | 111 | MOST |
| F | 47 | CRACY |
| F | 50 | EY |
| F | 21 | IFY |
| F | 47 | ARCHY |
| F | 10 | WORTHY |
| F | 103 | ABLY |
| F | 102 | IBLY |
| P | 15 | LY |
| F | 47 | IMONY |
| F | 54 | ARY |
| F | 54 | ERY |
| F | 51 | ATORY |
| F | 56 | ORY |
| F | 40 | ATRY |
| F | 40 | OMETRY |
| F | 40 | METRY |
| F | 44 | RY |
| F | 47 | IETY |
| F | 43 | ABILITY |
| F | 43 | IBILITY |
| F | 41 | ITY |
| P | 47 | PLASTY |
| F | 41 | TY |
| F | 47 | OQUY |
| F | 55 | Y |

---

## 6.3 Lexical stress placement (book pp. 61-69)

Stress rules work on the converted segment string. Syllable = a vowel and the consonants
after it; weak syllable = a short vowel followed by at most one consonant. Short vowels:
AA EH IH AO UH AH AX AE IX; long vowels: EY IY AY OW UW OY AW. Prefixes are part of the
root, but no cyclic rule places stress on a prefix vowel. Within a rule the cases are
tried in order and at most one applies.

**Cyclic phase** — Main Stress, Stressed Syllable and Alternating Stress rules, first on
the root, then on root + leftmost suffix, adding one suffix per cycle:

- **Main Stress Rule (MSR).** 1-stress to (1) the antepenultimate vowel if the penultimate
  syllable is weak or ends in a vowel and the last syllable has a short vowel or is a bare
  vowel; else (2) the penultimate vowel if the last syllable has a short vowel or is a bare
  vowel; else (3) the last vowel.
- **Stressed Syllable Rule (SSR).** Relative to the rightmost 1-stressed vowel P: 1-stress
  to (1) the vowel three syllables left of P if the syllable after it is weak (or a bare
  vowel); else (2) the vowel two syllables left of P; else (3) the vowel one syllable left.
- **Alternating Stress Rule (ASR).** When P is in the last syllable: 1-stress to (1) the
  vowel three syllables left of P if the next two vowels are adjacent; else (2) the vowel
  two syllables left of P.

**Special suffixes** (book 6.3.2; lists from the paper pp. 33-37). On the cycle in which
such a suffix is rightmost:

| category | effect | suffixes |
|----------|--------|----------|
| final | 1-stress on the last syllable instead of the MSR | EE EER ESCE ESQUE ETTE OON SELF FUL HOOD IFY IZE OID SHIP |
| penult | 1-stress on the penultimate syllable instead of the MSR | ISM ARY ORY ERY ATORY ITION IFIC IC |
| retain | keeps its 1-stress in the Compound Stress Rule ("retained by special categorization") | EE EER ESCE ESQUE ETTE OON SELF |
| ignored | cycle skipped; word-final runs of them are outside the Compound Stress Rule | ABLE ABLY AGE DOM ED EER EN ER ESQUE ES EST ETH FUL HOOD IBLE IBLY ILE ING ISH ISM IZE LESS LET LY MENT NESS OR RY SELF SHIP SOME TY URE |
| special | may be part of the Y pattern of the Compound Stress Rule although stressed | ISM IVE ATE |

**Noncyclic phase**, in this order (book Figure 6-4):

- **Destressing.** (1) Any stressed vowel not in the first syllable, followed by one
  consonant and a stressed vowel, loses its stress. (2) A stressed nonlong vowel in the
  first syllable, followed by one consonant and a stressed vowel, loses its stress. A
  destressed long vowel is shortened: EY->AE, IY->EH, AY->IH, OW->AA, UW->UH.
- **Compound Stress Rule.** Retain 1-stress on (1) the rightmost 1-stressed vowel followed
  by at least two more syllables when the word ends in unstressed IY; else (2) the
  rightmost 1-stressed vowel not in the last syllable; else (3) the only 1-stressed vowel.
  All other 1-stresses become 2-stresses.
- **Strong First Syllable Rule.** 2-stress to an unstressed first-syllable vowel that is
  long, or followed by at least two consonants.
- **Cursory Rule.** The vowel after the primary-stressed vowel, if followed by one
  consonant and another vowel, is shortened and destressed — unless that consonant and
  the rest of the word are a string of ignored suffixes.
- **Vowel Reduction.** Unstressed short vowels: EH, IH -> IX; others -> AX.

---

## Reconstructions

Choices not fixed by the book or the paper; marked `RECONSTRUCTION` in the code.

- `TH > ^D ] <- $^I`: printed `<- $` (variable name cut off). `$^I` gives the ð of
  *bathe, breathing, smoother*.
- `S > S ] W$ <- $^A`: printed `<- $^`. `$^A` (voiceless letters) fits the next rule,
  `S > Z ] W$ <- $L` (vowel + s + other consonant).
- `GU > GW ] N <- $W`: printed `]'N`; read as letter N (*language*).
- `A > ^O ] <- LL$^I`: as printed (overstruck); `ball` itself is not covered.
- `OO > ^U ( <-` / `OO > U ( <-`: as printed; the second is unreachable.
- `%QCON` rules apply only at the start of a root (*chemist, psychic, technical,
  archive*; not *march*).
- Type `E` suffixes: accepted when word-final, or when the suffix to their right is
  inflectional (S ES 'S S' ED ING ER EST) or begins with a consonant.
- Suffixes S, 'S, S' are treated as stress-ignored (inflections).
- `-ic`: the book says the MSR is replaced by stress "in the first syllable in the word";
  the paper (p. 35) gives penultimate stress (*orthographic, simplicity*). The paper's
  rule is used.
- Stage 3 converts root vowels left to right (stage 2's direction).
- Letters still unconverted after stage 3 (a suffix with no applicable rule, e.g. a
  non-final `+ICE`) go through the consonant and vowel rules.
- `AH RR` / `AX RR` become `ER` only when the RR is not followed by a vowel.
- If no 1-stress survives, the first non-prefix vowel gets it; a word with no vowel
  after conversion (e.g. *BBC*) is spelled letter by letter as before.
- Only ASCII letters and apostrophes are converted.
