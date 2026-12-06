#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
adl2cadl.py - convert the convenient ".adl" notation into the cadl notation that
CutLang's parser reads (CLA/parse.y).  Needs only Python 3.8+.

Usage
    python3 adl2cadl.py analysis.adl               # writes analysis.cadl
    python3 adl2cadl.py analysis.adl -o out.cadl
    python3 adl2cadl.py - -o -                      # stdin -> stdout
    python3 adl2cadl.py --selftest

WHAT IS CONVERTED
  1. Object blocks: a bare attribute gets the 'take' name as its argument.
         select pt > 30                ->  select pt(slimmedJets) > 30
  2. Object blocks: 'this' becomes the 'take' name.
         reject dR(this, leptons) < 0.4  ->  reject dR(jets, leptons) < 0.4
  3. 'take union(a, b)' becomes the colon form, the only one in CutLang's grammar
     (CLA/parse.y: every UNION rule is "OBJ ID ':' UNION '(' ... ')'").
         object leptons / take union(a, b)  ->  object leptons : union(a, b)
     The colon form is accepted whether or not your parser also takes 'take union',
     so it is the default.  --keep-take-union switches it off.
     The 'take union' line becomes a comment line ("# take union(a, b)   [adl2cadl: ...]"), so
     the line numbers stay the same.  cadl2adl.py reads that comment to put the line back, and
     roundtrip.py ignores such comments.  --no-union-placeholder removes the line instead (one
     line fewer, no comment).
  4. Region 'take parent' becomes a bare 'parent' line, as in
     runs/tutorials/ex01_selection.adl.  Regions are NOT re-ordered (literal translation).
  5. 'info' blocks: text values get quotes; keywords CutLang does not know
     (inputformat, adlauthor, ...) become comments.
  6. 'define' inside an object block is pasted into the lines that use it, because
     CutLang object blocks only accept select / reject / histo / print lines.

WHAT IS DELIBERATELY LEFT ALONE (decisions of the authors)
  - any(...) and all(...)             - slices: jets[0:1] keeps the last index, as in cadl
  - mass, charge, not, ... (left to CutLang's parser)
  - collection names such as slimmedJets: no mapping, they must be defined above
  - region dependencies: literal translation, no re-ordering, no inlining

NOT IMPLEMENTED YET (long explanatory comments further down)
  - 'composite' blocks: copied unchanged, with a warning
  - '#@line' markers so that CutLang errors point at the .adl file

*** REMINDER - region splitter (tested by running scripts/separate_algos.sh) ***
  CutLang's scripts/separate_algos.sh runs   sed 's/region /algo /g'   on the whole file and
  then treats EVERY line that contains "algo" as a region header.  Only whole-line comments
  are blanked, so a trailing comment such as

        select MET > 300     # tighter than the baseline region cuts

  makes it invent a third region named "MET" (confirmed by running the script on a 5-line
  file).  By default this converter keeps trailing comments and prints a warning for such
  lines.  --strip-trailing-comments removes the problem (also confirmed).  To decide:
  should stripping become the default?
"""

import argparse
import os
import re
import sys

# =============================================================================
# 1. Static tables
# =============================================================================

# First word of a line that starts a top-level block (compared case-insensitively).
BLOCK_KINDS = {
    "object": "object", "obj": "object",
    "region": "region", "algo": "region", "algorithm": "region",
    "composite": "composite",
    "info": "info",
}

# First word of a line that belongs to the block above it even when it is not indented.
BODY_WORDS = {"take", "using", "select", "cmd", "cut", "reject", "bin", "histo",
              "print", "sort", "weight", "save", "alias"}

# Lines of an object block that carry an expression we may have to rewrite.
SELECT_WORDS = {"select", "cmd", "cut", "reject"}

# 'info' keywords that CutLang knows (CLA/parse.l, CLA/parse.y lines 195-204).
# lower-case spelling -> (spelling used in runs/tutorials/ex00_info.adl, kind of value)
#   text   : must be written between double quotes
#   name   : a plain word
#   number : a plain number
INFO_KEYS = {
    "title":       ("title", "text"),
    "experiment":  ("experiment", "name"),
    "id":          ("id", "text"),
    "publication": ("publication", "text"),
    "sqrts":       ("sqrtS", "number"),
    "lumi":        ("lumi", "number"),
    "arxiv":       ("arXiv", "text"),
    "hepdata":     ("hepdata", "text"),
    "doi":         ("doi", "text"),
}

# Bare words that are NOT attributes of the 'take' object.  Every word the lexer knows
# (CLA/parse.l: 180 of them) is one of these, except the per-object attribute functions
# listed in _ATTRIBUTE_WORDS: logic words, collections (jet, ele, ...), event quantities
# (met, ...), functions (size, sum, constituents, ...) and keywords (select, take, ...).
# Any other bare word inside an object block (pt, eta, btagDiscriminator, ...) is taken to be
# an attribute, unless the file defines it.  Extra exceptions: --not-attr NAME.
_LEXER_WORDS = """
abs abseta absiso add algo algorithm alias all allof and anyof applyef applyhm applyptf arxiv
ascend ave bin bjet btag btagger btagsf cmd comb constituents cos cosh count counts countsformat
cross csv ctag cut daughters def define delta descend deta doi dot dphi dr dxy dz edxy edz ele
electron eq errors eta etcone eventno exp experiment false faplanarity fatjet fhemisphere fht
fjet flavor fmegajets fmr fmt2 fmtautau fmtr fsphericity fttrr ge gen genpartidx gt hardmet
hardmetphi hepdata histo hlt hstep id index info istight jet lbno le lep lepsf log loose lt lumi
m_hf_classification max mcchannelnumber medium met metlv metsig min miniiso muo muon nbj ne none
not numet numof nvars obj object off ome on or pdgid perm phi pho photon print process pt ptcone
publication pz qgjet rap region reject runno runyear save scalee scalept select sin sinh size
skipeffs skiphistos sort sqrt sqrts stat sum syst systematic table tabletype take tan tanh tau
tautag theta title trge trgm trk true ttree union using vertext vertextr vertexx vertexy vertexz
weight weight_btagsf weight_jvt weight_leptonsf weight_mc weight_pileup xslumicorrsf z0
"""
_ATTRIBUTE_WORDS = {
    "abseta", "absiso", "btag", "btagger", "ctag", "dxy", "dz", "edxy", "edz", "eta", "etcone",
    "flavor", "genpartidx", "index", "istight", "loose", "medium", "miniiso", "pdgid", "phi", "pt",
    "ptcone", "pz", "rap", "tautag", "theta", "vertext", "vertextr", "vertexx", "vertexy",
    "vertexz", "z0",
}
NEVER_ATTR = (set(_LEXER_WORDS.split()) - _ATTRIBUTE_WORDS) | {"this", "pi"}


# Collections that CutLang's grammar accepts after 'take' without a definition above
# (CLA/parse.y: OBJ ID TAKE ELE / MUO / TAU / PHO / JET / FJET / GEN / TRK / LEP).
CUTLANG_COLLECTIONS = {"ele", "electron", "muo", "muon", "tau", "pho", "photon", "jet",
                       "fjet", "fatjet", "gen", "trk", "lep"}

# Functions whose arguments are collections: a bare word in there is almost certainly an
# object that was not defined, not an attribute.
TWO_COLLECTION_FUNCS = {"dr", "dphi", "deta"}


# =============================================================================
# 2. Small helpers: comments, tokens, lines
# =============================================================================

def split_comment(text, attached_hash_ok=False):
    """Split a line into (code, separator, comment).  '#' inside "..." does not count.
    With attached_hash_ok a '#' glued to the previous character (a URL fragment such as
    http://x.org/a#b) is not a comment either; used for the values of 'info' lines."""
    in_str = False
    for i, ch in enumerate(text):
        if ch == '"':
            in_str = not in_str
        elif ch == "#" and not in_str:
            if attached_hash_ok and i > 0 and not text[i - 1].isspace():
                continue
            code = text[:i].rstrip()
            return code, text[len(code):i], text[i:]
    return text.rstrip(), "", ""


def first_word(code):
    m = re.match(r"\s*([A-Za-z_]\w*)", code)
    return m.group(1).lower() if m else ""


_TOKEN_RE = re.compile(r"""
    (?P<ws>\s+)
  | (?P<str>"[^"]*")
  | (?P<num>(?:\d+\.\d*|\.\d+|\d+)(?:[eE][+-]?\d+)?)
  | (?P<id>[A-Za-z_][A-Za-z0-9_]*)
  | (?P<rng>\[\]|\]\[)
  | (?P<op>~=|~!|==|!=|<=|>=|&&|\|\||.)
""", re.X | re.S)


class Tok(object):
    __slots__ = ("kind", "text", "done")

    def __init__(self, kind, text, done=False):
        self.kind, self.text, self.done = kind, text, done


def tokenize(text):
    return [Tok(m.lastgroup, m.group()) for m in _TOKEN_RE.finditer(text)]


def untokenize(toks):
    return "".join(t.text for t in toks)


def _same_tokens(a, b):
    """True when two pieces of text differ only in white space."""
    return ([t.text for t in tokenize(a) if t.kind != "ws"]
            == [t.text for t in tokenize(b) if t.kind != "ws"])


def _prev_sig(toks, i):
    i -= 1
    while i >= 0 and toks[i].kind == "ws":
        i -= 1
    return i


def _next_sig(toks, i):
    i += 1
    while i < len(toks) and toks[i].kind == "ws":
        i += 1
    return i if i < len(toks) else -1


def _needs_parens(toks):
    """False for a single token or a single call such as abs(eta); True otherwise."""
    sig = [t for t in toks if t.kind != "ws"]
    if len(sig) <= 1:
        return False
    if sig[0].kind == "id" and sig[1].text == "(" and sig[-1].text == ")":
        depth = 0
        for k in range(1, len(sig)):
            if sig[k].text == "(":
                depth += 1
            elif sig[k].text == ")":
                depth -= 1
                if depth == 0:
                    return k != len(sig) - 1
    return True


class Line(object):
    """One logical line: physical lines joined at a trailing backslash (CutLang's drivers
    do the same).  'extra' empty lines are written after it so line numbers stay put."""

    def __init__(self, no, text, extra, phys=None):
        self.no, self.text, self.extra = no, text, extra
        self.phys = phys if phys is not None else [text]    # the original physical lines
        self.out = text            # what will be written; may contain "\n" if a line is inserted
        self.before = []           # [(text, source line number)]: lines inserted before this one


def read_lines(src):
    phys = re.split(r"\r\n|\n|\r", src)
    if phys and phys[-1] == "":
        phys.pop()
    lines, i = [], 0
    while i < len(phys):
        no, buf, extra = i + 1, phys[i], 0
        while buf.endswith("\\") and i + 1 < len(phys):
            buf = buf[:-1] + phys[i + 1]
            i += 1
            extra += 1
        lines.append(Line(no, buf, extra, phys[no - 1:no + extra]))
        i += 1
    return lines


def file_style(src):
    """(newline string, True when the text ends with a newline): the layout of a file."""
    m = re.search(r"\r\n|\n|\r", src)
    return (m.group(0) if m else "\n"), bool(re.search(r"(?:\r\n|\n|\r)\Z", src))


# =============================================================================
# 3. Blocks
# =============================================================================

class Block(object):
    def __init__(self, kind, name, head):
        self.kind, self.name, self.head = kind, name, head
        self.body = []                      # indices of the lines that belong to the block


def find_blocks(lines):
    """A block starts at an unindented 'object / region / composite / info' line and takes
    every following indented line (and any 'take/select/...' line) up to the next
    unindented statement.  Blank and comment lines never end a block."""
    blocks, cur = [], None
    for idx, ln in enumerate(lines):
        code, _, _ = split_comment(ln.text)
        if not code.strip():
            if cur is not None:
                cur.body.append(idx)
            continue
        indented = code[0] in " \t"
        fw = first_word(code)
        if cur is not None and (indented or fw in BODY_WORDS
                                or (cur.kind == "info" and fw in INFO_KEYS)):
            cur.body.append(idx)
            continue
        if not indented and fw in BLOCK_KINDS:
            m = re.match(r"\s*\w+\s+([A-Za-z_]\w*)", code)
            cur = Block(BLOCK_KINDS[fw], m.group(1) if m else "", idx)
            blocks.append(cur)
            continue
        cur = None                          # any other top-level statement (define, table, ...)
    return blocks


def code_lines(block, lines):
    """(index, code, separator, comment) of the lines of a block that contain code."""
    for i in block.body:
        code, sep, cm = split_comment(lines[i].text)
        if code.strip():
            yield i, code, sep, cm


def collect_names(lines, blocks):
    """Every name the file defines or refers to as a collection.  A bare word that is in
    this set is never taken for an attribute."""
    names = set()
    for b in blocks:
        if b.name:
            names.add(b.name)
    for ln in lines:                                      # top-level 'define NAME ...'
        m = re.match(r"(?:def|define)\s+([A-Za-z_]\w*)", split_comment(ln.text)[0], re.I)
        if m:
            names.add(m.group(1))
    for b in blocks:                                      # take sources, union arguments
        for _, code, _, _ in code_lines(b, lines):
            m = re.fullmatch(r"\s*(?:take|using)\s+(.+)", code, re.I)
            if m:
                names.update(re.findall(r"[A-Za-z_]\w*", m.group(1)))
    return names


# =============================================================================
# 4. Conversion state and messages
# =============================================================================

class Options(object):
    def __init__(self, keep_take_union=False, strip_trailing_comments=False,
                 not_attr=(), quiet=False, union_placeholder=True, line_markers=False):
        self.line_markers = line_markers
        self.union_placeholder = union_placeholder
        self.keep_take_union = keep_take_union
        self.strip_trailing_comments = strip_trailing_comments
        self.not_attr = list(not_attr)
        self.quiet = quiet


class Ctx(object):
    def __init__(self, opts):
        self.opts = opts
        self.names = set()
        self.not_attr = set(opts.not_attr)
        self.obj_attrs = {}          # object name -> {attribute name: expression text} (per-object defines)
        self.macro_owner = {}        # attribute name -> object that defined it
        self.legit = {}              # line index -> attribute names that may be used there
        self.regions_seen = set()
        self.objects_seen = set()    # objects and composites defined so far, in file order
        self.messages = []           # (line number, kind, text)

    def warn(self, no, text):
        self.messages.append((no, "warning", text))

    def note(self, no, text):
        if not self.opts.quiet:
            self.messages.append((no, "note", text))


# =============================================================================
# 5. Object blocks: bare attributes, 'this', per-object 'define'
# =============================================================================

def expand_macros(toks, macros):
    """Replace each use of a per-object define by its expression."""
    out = []
    for i, t in enumerate(toks):
        if t.kind == "id" and not t.done and t.text in macros:
            p, n = _prev_sig(toks, i), _next_sig(toks, i)
            if (n >= 0 and toks[n].text == "(") or (p >= 0 and toks[p].text in (".", "}")):
                out.append(t)
                continue
            sub = tokenize(macros[t.text])
            if _needs_parens(sub):
                out.append(Tok("op", "("))
                out.extend(sub)
                out.append(Tok("op", ")"))
            else:
                out.extend(sub)
        else:
            out.append(t)
    return out


def add_source(toks, src, ctx, inferred, suspicious):
    """pt  ->  pt(src)   for every bare attribute name."""
    braces = 0
    stack = []                # name of the function whose '(' we are inside (None: plain bracket)
    for i, t in enumerate(toks):
        if t.kind == "op":
            if t.text == "{":
                braces += 1
            elif t.text == "}":
                braces -= 1
            elif t.text == "(":
                p = _prev_sig(toks, i)
                stack.append(toks[p].text.lower() if p >= 0 and toks[p].kind == "id" else None)
            elif t.text == ")" and stack:
                stack.pop()
            continue
        if t.kind != "id" or t.done or braces > 0:
            continue
        low = t.text.lower()
        if low in NEVER_ATTR or t.text in ctx.names or t.text in ctx.not_attr:
            continue
        loop = re.fullmatch(r"([A-Za-z]+)_(\d*)", t.text)
        if loop and loop.group(1).lower() in NEVER_ATTR:
            continue                       # CutLang loop variables and elements: ELE_, Jet_0
        p, n = _prev_sig(toks, i), _next_sig(toks, i)
        if p >= 0 and toks[p].text in (".", "}", "@"):
            continue                       # member access, or the letter after {...}
        if n >= 0 and toks[n].text in ("(", "[", "."):
            continue                       # function call, indexed collection, member access
        inferred.append(t.text)
        if stack and stack[-1] in TWO_COLLECTION_FUNCS:
            suspicious.append(t.text)
        t.text, t.done = "%s(%s)" % (t.text, src), True


def rewrite_expr(expr, src, local, ctx, inferred, suspicious):
    toks = expand_macros(tokenize(expr), local)
    for t in toks:                         # 'this' -> name after 'take'
        if t.kind == "id" and t.text == "this" and not t.done:
            t.text, t.done = src, True
    add_source(toks, src, ctx, inferred, suspicious)
    return untokenize(toks)


def convert_object(block, lines, ctx):
    head = lines[block.head]
    hcode, hsep, hcomment = split_comment(head.text)
    hm = re.fullmatch(r"(\s*)(object|obj)(\s+)([A-Za-z_]\w*)", hcode, re.I)
    if not hm:
        return                              # old style header such as "object x : Jet": leave alone
    name = block.name

    takes = [(i, c, s, cm) for i, c, s, cm in code_lines(block, lines)
             if first_word(c) in ("take", "using")]
    if len(takes) != 1:
        ctx.warn(head.no, "object '%s': expected one 'take' line, found %d; block left unchanged"
                 % (name, len(takes)))
        return
    ti, tcode, tsep, tcomment = takes[0]
    tm = re.fullmatch(r"(\s*)(take|using)(\s+)(.+)", tcode, re.I)
    if not tm:
        ctx.warn(lines[ti].no, "object '%s': cannot read the 'take' line; block left unchanged" % name)
        return
    rest = tm.group(4).strip()

    # --- take union(a, b) -----------------------------------------------------
    if re.fullmatch(r"union\s*\(.*\)", rest, re.I):
        if ctx.opts.keep_take_union:
            return
        others = [i for i, c, _, _ in code_lines(block, lines) if i != ti]
        if others:
            ctx.warn(lines[others[0]].no, "object '%s': CutLang's union form takes no select/reject "
                     "lines; block left unchanged" % name)
            return
        head.out = hm.group(1) + hm.group(2) + hm.group(3) + name + " : " + rest + hsep + hcomment
        if tcomment:                      # a comment at the end of the take line moves to the header
            head.out += ("  " if hcomment else (tsep or "  ")) + tcomment
        if ctx.opts.union_placeholder:
            # keep the line numbers: a comment line stands where the 'take' line was;
            # cadl2adl.py reads it to put the line back, roundtrip.py ignores it
            lines[ti].out = "%s# take %s   [adl2cadl: moved into the object header above]" % (
                tm.group(1), rest)
        else:
            # the header says everything, so the 'take' line is removed (one line fewer)
            lines[ti].out = None
        return

    # --- take <name> ------------------------------------------------------------
    if not re.fullmatch(r"[A-Za-z_]\w*", rest):
        ctx.warn(lines[ti].no, "object '%s': unsupported 'take' form '%s'; block left unchanged"
                 % (name, rest))
        return
    src = rest
    if src.lower() not in CUTLANG_COLLECTIONS and src not in ctx.objects_seen:
        ctx.note(lines[ti].no, "object '%s': take source '%s' is not defined above this line "
                 "(CutLang stops with 'Object not defined' unless it is defined above)" % (name, src))
    local = dict(ctx.obj_attrs.get(src, {}))   # attributes defined in the object we take from
    own, inferred, suspicious, used = set(), [], [], set()

    for i, code, sep, cm in code_lines(block, lines):
        if i == ti:
            continue
        fw = first_word(code)
        if fw in SELECT_WORDS:
            m = re.fullmatch(r"(\s*)(\w+)(\s+)(.*)", code)
            if m:
                new_expr = rewrite_expr(m.group(4), src, local, ctx, inferred, suspicious)
                if new_expr != m.group(4):          # a line that does not change is left exactly as it is
                    lines[i].out = m.group(1) + m.group(2) + m.group(3) + new_expr + sep + cm
                used.update(t.text for t in tokenize(m.group(4)) if t.kind == "id")
        elif fw in ("define", "def"):
            m = re.fullmatch(r"(\s*)(?:define|def)\s+([A-Za-z_]\w*)\s*[=:]\s*(.+)", code, re.I)
            if not m:
                ctx.warn(lines[i].no, "object '%s': cannot read this define; left unchanged" % name)
                continue
            mname = m.group(2)
            local[mname] = untokenize(expand_macros(tokenize(m.group(3).strip()), local))
            own.add(mname)
            ctx.macro_owner[mname] = name
            lines[i].out = "%s# %s   [adl2cadl: pasted into the lines that use '%s']" % (
                m.group(1), code.strip(), mname)

    for mname in sorted(own):
        if mname not in used:
            ctx.note(head.no, "object '%s': define '%s' is not used inside the object; "
                     "it is kept only as a comment" % (name, mname))
    if inferred:
        seen = []
        for a in inferred:
            if a not in seen:
                seen.append(a)
        ctx.note(head.no, "object '%s': bare names treated as attributes of '%s': %s"
                 % (name, src, ", ".join(seen)))

    for a in sorted(set(suspicious)):
        ctx.warn(head.no, "object '%s': '%s' is an argument of dR/dphi/deta but is not defined in this "
                 "file, so it was treated as an attribute of '%s'; define the object above it "
                 "(or pass --not-attr %s)" % (name, a, src, a))

    ctx.obj_attrs[name] = local
    for i in [block.head] + block.body:
        ctx.legit[i] = set(local)


# =============================================================================
# 6. Region blocks: 'take parent' -> bare 'parent'
# =============================================================================

def convert_region(block, lines, ctx):
    code_ls = list(code_lines(block, lines))
    takes = []
    for i, code, sep, cm in code_ls:
        m = re.fullmatch(r"(\s*)(?:take|using)\s+([A-Za-z_]\w*)", code, re.I)
        if m:
            takes.append((i, m.group(1), m.group(2), sep, cm))
    if not takes:
        return
    i, indent, parent, sep, cm = takes[0]
    if parent not in ctx.regions_seen:
        ctx.warn(lines[i].no, "region '%s': parent '%s' is not a region defined above it"
                 % (block.name, parent))
    first = code_ls[0][0]
    if i == first:
        lines[i].out = indent + parent + sep + cm
    else:                                   # CutLang wants the bare name as the FIRST line
        fcode = split_comment(lines[first].text)[0]
        findent = fcode[:len(fcode) - len(fcode.lstrip())]
        lines[first].before.append((findent + parent, lines[i].no))   # comes from the take line
        lines[i].out = "%s# take %s   [adl2cadl: moved to the first line of this block]" % (indent, parent)
        ctx.warn(lines[i].no, "region '%s': 'take %s' was not the first line; moved it up "
                 "(this inserts one line)" % (block.name, parent))
    if len(takes) > 1:
        ctx.warn(lines[takes[1][0]].no, "region '%s': more than one 'take'; only the first was "
                 "converted" % block.name)


# =============================================================================
# 7. Info blocks: quote text, comment out unknown keywords
# =============================================================================

def _quote(value):
    value = value.strip()
    if len(value) >= 2 and value[0] == '"' and value[-1] == '"' and '"' not in value[1:-1]:
        return value
    return '"' + value.replace('"', "'") + '"'


_NUMBER_RE = r"[-+]?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?"


def convert_info(block, lines, ctx):
    kept = 0
    for i in block.body:
        code, sep, cm = split_comment(lines[i].text, attached_hash_ok=True)
        if not code.strip():
            continue
        m = re.fullmatch(r"(\s*)(\S+)(?:\s+(.*))?", code)
        indent, key, value = m.group(1), m.group(2), (m.group(3) or "").strip()
        known = INFO_KEYS.get(key.lower())
        if known is None:
            lines[i].out = "%s# %s   [adl2cadl: '%s' is not an info keyword of CutLang]" % (
                indent, code.strip(), key)
            continue
        canon, kind = known
        if value == "":
            ctx.warn(lines[i].no, "info: '%s' has no value; commented out" % key)
            lines[i].out = "%s# %s   [adl2cadl: no value]" % (indent, code.strip())
            continue
        if kind == "text":
            value = _quote(value)
        elif kind == "number" and not re.fullmatch(_NUMBER_RE, value):
            nm = re.match(_NUMBER_RE, value)
            if not nm:
                ctx.warn(lines[i].no, "info: '%s' needs a number; commented out" % key)
                lines[i].out = "%s# %s   [adl2cadl: not a number]" % (indent, code.strip())
                continue
            ctx.warn(lines[i].no, "info: '%s %s' reduced to the number %s" % (key, value, nm.group()))
            value = nm.group()
        new_line = "%s%s %s%s%s" % (indent, canon, value, sep, cm)
        if not _same_tokens(lines[i].text, new_line):   # an info line that is already right stays as it is
            lines[i].out = new_line
        kept += 1
    has_body = any(split_comment(lines[i].text)[0].strip() for i in block.body)
    if has_body and kept == 0:
        hcode = split_comment(lines[block.head].text)[0]
        lines[block.head].out = "# %s   [adl2cadl: no CutLang info keywords left]" % hcode.strip()


# =============================================================================
# 8. NOT IMPLEMENTED YET: composite blocks   (explanation, as requested)
# =============================================================================
#
# What a composite block does in .adl
#   It builds CANDIDATES by combining objects.  Example: every pair of leptons with
#   opposite charge is a Z candidate.  The block (a) lists the combinations, (b) gives
#   each member of a combination a local name (l1, l2), (c) cuts on the members,
#   (d) defines the combined object (Z = l1 + l2) and (e) cuts on the combination:
#
#       composite Zcands
#         take disjoint(leptons l1, leptons l2)      # (a)+(b) pairs of different leptons
#         select l1.charge + l2.charge == 0          # (c)     cut on the members
#         object Z = l1 + l2                         # (d)     the combined object
#         select mass(Z) [] 80 100                   # (e)     cut on the combination
#
# What the same thing looks like in CutLang
#   Taken from runs/draftexamples/exComb.adl (a DRAFT example; NOT run by me):
#
#       object Zcands : COMB( leptons[-1] leptons[-2] ) alias Zc
#         select {leptons[-1]}q + {leptons[-2]}q == 0
#         select {Zc}m [] 80 100
#
#   (and in CutLang, mass is 'm' and charge is 'q'; {...}m is the postfix way to write m(...))
#
# How the pieces map
#   1. Header.   "composite NAME" + "take disjoint(...)"   ->   "object NAME : COMB( ... ) alias ALIAS"
#                Everything is on ONE line in CutLang, like the union form.
#   2. Members.  l1, l2 become negative indices: leptons[-1], leptons[-2].  A negative index
#                means "not decided yet: CutLang tries every lepton at this place".  Different
#                negative numbers are different members of the same combination.
#   3. Combined object.  "object Z = l1 + l2" becomes the word after 'alias'.  CutLang rejects
#                names with one letter, so Z needs a longer name (Zc above); every later use of
#                Z in the block must be renamed too.
#   4. Attributes.  l1.charge -> {leptons[-1]}q   and   mass(Z) -> {Zc}m.
#
# Open questions to settle BEFORE implementing
#   - Ordered or unordered pairs?  With two different negative indices exComb.adl's comments
#     list both orders (12 and 21), so every pair appears twice.  ex07_chi2optimize.adl uses a
#     REPEATED index (goodjet[-1] + goodjet[-1]) to say "the order does not matter"; I did not
#     check that COMB does the same.  So what should 'disjoint' mean?
#   - Does the function form q(leptons[-1]) work inside a COMB block, or only the braces form?
#   - exComb.adl is under draftexamples/, so the syntax may still change.
#   - A COMB object is only evaluated when a region refers to it (exComb.adl has
#     "select Count(hZs) >= 2").  A .adl file that never mentions the composite needs nothing.
#
def convert_composite(block, lines, ctx):
    ctx.warn(lines[block.head].no, "composite block '%s' was NOT converted (see the comment "
             "'NOT IMPLEMENTED YET: composite blocks' in adl2cadl.py)" % block.name)


# =============================================================================
# 9. NOT IMPLEMENTED YET: make CutLang's error messages point at the .adl file
#    (explanation, as requested)
# =============================================================================
#
# The problem
#   When the parser finds a mistake it prints   ERROR: analysis.cadl, line 17: ...
#   with the line number of the GENERATED .cadl file.  The user edits the .adl file, so
#   the number is only useful if both files have the same line numbers.  This converter keeps
#   the number of lines unchanged almost everywhere (a removed or merged line - a define, an
#   unknown info keyword, a 'take union' - becomes a comment line; a joined '\' continuation
#   gets empty lines).  Exceptions: a region 'take' that is not on the first line inserts one
#   line (reported), and --no-union-placeholder removes the 'take union' line, so every later
#   line moves up by one.
#
# What CutLang already offers (both are in the repo)
#   1. A line   #@line N   tells the lexer "the next line is line N of the user's file"
#      (CLA/parse.l, the rule for "#@line").  Example of generated output:
#
#           #@line 13
#           object leptons : union(electrons, muons)
#           #@line 16
#           object cleanJets
#             take jets
#
#      An error in 'cleanJets' is now reported as line 16, the line in the .adl file,
#      even if the converter had added or removed lines before it.
#   2. The environment variable CLA_ADLFILE names the file that is printed in the message
#      and from which CutLang prints the offending source line:
#
#           export CLA_ADLFILE=analysis.adl
#
#      (runs/CLA.sh keeps a value that is already set; runs/CLA.py uses setdefault.)
#
# To implement it
#   Write a '#@line N' marker before each output line whose line number differs from the
#   line number of the .adl line it came from (keep an offset while writing), and run
#   CutLang with CLA_ADLFILE pointing at the .adl file.


# =============================================================================
# 10. Checks on the result
# =============================================================================

def check_macro_uses(lines, ctx):
    """A per-object define is pasted only inside its object (and objects that take it).
    Any other use is reported."""
    for mname, owner in sorted(ctx.macro_owner.items()):
        for idx, ln in enumerate(lines):
            if mname in ctx.legit.get(idx, ()):
                continue
            code = split_comment(ln.text)[0]
            if any(t.kind == "id" and t.text == mname for t in tokenize(code)):
                ctx.warn(ln.no, "'%s' (defined inside object '%s') is used here but only pasted "
                         "inside that object; not converted" % (mname, owner))
                break


def check_splitter_hazards(lines, ctx):
    """REMINDER: scripts/separate_algos.sh turns 'region ' into 'algo ' and treats every line
    that contains 'algo' as a region header.  Whole-line comments are safe."""
    for ln in lines:
        for part in (ln.out or "").split("\n"):
            code, _, cm = split_comment(part)
            if ctx.opts.strip_trailing_comments and code.strip() and cm:
                part = code                       # the comment will not be written
            if not code.strip() or first_word(code) in ("region", "algo", "algorithm"):
                continue
            if re.search(r"algo|region ", part):
                ctx.warn(ln.no, "this line contains 'algo' or 'region ' outside a region header; "
                         "scripts/separate_algos.sh takes such a line for a new region header and "
                         "creates a bogus region (checked by running it). Remove the comment or "
                         "use --strip-trailing-comments")


def check_non_ascii(lines, ctx):
    """CutLang accepts non-ASCII characters only inside double quotes."""
    for ln in lines:
        for part in (ln.out or "").split("\n"):
            code = re.sub(r'"[^"]*"', "", split_comment(part)[0])
            if re.search(r"[^\x00-\x7f]", code):
                ctx.warn(ln.no, "non-ASCII character outside quotes (often pasted from Word or "
                         "a PDF); CutLang's lexer rejects it")


# =============================================================================
# 11. Driver
# =============================================================================

def physical_lines(lines, opts):
    """[(text, source line number)]: every physical line of the output, and the line of the
    source it comes from.  A line that was not changed is written as it was (all its physical
    lines, a trailing backslash included)."""
    entries = []
    for ln in lines:
        entries.extend(ln.before)
        text = ln.out
        if text is None:                 # a line that was merged into another one
            continue
        if opts.strip_trailing_comments:
            parts = []
            for p in text.split("\n"):
                code, _, cm = split_comment(p)
                parts.append(code if code.strip() and cm else p)
            text = "\n".join(parts)
        if text == ln.text:
            entries.extend((p, ln.no + k) for k, p in enumerate(ln.phys))
        else:
            entries.extend((p, ln.no) for p in text.split("\n"))
            entries.extend(("", ln.no + 1 + k) for k in range(ln.extra))   # keeps the numbering
    return entries


def add_markers(entries):
    """Write '#@line N' ("the next line is line N of the source") wherever the line number
    CutLang's lexer would give to an output line differs from its source line number.

    A marker is never written between a region header and the first line of the region:
    scripts/separate_algos.sh takes that first line for the name of a parent region, and a
    marker (which it does not blank like other comments) would hide it.  The marker is
    written after that line instead."""
    out, cur, zone = [], 1, False
    for text, src in entries:
        code = split_comment(text)[0]
        if src != cur and not zone:
            out.append("#@line %d" % src)
            cur = src
        out.append(text)
        cur += 1
        if code.strip():
            zone = first_word(code) in ("region", "algo", "algorithm") and code[:1] not in " \t"
    return out


def render(lines, opts, style=("\n", True)):
    entries = physical_lines(lines, opts)
    texts = [t for t, _ in entries]
    if opts.line_markers and not any(t.startswith("#@line") for t in texts):
        texts = add_markers(entries)
    nl, ends = style
    return nl.join(texts) + (nl if ends and texts else "")


def convert(src, opts):
    """Return (cadl text, messages)."""
    lines = read_lines(src)
    blocks = find_blocks(lines)
    ctx = Ctx(opts)
    ctx.names = collect_names(lines, blocks)
    for b in blocks:
        if b.kind == "info":
            convert_info(b, lines, ctx)
        elif b.kind == "object":
            convert_object(b, lines, ctx)
            ctx.objects_seen.add(b.name)
        elif b.kind == "region":
            convert_region(b, lines, ctx)
            ctx.regions_seen.add(b.name)
        elif b.kind == "composite":
            convert_composite(b, lines, ctx)
            ctx.objects_seen.add(b.name)
    check_macro_uses(lines, ctx)
    check_splitter_hazards(lines, ctx)
    check_non_ascii(lines, ctx)
    return render(lines, opts, file_style(src)), sorted(ctx.messages, key=lambda m: m[0])


# =============================================================================
# 12. Self test
# =============================================================================

_TESTS = [
    ("bare attributes (the example of the authors)",
     "object jets\n  take slimmedJets\n  select pt > 30\n  select abs(eta) < 2.4\n",
     "object jets\n  take slimmedJets\n  select pt(slimmedJets) > 30\n"
     "  select abs(eta(slimmedJets)) < 2.4\n", {}),

    ("this, union, any/all and slices",
     "object electrons\n  take Ele\n  select pt > 20\n"
     "object jets\n  take Jet\n  select pt > 30\n"
     "object leptons\n  take union(electrons, muons)\n"
     "object cleanJets\n  take jets\n  select pt [] 30 500\n  reject dR(this, leptons) < 0.4\n"
     "object isoElectrons\n  take electrons\n  select any(dR(this, jets) > 0.4)\n"
     "  select all(dR(this, jets) > 0.4)\n"
     "region r\n  select min(dphi(jets[0:1], METLV[0])) > 0.5\n",
     "object electrons\n  take Ele\n  select pt(Ele) > 20\n"
     "object jets\n  take Jet\n  select pt(Jet) > 30\n"
     "object leptons : union(electrons, muons)\n"
     "  # take union(electrons, muons)   [adl2cadl: moved into the object header above]\n"
     "object cleanJets\n  take jets\n  select pt(jets) [] 30 500\n  reject dR(jets, leptons) < 0.4\n"
     "object isoElectrons\n  take electrons\n  select any(dR(electrons, jets) > 0.4)\n"
     "  select all(dR(electrons, jets) > 0.4)\n"
     "region r\n  select min(dphi(jets[0:1], METLV[0])) > 0.5\n", {}),

    ("keep take union",
     "object leptons\n  take union(electrons, muons)\n",
     "object leptons\n  take union(electrons, muons)\n", {"keep_take_union": True}),

    ("union: a comment line keeps the number of lines; a comment of the take line moves to the header",
     "object a\n  take union(x, y)  # both\nobject b\n  take union(x, y)\nregion r\n  select ALL\n",
     "object a : union(x, y)  # both\n"
     "  # take union(x, y)   [adl2cadl: moved into the object header above]\n"
     "object b : union(x, y)\n"
     "  # take union(x, y)   [adl2cadl: moved into the object header above]\n"
     "region r\n  select ALL\n", {}),

    ("union: --no-union-placeholder removes the line (one line fewer)",
     "object a\n  take union(x, y)  # both\nobject b\n  take union(x, y)\nregion r\n  select ALL\n",
     "object a : union(x, y)  # both\nobject b : union(x, y)\nregion r\n  select ALL\n",
     {"union_placeholder": False}),

    ("regions and bins",
     "region baseline\n  select size(jets) >= 2\n"
     "region highMET\n  take baseline\n  bin \"SR1\" MET [] 300 500\n",
     "region baseline\n  select size(jets) >= 2\n"
     "region highMET\n  baseline\n  bin \"SR1\" MET [] 300 500\n", {}),

    ("info block",
     "info analysis\n  title Search for SUSY  # note\n  experiment CMS\n  id SUS-19-006\n"
     "  sqrtS 13.0\n  lumi 137\n  publication JHEP 10 (2019) 244\n  arXiv 1908.04722\n"
     "  hepdata https://www.hepdata.net/record/ins1749379#x\n  doi 10.1007/JHEP10(2019)244\n"
     "info adl\n  inputformat NanoAODv9\n  adlauthor Jane Doe\n",
     "info analysis\n  title \"Search for SUSY\"  # note\n  experiment CMS\n  id \"SUS-19-006\"\n"
     "  sqrtS 13.0\n  lumi 137\n  publication \"JHEP 10 (2019) 244\"\n  arXiv \"1908.04722\"\n"
     "  hepdata \"https://www.hepdata.net/record/ins1749379#x\"\n  doi \"10.1007/JHEP10(2019)244\"\n"
     "# info adl   [adl2cadl: no CutLang info keywords left]\n"
     "  # inputformat NanoAODv9   [adl2cadl: 'inputformat' is not an info keyword of CutLang]\n"
     "  # adlauthor Jane Doe   [adl2cadl: 'adlauthor' is not an info keyword of CutLang]\n", {}),

    ("define inside an object, inherited by the next object",
     "object centralJets\n  take Jet\n  define absEta = abs(eta)\n  select absEta < 2.4\n"
     "object veryCentral\n  take centralJets\n  select absEta < 1.0 and pt > 50\n",
     "object centralJets\n  take Jet\n"
     "  # define absEta = abs(eta)   [adl2cadl: pasted into the lines that use 'absEta']\n"
     "  select abs(eta(Jet)) < 2.4\n"
     "object veryCentral\n  take centralJets\n"
     "  select abs(eta(centralJets)) < 1.0 and pt(centralJets) > 50\n", {}),

    ("continuation line keeps the line numbers",
     "object jets\n  take Jet\n  select pt > 30 and \\\n    abs(eta) < 2.4\nregion r\n  select ALL\n",
     "object jets\n  take Jet\n  select pt(Jet) > 30 and     abs(eta(Jet)) < 2.4\n\nregion r\n  select ALL\n", {}),

    ("trailing comments can be stripped",
     "region r  # first\n  select MET > 100  # tighter than the region cuts\n",
     "region r\n  select MET > 100\n", {"strip_trailing_comments": True}),

    ("already-cadl input is left alone (idempotent)",
     "object jets\n  take Jet\n  select pt(Jet) > 30\nobject leptons : Union(goodEles, goodMuos)\n"
     "region a\n  select ALL\nregion b\n  a\n  select MET > 1\n",
     "object jets\n  take Jet\n  select pt(Jet) > 30\nobject leptons : Union(goodEles, goodMuos)\n"
     "region a\n  select ALL\nregion b\n  a\n  select MET > 1\n", {}),
]


def selftest():
    failed = 0
    for title, src, expected, kw in _TESTS:
        got, _ = convert(src, Options(quiet=True, **kw))
        if got == expected:
            print("ok    " + title)
        else:
            failed += 1
            print("FAIL  " + title)
            print("--- expected\n" + expected + "--- got\n" + got)
    # the composite block is passed through unchanged, with a warning
    comp = ("composite Zc\n  take disjoint(leptons l1, leptons l2)\n  object Z = l1 + l2\n"
            "  select mass(Z) [] 80 100\n")
    got, msgs = convert(comp, Options(quiet=True))
    if got == comp and msgs and "NOT converted" in msgs[0][2]:
        print("ok    composite passed through with a warning")
    else:
        failed += 1
        print("FAIL  composite passed through with a warning")
    # the REMINDER case: a trailing comment that contains 'region '
    got, msgs = convert("region s\n  select MET > 3   # the baseline region cuts\n", Options(quiet=True))
    if any("separate_algos" in m[2] for m in msgs):
        print("ok    warns about 'region ' in a trailing comment")
    else:
        failed += 1
        print("FAIL  warns about 'region ' in a trailing comment")
    # an undefined object inside dR(...) is reported, not silently treated as an attribute
    got, msgs = convert("object jets\n  take Jet\n  reject dR(this, ghosts) < 0.4\n", Options(quiet=True))
    if any("ghosts" in m[2] and m[1] == "warning" for m in msgs):
        print("ok    warns about an undefined object inside dR")
    else:
        failed += 1
        print("FAIL  warns about an undefined object inside dR")
    # a take source that is not defined above is noted
    got, msgs = convert("object a\n  take b\n  select pt > 1\nobject b\n  take Jet\n  select pt > 1\n", Options())
    if any("take source 'b'" in m[2] for m in msgs):
        print("ok    notes a take source defined below")
    else:
        failed += 1
        print("FAIL  notes a take source defined below")
    got, msgs = convert("region s\n  select MET > 3   # the baseline region cuts\n",
                        Options(quiet=True, strip_trailing_comments=True))
    if not any("separate_algos" in m[2] for m in msgs) and "region cuts" not in got:
        print("ok    no warning once trailing comments are stripped")
    else:
        failed += 1
        print("FAIL  no warning once trailing comments are stripped")

    def check(title, ok):
        nonlocal failed
        print(("ok    " if ok else "FAIL  ") + title)
        failed += 0 if ok else 1

    def lexer_lines(text):
        """The number CutLang's lexer gives to each physical line (None for a '#@line N' line:
        it sets the number of the NEXT line)."""
        nums, cur = [], 1
        for line in text.split("\n")[:-1] if text.endswith("\n") else text.split("\n"):
            m = re.match(r"#@line (\d+)", line)
            if m:
                cur = int(m.group(1))
                nums.append(None)
            else:
                nums.append(cur)
                cur += 1
        return nums

    # ---- a file in the old notation is copied byte for byte -------------------------------
    old_notation = ("info x\n  title \"A\"   \nobject jets : Jet\n  select pT(Jet) > 30  \\\n"
                    "    and Eta(Jet) < 2 \nregion r\n  select ALL")      # blanks, a '\' line, no final newline
    for markers in (False, True):
        out, _ = convert(old_notation, Options(quiet=True, line_markers=markers))
        check("old notation comes out byte for byte (trailing blanks, a backslash line, no final newline;"
              " line markers %s)" % ("on" if markers else "off"), out == old_notation)
    crlf = old_notation.replace("\n", "\r\n") + "\r\n"
    check("a file with CRLF line endings keeps them", convert(crlf, Options(quiet=True))[0] == crlf)
    check("an empty file stays empty", convert("", Options(quiet=True))[0] == "")

    # ---- line markers ----------------------------------------------------------------------
    same = "object leptons\n  take union(a, b)\nregion r\n  select ALL\n"
    out, _ = convert(same, Options(quiet=True, line_markers=True))
    check("no marker is written when the line numbers stay the same", "#@line" not in out)

    moved = "region base\n  select ALL\nregion r\n  select MET > 1\n  take base\n  select HTT > 100\n"
    out, _ = convert(moved, Options(quiet=True, line_markers=True))
    rows = out.split("\n")
    check("moved take: the marker comes AFTER the bare name, never between region header and first line",
          rows[3] == "  base" and rows[4] == "#@line 4" and "#@line" not in rows[:4])
    check("moved take: the lines after it get their own line numbers (select HTT is line 6)",
          lexer_lines(out)[rows.index("  select HTT > 100")] == 6)

    tagged = "\n".join([
        "info analysis",                       # 1
        "  title Foo   #V2",                   # 2
        "object leptons   #V3",                # 3
        "  take union(a, b)",                  # 4   (removed with --no-union-placeholder)
        "object jets",                         # 5
        "  take Jet",                          # 6
        "  select pt > 30   #V7",              # 7
        "region base",                         # 8
        "  select ALL   #V9",                  # 9
        "region r",                            # 10
        "  select MET > 1   #V11",             # 11
        "  take base   #V12",                  # 12  (not first: moved)
        "  select HT > 5 \\",                  # 13  (a backslash line)
        "     and MET > 6   #V14",             # 14
        "region q",                            # 15
        "  select MET > 9   #V16",             # 16
    ]) + "\n"
    for placeholder in (True, False):
        label = "union comment line %s" % ("kept" if placeholder else "removed")
        out, _ = convert(tagged, Options(quiet=True, union_placeholder=placeholder, line_markers=True))
        rows = out.split("\n")[:-1]
        nums = lexer_lines(out)
        wrong = [(r, n) for r, n in zip(rows, nums) if n is not None and re.search(r"#V(\d+)", r)
                 and int(re.search(r"#V(\d+)", r).group(1)) != n]
        check("every line gets its own source line number from the lexer (%s)" % label, not wrong)
        check("no marker directly after a region header (%s)" % label,
              not any(r.startswith("region ") and rows[i + 1].startswith("#@line") for i, r in enumerate(rows[:-1])))
    out_no, _ = convert(tagged, Options(quiet=True, union_placeholder=False, line_markers=False))
    rows = out_no.split("\n")[:-1]
    off = [r for r, n in zip(rows, lexer_lines(out_no)) if n is not None and re.search(r"#V(\d+)", r)
           and int(re.search(r"#V(\d+)", r).group(1)) != n]
    check("(sanity) without the markers the same file does get wrong line numbers", len(off) > 0)

    existing = "#@line 5\nobject a\n  take union(x, y)\n"
    out, _ = convert(existing, Options(quiet=True, union_placeholder=False, line_markers=True))
    check("a file that already has '#@line' markers gets no more", out.count("#@line") == 1)

    print("%s" % ("all tests passed" if not failed else "%d test(s) FAILED" % failed))
    return 1 if failed else 0


def main(argv=None):
    ap = argparse.ArgumentParser(
        description="Convert .adl (convenient notation) to .cadl (what CutLang's parser reads).")
    ap.add_argument("input", nargs="?", help="the .adl file, or - for stdin")
    ap.add_argument("-o", "--output", help="output file (default: input with .cadl; - for stdout)")
    ap.add_argument("--keep-take-union", action="store_true",
                    help="leave 'take union(a, b)' as it is instead of the colon form")
    ap.add_argument("--no-union-placeholder", action="store_true",
                    help="remove the 'take union' line instead of leaving a comment line in its "
                         "place (the output then has one line fewer per union object)")
    ap.add_argument("--line-markers", action="store_true",
                    help="write '#@line N' lines wherever the line numbers of the output would differ "
                         "from those of the input, so that CutLang's error messages give the line of "
                         "the input file (used by CLA)")
    ap.add_argument("--strip-trailing-comments", action="store_true",
                    help="drop comments at the end of code lines (see the REMINDER in the file header)")
    ap.add_argument("--not-attr", action="append", default=[], metavar="NAME",
                    help="a bare word that must never be treated as an attribute (repeatable)")
    ap.add_argument("-q", "--quiet", action="store_true", help="print warnings only, no notes")
    ap.add_argument("--selftest", action="store_true", help="run the built-in tests and exit")
    args = ap.parse_args(argv)

    if args.selftest:
        return selftest()
    if not args.input:
        ap.error("an input file is required (or --selftest)")

    try:
        if args.input == "-":
            src, label = sys.stdin.read(), "<stdin>"
        else:
            with open(args.input, encoding="utf-8", newline="") as f:
                src = f.read()
            label = args.input
    except (OSError, UnicodeDecodeError) as e:
        sys.stderr.write("adl2cadl: error: cannot read %s: %s\n" % (args.input, e))
        return 1

    out_path = args.output
    if out_path is None:
        out_path = "-" if args.input == "-" else os.path.splitext(args.input)[0] + ".cadl"
    # never overwrite the input (also catches a mistyped -o, symlinks and hard links)
    if (out_path != "-" and args.input != "-" and os.path.exists(out_path)
            and os.path.samefile(out_path, args.input)):
        ap.error("the output file is the input file; refusing to overwrite the .adl")

    opts = Options(args.keep_take_union, args.strip_trailing_comments, args.not_attr, args.quiet,
                   not args.no_union_placeholder, args.line_markers)
    text, messages = convert(src, opts)

    if out_path == "-":
        sys.stdout.buffer.write(text.encode("utf-8"))
        sys.stdout.flush()
    else:
        try:
            with open(out_path, "w", encoding="utf-8", newline="\n") as f:
                f.write(text)
        except OSError as e:
            sys.stderr.write("adl2cadl: error: cannot write %s: %s\n" % (out_path, e))
            return 1
    for no, kind, msg in messages:
        sys.stderr.write("%s:%d: %s: %s\n" % (label, no, kind, msg))
    nwarn = sum(1 for m in messages if m[1] == "warning")
    if out_path != "-":
        sys.stderr.write("%s -> %s  (%d warning%s)\n" % (label, out_path, nwarn, "" if nwarn == 1 else "s"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
