#!/usr/bin/env python3
"""English-only self-check for NELO iOS code.

Scans Swift identifiers and comments (string literal contents are
excluded, interpolations are kept). Excluded by design, and counted:
- catalog strings (Georges' product content, never translated)
- user-facing UI strings (French for now, open question for Georges)
- voice aliases / stop words / guardrail terms (French speech data)
- firmware wire strings (state names, error codes)

Fails on accented characters or known French words outside strings.
"""
import re
import sys
from pathlib import Path

IOS = Path(__file__).resolve().parent.parent

FRENCH_WORDS = {
    "le", "la", "les", "des", "une", "est", "dans", "pour", "avec",
    "sans", "jamais", "toujours", "panneau", "appli", "ecran", "envoi",
    "voix", "reglages", "favoris", "luminosite", "appairage",
    "connexion", "etat", "apercu", "meme", "tres", "catalogue", "bloc",
    "blocs", "bouton", "magasin", "fichier", "dossier", "recherche",
    "accueil", "repos", "suivant", "commande", "texte", "ligne",
    "titre", "erreur", "resultat", "dicte", "confiance", "seuil",
    "mots", "personnalise", "similarite", "protocole", "normalisation",
    "logique", "vues", "composants", "journal", "d'abord", "chez",
    "chez", "avant", "apres", "entre", "chaque", "aucun", "aucune",
    "quand", "alors", "donc", "mais", "plus", "moins", "chez",
}
ACCENTED = re.compile(r"[àâçéèêëîïôùûüÿœæÀÂÇÉÈÊËÎÏÔÙÛÜŸŒÆ]")


def strip_strings(text):
    """Replace string literal contents with empty quotes, keeping
    interpolation code. Returns (stripped_text, string_count)."""
    out, i, n, count = [], 0, len(text), 0
    while i < n:
        if text[i] == '"' and (i == 0 or text[i - 1] != "\\"):
            count += 1
            j = i + 1
            buf = ['"']
            while j < n:
                c = text[j]
                if c == "\\" and j + 1 < n and text[j + 1] == "(":
                    depth, k = 1, j + 2
                    while k < n and depth:
                        if text[k] == "(":
                            depth += 1
                        elif text[k] == ")":
                            depth -= 1
                        k += 1
                    inner, inner_count = strip_strings(text[j + 2:k - 1])
                    count += inner_count
                    buf.append("\\(" + inner + ")")
                    j = k
                elif c == "\\":
                    j += 2
                elif c == '"':
                    j += 1
                    break
                else:
                    j += 1
            buf.append('"')
            out.append("".join(buf))
            i = j
        else:
            out.append(text[i])
            i += 1
    return "".join(out), count


def main():
    problems = []
    total_strings = 0
    files = sorted((IOS / "NELO").rglob("*.swift")) + \
        sorted((IOS / "NELOTests").rglob("*.swift"))
    for path in files:
        stripped, count = strip_strings(path.read_text())
        total_strings += count
        for lineno, line in enumerate(stripped.splitlines(), 1):
            if ACCENTED.search(line):
                problems.append(f"{path.relative_to(IOS)}:{lineno}: "
                                f"accented char: {line.strip()}")
            for word in re.findall(r"[A-Za-zÀ-ÿ']+", line):
                if word.lower() in FRENCH_WORDS:
                    problems.append(f"{path.relative_to(IOS)}:{lineno}: "
                                    f"French word '{word}': {line.strip()}")
    print(f"scanned {len(files)} Swift files; "
          f"{total_strings} string literals excluded "
          f"(catalog + UI + voice data + wire strings)")
    if problems:
        print(f"{len(problems)} PROBLEM(S):")
        for p in problems:
            print(" ", p)
        return 1
    print("PASS identifiers and comments are English-only")
    return 0


if __name__ == "__main__":
    sys.exit(main())
