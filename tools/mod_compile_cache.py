"""Conservative raw EE compilation cache. Never caches verification/link results."""
import hashlib
import json
import os
from pathlib import Path
import re
import tempfile

PUBLIC = ('src/game', 'src/sce', 'include')
ALL = ('src/game', 'src/sce', 'src/mod', 'include')


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def headers_hash(roots=ALL):
    # Keep the frozen manifest hash algorithm exactly unchanged.
    h = hashlib.sha256()
    for p in sorted(p for root in roots for p in Path(root).rglob('*')
                    if p.is_file() and p.suffix in ('.h', '.inc')):
        h.update(str(p).encode() + b'\0' + p.read_bytes() + b'\0')
    return h.hexdigest()


# C preprocessing removes comments and splices lines before parsing includes.
# Preserve string/char literals while removing comments; unknown directives or
# include forms deliberately fall back to the old all-header rule.
TOKENS = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', re.S)
DIRECTIVE = re.compile(r'^[ \t\f\v]*#[ \t\f\v]*(\w+)([^\n]*)', re.M)
LITERAL = re.compile(r'^[ \t]*(?:"([^"\n]+)"|<([^>\n]+)>)[ \t\r]*$')


def headers_closed(env, roots_to_scan=PUBLIC, cache=False):
    """Prove private mod headers unreachable from current retail C inputs.

    Overapproximate include search dirs, including every possible match.
    If any uncertainty, keep full header invalidation (not an unsafe skip).
    """
    if any(env.get(k) for k in ('CPATH', 'C_INCLUDE_PATH', 'CPLUS_INCLUDE_PATH',
                                'OBJC_INCLUDE_PATH', 'DEPENDENCIES_OUTPUT', 'SUNPRO_DEPENDENCIES')):
        return False
    roots = [Path(p).resolve() for p in roots_to_scan]
    incdirs = [Path('include'), Path('src/game')] + sorted(p for p in Path('src/sce').iterdir() if p.is_dir())
    if 'src/mod' in roots_to_scan:
        incdirs.append(Path('src/mod'))
    def inside(p):
        return any(p == r or r in p.parents for r in roots)
    inputs = sorted(p for r in roots_to_scan for p in Path(r).rglob('*')
                    if p.is_file() and p.suffix in ('.c', '.h', '.inc'))
    for p in inputs:
        if not inside(p.resolve()):
            return False
        raw = p.read_bytes().decode('latin1')
        # Trigraph/digraph preprocessing, nonstandard directives: fail closed.
        if '??' in raw or '%:' in raw or '\x00' in raw:
            return False
        raw = raw.replace('\r\n', '\n')
        if '\r' in raw or re.search(r'\\[ \t]+\n', raw):
            return False
        raw = raw.replace('\\\n', '')
        if cache and re.search(r'__DATE__|__TIME__|__TIMESTAMP__|##', TOKENS.sub(' ', raw)):
            return False
        raw = TOKENS.sub(lambda m: ' ' if m[0].startswith('/') else m[0], raw)
        for m in DIRECTIVE.finditer(raw):
            directive = m[1]
            if directive in ('include_next', 'import', 'embed'):
                return False
            if directive != 'include':
                continue
            lit = LITERAL.fullmatch(m[2])
            if not lit:
                return False
            name = lit[1] or lit[2]
            if '\\' in name or Path(name).is_absolute():
                return False
            # Check *all* possible search matches, not just first.
            paths = [d / name for d in [p.parent, *incdirs]]
            found = [x.resolve() for x in paths if x.is_file()]
            if not found or any(not inside(x) or x.suffix not in ('.h', '.inc') for x in found):
                return False
    return True


def public_headers_isolated(env):
    return headers_closed(env, PUBLIC)


def toolchain_key(env):
    # Raw cache tied to compiler inputs, exact environment, and checkout path.
    # Full old GCC tree includes cc1/cpp/specs; SDK assembler also used by retail.
    files = [Path(x) for x in ('tools/compile_c.sh', 'tools/period_env.sh',
             'tools/period_obstack.c', 'tools/modbuild.py', 'tools/mod_compile_cache.py',
             'build/ee-as-2.9-fill', 'build/period_obstack.so',
             'tools/cc/ee-gcc2.96/bin/as')]
    files += sorted(p for p in Path('tools/cc/ee-gcc2.9-991111').rglob('*') if p.is_file())
    # Host loader/runtime affect the period compiler. Do not rely on mtimes.
    files += [Path(p) for p in ('/lib/i386-linux-gnu/libc.so.6', '/usr/lib/libc.so.6',
                                '/usr/lib32/libc.so.6', '/lib/libc.so.6', '/lib/ld-linux.so.2') if Path(p).is_file()]
    h = hashlib.sha256()
    for p in files:
        h.update(str(p).encode() + b'\0')
        h.update((sha(p) if p.is_file() else 'missing').encode() + b'\0')
    # Exclude only shell bookkeeping and our own build-mode knobs.
    ignored = {'_', 'PWD', 'OLDPWD', 'SHLVL', 'KF4_RETAIL_SLOTS',
               'KF4_PLAYER_RELOCATE', 'KF4_COMPILE_CACHE'}
    h.update(json.dumps([str(Path.cwd().resolve()), sorted((k,v) for k,v in env.items() if k not in ignored)], ensure_ascii=True).encode())
    return h.hexdigest()


class CompileCache:
    def __init__(self, toolkey, public_hash, full_hash, enabled=True):
        self.toolkey = toolkey
        self.public_hash = public_hash
        self.full_hash = full_hash
        self.enabled = enabled
        self.hits = self.misses = 0

    def key(self, src, kind):
        h = self.full_hash if kind == 'mod' else self.public_hash
        return hashlib.sha256(json.dumps([self.toolkey, str(src), kind, sha(src), h]).encode()).hexdigest()

    def compile(self, src, dest, kind, action):
        dest = Path(dest); asm = dest.with_suffix('.s')
        stamp = dest.with_suffix('.compile-cache.json')
        key = self.key(src, kind)
        if self.enabled:
            try:
                m = json.loads(stamp.read_text())
                if m == {'key':key, 'object':sha(dest), 'assembly':sha(asm)}:
                    self.hits += 1
                    print('CACHE', src, flush=True)
                    return
            except (OSError, ValueError, TypeError):
                pass
        self.misses += 1
        stamp.unlink(missing_ok=True)
        dest.unlink(missing_ok=True)
        asm.unlink(missing_ok=True)
        print('CC -G0' if kind == 'mod' else 'CC', src, flush=True)
        action()
        # Failed/partial compiler output is never stamped. Even successful raw
        # outputs are still verified by the ordinary builder on every invocation.
        if self.enabled:
            m = {'key':key, 'object':sha(dest), 'assembly':sha(asm)}
            with tempfile.NamedTemporaryFile(mode='w', dir=stamp.parent, delete=False) as f:
                tmp = Path(f.name)
                json.dump(m, f)
            try:
                os.replace(tmp, stamp)
            finally:
                tmp.unlink(missing_ok=True)

    def report(self):
        print(f'COMPILE CACHE: {self.hits} reused; {self.misses} compiled (raw objects only)', flush=True)
