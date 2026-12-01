"""Source files that a compiled file includes (`#include "Name.cpp"`), and which of them defines
each function and label of the object.

Some objects of the game hold several original source files compiled as one translation unit: the
build's source is a wrapper that `#include`s the files in address order (owner ruling of
2026-11-04, first used for src/game/cu_8008E978.cpp). The object, its link and its comparisons stay
the wrapper's; this module lets the per-file tools (files_closed.py, trial.py) see the included
files as files of their own.

- included(source) lists the `.c`/`.cpp` files a source includes by a quoted `#include` line at the
  start of a line, in order, as repository paths resolved from the including file's folder.
- Functions belong to an included file by address: each included file needs an evidence.tsv `unit`
  row (its subject the included path) whose range holds its functions. A function inside no included
  file's row is the wrapper's own (its static initializer, for example).
- Labels (data objects) belong to the included file whose text defines them (defines() below); a
  vtable or type-info object belongs to the file that defines its class's functions. A label no
  included file defines is the wrapper's.
"""
from pathlib import Path
import re

INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*"([^"\n]+\.(?:c|cc|cp|cpp))"', re.MULTILINE)
SKIPPED = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.DOTALL)
LINKAGE = re.compile(r'\bextern[ \t\n]*"C"[ \t\n]*\{')
DIRECTIVE = re.compile(r'^[ \t]*#[^\n]*(?:\\\n[^\n]*)*', re.MULTILINE)
CLASS_OBJECT = re.compile(r'(?:_vt\$|_vt\.|__ti|__tf)(\d+)([A-Za-z_]\w*)')


def included(root, source):
    """Repository paths (posix) of the .c/.cpp files SOURCE includes, in order; [] when none."""
    path = Path(root) / source
    if not path.is_file():
        return []
    found = []
    for name in INCLUDE.findall(path.read_text(encoding='utf-8', errors='surrogateescape')):
        target = (path.parent / name).resolve()
        try:
            found.append(target.relative_to(Path(root).resolve()).as_posix())
        except ValueError:
            raise ValueError(f'{source} includes {name}, which is outside the repository')
    return found


def wrapper_of(root, path, sources):
    """The source among SOURCES that includes PATH, or None."""
    return next((source for source in sources if path in included(root, source)), None)


def plain(text):
    """The text without comments, string or character literals and preprocessor lines, and with
    each `extern "C" { ... }` block's braces dropped, so that brace depth is the C++ scope depth."""
    text = LINKAGE.sub(' \x01 ', text)
    text = DIRECTIVE.sub(' ', SKIPPED.sub(' ', text))
    out, stack = [], []
    for char in text:
        if char == '\x01':
            stack.append(False)
            out.append(' ')
        elif char == '{':
            stack.append(True)
            out.append(char)
        elif char == '}':
            out.append('}' if not stack or stack.pop() else ' ')
        else:
            out.append(char)
    return ''.join(out)


def statements(text):
    """The namespace-scope statements of plain text as (text, is a function definition), each
    braced part (a body or initializer) replaced by `{}`."""
    result, current, depth, paren, body = [], [], 0, 0, False
    for token in re.finditer(r'[{};()]|[^{};()]+', text):
        piece = token[0]
        if depth:
            depth += {'{': 1, '}': -1}.get(piece, 0)
            if depth == 0 and body:
                result.append((''.join(current), True))
                current = []
            continue
        if piece == '(':
            paren += 1
        elif piece == ')':
            paren -= 1
        if piece == '{' and paren == 0:
            head = re.sub(r'\boperator\b[^(]*', 'operator', ''.join(current))
            body = ')' in head and '=' not in head.split('(')[0]
            depth = 1
            current.append(' {} ')
            continue
        if piece == ';' and paren == 0:
            result.append((''.join(current), False))
            current = []
            continue
        current.append(piece)
    return result


def declared(statement):
    """The names a namespace-scope data definition statement declares (`int a[3] = {..}, *b;`
    declares a and b; `int Class::member = 1;` declares Class::member); none for extern
    declarations, typedefs, prototypes and type definitions."""
    text = ' '.join(statement.split())
    if not text or re.match(r'(?:extern|typedef|using|template|friend)\b', text):
        return []
    type_body = re.match(r'(?:struct|class|union|enum)\b[^{}=]*\{\}', text)
    if type_body:
        text = text[type_body.end():].strip()  # A type definition; only declarators after it count.
    elif re.fullmatch(r'(?:struct|class|union|enum)\s+[A-Za-z_]\w*', text):
        return []  # A forward declaration.
    if not text:
        return []
    names = []
    level, start, parts = 0, 0, []
    for index, char in enumerate(text):
        if char in '([':
            level += 1
        elif char in ')]':
            level -= 1
        elif char == ',' and level == 0:
            parts.append(text[start:index])
            start = index + 1
    parts.append(text[start:])
    for part in parts:
        left = part.split('=')[0]
        pointer = re.search(r'\(\s*\*\s*((?:[A-Za-z_]\w*::)*[A-Za-z_]\w*)\s*\)', left)
        if pointer:
            names.append(pointer[1])
            continue
        if '(' in left:
            continue  # A prototype.
        left = re.sub(r'\[[^\]]*\]', ' ', left)
        found = re.findall(r'(?:[A-Za-z_]\w*::)*[A-Za-z_]\w*', left)
        if found:
            names.append(found[-1])
    return names


def definitions(text):
    """{name: True} for each data object TEXT defines at namespace scope (`name` or `Class::name`)
    and each function-local or file `static` object (by bare name)."""
    clean = plain(text)
    names = set()
    for statement, function in statements(clean):
        if not function:
            names.update(declared(statement))
    for match in re.finditer(r'\bstatic\b([^;{}()=]*)', clean):
        found = re.findall(r'[A-Za-z_]\w*', re.sub(r'\[[^\]]*\]', ' ', match[1]))
        if found:
            names.add(found[-1])
    return names


class Attribution:
    """Which file of a compiled unit (the wrapper or one it includes) owns each function and label."""

    def __init__(self, root, source, unit_rows):
        self.source = source
        self.files = included(root, source)
        self.ranges = []
        for path in self.files:
            rows = [(start, end) for start, end, subject in unit_rows if subject == path]
            if not rows:
                raise ValueError(f'{source} includes {path}, which has no evidence.tsv unit row; '
                                 'add the row that gives its range')
            self.ranges += [(start, end, path) for start, end in rows]
        root = Path(root)
        self.defined = {path: definitions((root / path).read_text(encoding='utf-8', errors='surrogateescape'))
                        for path in self.files}
        self.classes = {}

    def function(self, address, name=None):
        owner = next((path for start, end, path in self.ranges if start <= address < end), self.source)
        if name and '::' in name and owner != self.source:
            self.classes.setdefault(name.rsplit('::', 1)[0].split('::')[-1], owner)
        return owner

    def label(self, symbol, readable, short):
        """The owner of a label: the file that defines it, else the file of its class's functions
        (vtables, type info), else the wrapper. Call after every function() call."""
        candidates = {readable, short, short.split('::')[-1]}
        for path in self.files:
            if self.defined[path] & candidates:
                return path
        match = CLASS_OBJECT.match(symbol)
        if match and int(match[1]) <= len(match[2]):
            return self.classes.get(match[2][:int(match[1])], self.source)
        return self.source
