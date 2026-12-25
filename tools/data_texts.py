#!/usr/bin/env python3
"""Reads the texts: what Cranky, Funky and Candy say (bank $D2), the names of the places on the map ($B8), the credits and the false credits ($81). docs/formats.md

  tools/data_texts.py              how many texts, lines and letters, and where they lie
  tools/data_texts.py --write      all of them as text -> build/assets/texts/*.txt   (texts are parts of the game: build/ only)

A letter is a byte of ASCII; bit 7 marks the last letter of a line."""
import argparse, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from data_rom import *

TALK_TOPICS, TOPICS, TALK_SINGLE, TALK_SINGLE_END = 0xD2A5D6, 12, 0xD2A97E, 0xD2A99E     # a topic: a word for English and one for German -> a list of words -> texts
NAME_OF_LEVEL, NAME_TABLES, LANGUAGES = 0xB8A19C, 0xB8A29C, (0, 2)                       # a byte for each level and place (256); by language the address of a list of names
FALSE_CREDITS, CREDITS, CREDITS_END = 0x81EFFC, 0x81F08F, 0x81F405                       # start and end are numbers in the code ($81EECF, $81D5B6)
PARADE, PARADE_END = 0x81DFD4, 0x81E1BC                                                  # names of the parade at the end, read by $81DEB0 on; the parade's scripts follow
OTHER_CREDITS, OTHER_CREDITS_END = 0x81F405, 0x81FE93                                    # behind the credits: the tail of an older copy, then the credits in French and in German. No code names them
UNUSED_TALK, UNUSED_TALK_END = 0xD2AD7A, 0xD2AF66                                        # ten greetings of Cranky between two texts that lists name; no list names these


def line(a):
    """-> the line at a (to the letter with bit 7), the address behind it"""
    out = ""
    while True:
        c = b(a); a += 1
        out += chr(c & 0x7F)
        if c & 0x80: return out, a


def talk_text(a):
    """lines until a byte 0 stands where a line would begin"""
    lines = []
    while b(a):
        s, a = line(a); lines.append(s)
    return lines, a + 1


def talk():
    """-> lists {address: [addresses of texts]}, texts {address: (lines, address behind)}"""
    starts = sorted({0xD20000 | w(TALK_TOPICS + 2 * i) for i in range(2 * TOPICS)})
    lists = {}
    for k, a in enumerate(starts):
        end = starts[k + 1] if k + 1 < len(starts) else TALK_SINGLE                     # a list ends where the next one begins; the last where the single words begin
        lists[a] = [0xD20000 | w(p) for p in range(a, end, 2)]
    single = [0xD20000 | w(p) for p in range(TALK_SINGLE, TALK_SINGLE_END, 2)]
    texts = {a: talk_text(a) for a in sorted({t for v in lists.values() for t in v} | set(single))}
    return lists, single, texts


def names():
    """-> {language: [(address, name)]}"""
    count = max(b(NAME_OF_LEVEL + i) for i in range(256)) + 1
    out = {}
    for lang in LANGUAGES:
        table = 0xB80000 | w(NAME_TABLES + lang)
        out[lang] = [(0xB80000 | w(table + 2 * i), line(0xB80000 | w(table + 2 * i))[0]) for i in range(count)]
    return out, count


def credits(a, end):
    """lines; a byte 0 between two is an empty line"""
    out = []
    while a < end:
        if b(a) == 0: out.append(""); a += 1; continue
        s, a = line(a); out.append(s)
    return out


def claims(c):
    lists, single, texts = talk()
    c.add(TALK_TOPICS, 4 * TOPICS, "table", "texts/talk_topics", "c/frames_houses.c ($D2A5D6-$D2A605)")
    for a, v in lists.items(): c.add(a, 2 * len(v), "table", "texts/talk_lists", "tables $D2A5D6")
    c.add(TALK_SINGLE, TALK_SINGLE_END - TALK_SINGLE, "table", "texts/talk_single", "c/frames_houses.c ($D2A97E-$D2A99D)")
    for a, (lines, end) in texts.items(): c.add(a, end - a, "text", "texts/talk", "$80E8E6, docs/screens.md")
    c.add(NAME_OF_LEVEL, 256, "table", "texts/name_of_level", "docs/ground.md ($B8A02A)"); c.add(NAME_TABLES, 2 * len(LANGUAGES), "table", "texts/name_tables", "docs/ground.md ($B8A02A)")
    all_names, count = names()
    for lang, v in all_names.items():
        c.add(0xB80000 | w(NAME_TABLES + lang), 2 * count, "table", "texts/names_at", "docs/ground.md ($B8A02A)")
        for a, s in v: c.add(a, len(s), "text", "texts/names", "docs/ground.md ($B8A02A)")
    c.add(FALSE_CREDITS, CREDITS - FALSE_CREDITS, "text", "texts/false_credits", "docs/ground.md ($81D311)"); c.add(CREDITS, CREDITS_END - CREDITS, "text", "texts/credits", "docs/ground.md ($81EEEE)")
    c.add(PARADE, PARADE_END - PARADE, "text", "texts/parade", "docs/ground.md (the parade, $81DEB0)")
    # the scroller looks at the two bytes behind the last line before it stops ($81EFD5, $81EFDD): the beginning of the first line that is never shown
    c.add(OTHER_CREDITS, 2, "text", "texts/credits_read_behind_the_end", "read by $81EFD5 and $81EFDD behind the last line; the first two letters of the lines nobody shows")
    c.add(OTHER_CREDITS + 2, OTHER_CREDITS_END - OTHER_CREDITS - 2, "unused: text", "texts/credits_nobody_reads", "reads as lines of the credits (an older copy's tail, French, German); the code names only $81F08F-$81F404")
    c.add(UNUSED_TALK, UNUSED_TALK_END - UNUSED_TALK, "unused: text", "texts/talk_nobody_reads", "reads as ten texts of Cranky; no list of $D2A5D6 and no word of $D2A97E names them")


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("--write", action="store_true")
    a = ap.parse_args()
    lists, single, texts = talk()
    all_names, count = names()
    cr, fc = credits(CREDITS, CREDITS_END), credits(FALSE_CREDITS, CREDITS)
    parade, other, greetings = credits(PARADE, PARADE_END), credits(OTHER_CREDITS, OTHER_CREDITS_END), credits(UNUSED_TALK, UNUSED_TALK_END)
    print("talk: %d topics in 2 languages, %d lists, %d + %d words in them, %d different texts ($%06X-$%06X), %d lines, %d letters" % (
        TOPICS, len(lists), sum(len(v) for v in lists.values()), len(single), len(texts), min(texts), max(e for _, e in texts.values()) - 1,
        sum(len(t[0]) for t in texts.values()), sum(len(s) for t in texts.values() for s in t[0])))
    print("names: %d in each of %d languages; credits: %d lines, false credits: %d lines; parade: %d lines; nobody reads: %d lines behind the credits, %d lines between Cranky's texts" % (
        count, len(all_names), len(cr), len(fc), len(parade), len(other), len(greetings)))
    if a.write:
        d = os.path.join(OUT, "texts")
        os.makedirs(d, exist_ok=True)
        open(os.path.join(d, "talk.txt"), "w").write("".join("$%06X\n%s\n\n" % (k, "\n".join(v[0])) for k, v in texts.items()))
        open(os.path.join(d, "names.txt"), "w").write("".join("language %d, name %d: %s\n" % (lang, i, s) for lang, v in all_names.items() for i, (_, s) in enumerate(v)))
        open(os.path.join(d, "credits.txt"), "w").write("\n".join(cr) + "\n\n---- false credits ----\n" + "\n".join(fc) + "\n")
        open(os.path.join(d, "parade.txt"), "w").write("\n".join(parade) + "\n")
        open(os.path.join(d, "nobody_reads.txt"), "w").write("---- behind the credits ----\n" + "\n".join(other) + "\n\n---- between Cranky's texts ----\n" + "\n".join(greetings) + "\n")
        print("written to", d)


if __name__ == "__main__":
    main()
