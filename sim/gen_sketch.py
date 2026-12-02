#!/usr/bin/env python3
"""Une las pestañas .ino en un unico .cpp, como hace arduino-cli.

    gen_sketch.py <carpeta del sketch> <salida.cpp>

Orden: TamaPoke.ino primero, luego las demas por orden alfabetico. Cada
pestaña va precedida de un `#line 1 "<archivo>"` para que los errores del
compilador apunten al .ino de verdad. Los prototipos de todas las funciones se
insertan donde los pone arduino-cli: justo antes de la primera funcion de
TamaPoke.ino (asi los tipos que usan se ven igual que en la placa).

Es un analizador sencillo (quita comentarios y cadenas, cuenta llaves), no el
ctags de arduino-cli. Se comprobo contra `arduino-cli compile --preprocess`.
"""
import os
import re
import sys

MAIN = "TamaPoke.ino"
NOT_FUNC = re.compile(r"^(?:typedef|struct|class|union|enum|namespace|extern|template|using|static_assert)\b")


def blank_out(src):
    """Devuelve src con comentarios, cadenas y caracteres sustituidos por espacios (mismas lineas)."""
    out = []
    i, n = 0, len(src)
    while i < n:
        c = src[i]
        nx = src[i + 1] if i + 1 < n else ""
        if c == "/" and nx == "/":
            while i < n and src[i] != "\n":
                out.append(" ")
                i += 1
        elif c == "/" and nx == "*":
            out.append("  ")
            i += 2
            while i < n and not (src[i] == "*" and i + 1 < n and src[i + 1] == "/"):
                out.append("\n" if src[i] == "\n" else " ")
                i += 1
            out.append("  ")
            i += 2
        elif c == '"' or c == "'":
            q = c
            out.append(q)
            i += 1
            while i < n and src[i] != q:
                if src[i] == "\\":
                    out.append(" ")
                    i += 1
                out.append(" " if src[i] != "\n" else "\n")
                i += 1
            out.append(q)
            i += 1
        else:
            out.append(c)
            i += 1
    return "".join(out)


def find_functions(src):
    """[(offset_de_inicio, linea_1based, prototipo)] de las funciones definidas a nivel de archivo."""
    clean = blank_out(src)
    res = []
    depth = 0
    start = 0  # inicio del trozo actual a nivel 0
    paren = 0
    i, n = 0, len(clean)
    line_at = [0]
    for m in re.finditer("\n", clean):
        line_at.append(m.end())

    def line_of(off):
        import bisect
        return bisect.bisect_right(line_at, off)

    in_pp = False
    while i < n:
        c = clean[i]
        # lineas de preprocesador: se saltan enteras (con continuaciones)
        if depth == 0 and c == "#" and re.match(r"[ \t]*$", clean[clean.rfind("\n", 0, i) + 1:i]):
            while i < n and clean[i] != "\n":
                if clean[i] == "\\" and i + 1 < n and clean[i + 1] == "\n":
                    i += 1
                i += 1
            start = i
            continue
        if c == "(":
            paren += 1
        elif c == ")":
            paren -= 1
        elif c == "{" and paren == 0:
            if depth == 0:
                head = clean[start:i]
                h = head.strip()
                if h and "(" in h and not NOT_FUNC.match(h) and not re.search(r"\)\s*=\s*", h):
                    # nombre(args) [const|noexcept...]: antes del primer '(' no puede haber '=' ni ':'
                    pre = h[:h.index("(")]
                    if "=" not in pre and ":" not in pre.replace("::", "") and not h.startswith("}"):
                        off = start + (len(head) - len(head.lstrip()))
                        proto = re.sub(r"\s+", " ", h).strip()
                        # con valores por defecto no se hace prototipo (repetiria el valor): ya se declaran antes de usarse
                        if "=" not in proto:
                            res.append((off, line_of(off), proto + ";"))
            depth += 1
        elif c == "}" and paren == 0:
            depth -= 1
            if depth == 0:
                start = i + 1
        elif c == ";" and depth == 0 and paren == 0:
            start = i + 1
        i += 1
    return res


def main():
    sk, out = sys.argv[1], sys.argv[2]
    tabs = sorted(f for f in os.listdir(sk) if f.endswith(".ino") and f != MAIN)
    names = [MAIN] + tabs
    texts = {}
    for f in names:
        with open(os.path.join(sk, f), encoding="utf-8", newline="") as fh:
            texts[f] = fh.read().replace("\r\n", "\n")

    # prototipos de todas las pestañas
    protos = []  # (archivo, linea, texto)
    first_main = None
    for f in names:
        for off, ln, p in find_functions(texts[f]):
            if f == MAIN and first_main is None:
                first_main = (off, ln)
            protos.append((f, ln, p))
    if first_main is None:
        raise SystemExit("no hay funciones en " + MAIN)

    # los prototipos no llevan valores por defecto repetidos: la definicion los conserva, los quitamos de ella
    block = []
    for f, ln, p in protos:
        block.append('#line %d "%s"\n%s\n' % (ln, f, p))

    off, ln = first_main
    main_txt = texts[MAIN]
    parts = ['#line 1 "%s"\n' % MAIN, main_txt[:off], "".join(block), '#line %d "%s"\n' % (ln, MAIN), main_txt[off:]]
    for f in tabs:
        t = texts[f]
        parts.append('\n#line 1 "%s"\n' % f)
        parts.append(t)
    with open(out, "w", encoding="utf-8", newline="\n") as fh:
        fh.write("// GENERADO por sim/gen_sketch.py: no editar\n")
        fh.write('#include <Arduino.h>\n')
        fh.write("".join(parts))
    print("%s: %d pestañas, %d prototipos" % (out, len(names), len(protos)))


if __name__ == "__main__":
    main()
